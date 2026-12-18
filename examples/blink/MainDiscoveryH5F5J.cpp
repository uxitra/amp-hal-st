#include "hal_st/instantiations/DiscoveryUi.hpp"
#include "hal_st/instantiations/StmEventInfrastructure.hpp"
#include "hal_st/stm32fxxx/DefaultClockStm32H5EF.hpp"
#include "services/util/DebugLed.hpp"
#include "services/util/GpioPinInverted.hpp"

// The STM32H5F5J-DK has a 48 MHz HSE crystal; the default clock below runs from the HSI
unsigned int hse_value = 48'000'000;

int main()
{
    HAL_Init();
    ConfigureDefaultClockStm32H5EF();

    static main_::StmEventInfrastructure eventInfrastructure;
    static main_::Discovery32h5f5jUi ui;
    static services::GpioPinInverted ledGreen(ui.ledGreen);
    static services::DebugLed debugLed(ledGreen);

    eventInfrastructure.Run();
    __builtin_unreachable();
}
