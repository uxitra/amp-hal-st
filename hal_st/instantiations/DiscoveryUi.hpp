#ifndef HAL_ST_DISCOVERY_UI_HPP
#define HAL_ST_DISCOVERY_UI_HPP

#include "hal_st/stm32fxxx/GpioStm.hpp"

namespace main_
{
    struct Discovery32f746Ui
    {
        hal::GpioPinStm userButtonPin{ hal::Port::I, 11 };
        hal::GpioPinStm ledGreen{ hal::Port::I, 1 };
    };

    // STM32H5F5J-DK, pins taken from the STM32CubeH5 BSP. The LEDs are active low.
    struct Discovery32h5f5jUi
    {
        hal::GpioPinStm userButtonPin{ hal::Port::I, 8 };
        hal::GpioPinStm ledRed{ hal::Port::H, 10 };
        hal::GpioPinStm ledOrange{ hal::Port::D, 15 };
        hal::GpioPinStm ledGreen{ hal::Port::A, 5 };
        hal::GpioPinStm ledBlue{ hal::Port::B, 9 };
    };
}

#endif
