#include "Power.h"

#include <Tactility/Logger.h>
#include <ChargeFromVoltage.h>
#include <esp_adc/adc_oneshot.h>
#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_cali_scheme.h>

using tt::hal::power::PowerDevice;

namespace {
static const auto LOGGER = tt::Logger("GuitionPower");
constexpr adc_unit_t ADC_UNIT = ADC_UNIT_1;
constexpr adc_channel_t ADC_CHANNEL = ADC_CHANNEL_4; // ESP32-S3 GPIO5
constexpr adc_atten_t ADC_ATTEN = ADC_ATTEN_DB_12;
constexpr uint32_t DIVIDER_NUMERATOR = 133;
constexpr uint32_t DIVIDER_DENOMINATOR = 100;

class GuitionPower final : public PowerDevice {
public:
    GuitionPower() : estimator(3.3f, 4.2f) {}
    ~GuitionPower() override { deinit(); }

    std::string getName() const override { return "Guition Battery"; }
    std::string getDescription() const override { return "Battery voltage via GPIO5 ADC"; }

    bool supportsMetric(MetricType type) const override {
        return type == MetricType::BatteryVoltage || type == MetricType::ChargeLevel;
    }

    bool getMetric(MetricType type, MetricData& data) override {
        if (type != MetricType::BatteryVoltage && type != MetricType::ChargeLevel) return false;
        uint32_t batteryMv = 0;
        if (!ensureInit() || !readBatteryMilliVolt(batteryMv)) return false;
        if (type == MetricType::BatteryVoltage) data.valueAsUint32 = batteryMv;
        else data.valueAsUint8 = estimator.estimateCharge(batteryMv);
        return true;
    }

private:
    enum class Calibration { None, Line, Curve };

    bool ensureInit() {
        if (initialized) return true;
        adc_oneshot_unit_init_cfg_t unitConfig = {
            .unit_id = ADC_UNIT,
            .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
            .ulp_mode = ADC_ULP_MODE_DISABLE,
        };
        if (adc_oneshot_new_unit(&unitConfig, &adcHandle) != ESP_OK) {
            LOGGER.error("ADC1 initialization failed");
            return false;
        }
        adc_oneshot_chan_cfg_t channelConfig = {
            .atten = ADC_ATTEN,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        if (adc_oneshot_config_channel(adcHandle, ADC_CHANNEL, &channelConfig) != ESP_OK) {
            LOGGER.error("GPIO5 ADC configuration failed");
            adc_oneshot_del_unit(adcHandle);
            adcHandle = nullptr;
            return false;
        }
        calibrated = initCalibration();
        initialized = true;
        return true;
    }

    bool initCalibration() {
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
        adc_cali_line_fitting_config_t config = {
            .unit_id = ADC_UNIT,
            .atten = ADC_ATTEN,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        if (adc_cali_create_scheme_line_fitting(&config, &calibrationHandle) == ESP_OK) {
            calibration = Calibration::Line;
            return true;
        }
#endif
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
        adc_cali_curve_fitting_config_t config = {
            .unit_id = ADC_UNIT,
            .chan = ADC_CHANNEL,
            .atten = ADC_ATTEN,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        if (adc_cali_create_scheme_curve_fitting(&config, &calibrationHandle) == ESP_OK) {
            calibration = Calibration::Curve;
            return true;
        }
#endif
        LOGGER.warn("ADC calibration unavailable; using nominal 3.3V scaling");
        return false;
    }

    bool readBatteryMilliVolt(uint32_t& result) {
        int raw = 0;
        if (adc_oneshot_read(adcHandle, ADC_CHANNEL, &raw) != ESP_OK) return false;
        int adcMv = 0;
        if (calibrated && adc_cali_raw_to_voltage(calibrationHandle, raw, &adcMv) == ESP_OK) {
            // calibrated ADC voltage
        } else {
            adcMv = (raw * 3300) / 4095;
        }
        // Hardware divider: R26=33k (top), R27=100k (bottom).
        result = (static_cast<uint32_t>(adcMv) * DIVIDER_NUMERATOR + DIVIDER_DENOMINATOR / 2)
            / DIVIDER_DENOMINATOR;

        // Keep the ADC pin voltage separate from the divider-adjusted battery
        // voltage so hardware calibration can be performed without guessing.
        LOGGER.debug("GPIO5 ADC raw={}, pin={} mV, divider={} mV",
            raw, adcMv, result);
        return true;
    }

    void deinit() {
        if (adcHandle != nullptr) {
            adc_oneshot_del_unit(adcHandle);
            adcHandle = nullptr;
        }
        if (calibrationHandle != nullptr) {
            if (calibration == Calibration::Line) {
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
                adc_cali_delete_scheme_line_fitting(calibrationHandle);
#endif
            } else if (calibration == Calibration::Curve) {
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
                adc_cali_delete_scheme_curve_fitting(calibrationHandle);
#endif
            }
            calibrationHandle = nullptr;
        }
    }

    bool initialized = false;
    bool calibrated = false;
    Calibration calibration = Calibration::None;
    adc_oneshot_unit_handle_t adcHandle = nullptr;
    adc_cali_handle_t calibrationHandle = nullptr;
    ChargeFromVoltage estimator;
};
} // namespace

std::shared_ptr<PowerDevice> createPower() {
    return std::make_shared<GuitionPower>();
}
