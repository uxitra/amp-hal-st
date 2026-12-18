#include "hal_st/instantiations/NucleoUi.hpp"
#include "hal_st/instantiations/StmEventInfrastructure.hpp"
#include "hal_st/stm32fxxx/DefaultClockStm32H5EF.hpp"
#include "services/util/DebugLed.hpp"

// The NUCLEO-H5E5ZJ has a 48 MHz HSE crystal; the default clock below runs from the HSI
unsigned int hse_value = 48'000'000;

int main()
{
    HAL_Init();
    ConfigureDefaultClockStm32H5EF();

    static main_::StmEventInfrastructure eventInfrastructure;
    static main_::Nucleo144H5E5ZJUi ui;
    static services::DebugLed debugLed(ui.ledGreen);

    eventInfrastructure.Run();
    __builtin_unreachable();
}
