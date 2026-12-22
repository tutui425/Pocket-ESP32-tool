#pragma once

#include <memory>
#include <Tactility/hal/power/PowerDevice.h>

// Battery voltage is sampled on GPIO5 / ADC1_CH4 through the board's 33k/100k divider.
std::shared_ptr<tt::hal::power::PowerDevice> createPower();
