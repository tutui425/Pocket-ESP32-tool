#pragma once

#include <stdint.h>

namespace tactility_pocket {

// JC3248W535C battery measurement circuit:
// R26 (top) = 33 kOhm, R27 (bottom) = 100 kOhm.
// Vbat = Vadc * (33 + 100) / 100.
static constexpr uint8_t BATTERY_ADC_GPIO = 5;
static constexpr float BATTERY_DIVIDER_RATIO = 1.33f;

struct BatteryReading {
    uint32_t adc_millivolts = 0; // calibrated voltage at GPIO5
    uint32_t battery_millivolts = 0;
    uint8_t percentage = 0;
};

// Approximate rested 1-cell Li-ion/LiPo voltage-to-capacity curve.
// This is an estimate, not a fuel gauge. Values vary by cell chemistry,
// temperature, load, age and charging state.
struct VoltagePoint {
    uint16_t millivolts;
    uint8_t percentage;
};

static constexpr VoltagePoint LIION_CURVE[] = {
    {3300, 0}, {3500, 5}, {3600, 10}, {3650, 15},
    {3700, 20}, {3720, 25}, {3750, 30}, {3780, 35},
    {3800, 40}, {3850, 50}, {3900, 60}, {3950, 70},
    {4000, 80}, {4050, 88}, {4100, 94}, {4150, 97},
    {4200, 100}
};

inline uint8_t estimateLiIonPercentage(uint32_t batteryMillivolts) {
    constexpr unsigned count = sizeof(LIION_CURVE) / sizeof(LIION_CURVE[0]);
    if (batteryMillivolts <= LIION_CURVE[0].millivolts) return 0;
    if (batteryMillivolts >= LIION_CURVE[count - 1].millivolts) return 100;

    for (unsigned i = 1; i < count; ++i) {
        const auto &lo = LIION_CURVE[i - 1];
        const auto &hi = LIION_CURVE[i];
        if (batteryMillivolts <= hi.millivolts) {
            const uint32_t spanMv = hi.millivolts - lo.millivolts;
            const uint32_t offsetMv = batteryMillivolts - lo.millivolts;
            const uint32_t spanPct = hi.percentage - lo.percentage;
            return static_cast<uint8_t>(
                lo.percentage + (offsetMv * spanPct + spanMv / 2) / spanMv
            );
        }
    }
    return 100;
}

inline BatteryReading makeBatteryReading(uint32_t calibratedAdcMillivolts) {
    BatteryReading reading;
    reading.adc_millivolts = calibratedAdcMillivolts;
    reading.battery_millivolts =
        static_cast<uint32_t>(calibratedAdcMillivolts * BATTERY_DIVIDER_RATIO + 0.5f);
    reading.percentage = estimateLiIonPercentage(reading.battery_millivolts);
    return reading;
}

} // namespace tactility_pocket
