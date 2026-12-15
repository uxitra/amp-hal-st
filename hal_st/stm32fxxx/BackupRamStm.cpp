#include "hal_st/stm32fxxx/BackupRamStm.hpp"
#include "generated/stm32fxxx/PeripheralTable.hpp"

namespace hal
{
    infra::MemoryRange<volatile uint32_t> BackupRamStm::Get() const
    {
#if defined(STM32G0)
        return infra::MakeRange(&TAMP->BKP0R, &TAMP->BKP4R + 1);
#elif defined(STM32G4) || defined(STM32WBA)
        return infra::MakeRange(&TAMP->BKP0R, &TAMP->BKP15R + 1);
#elif defined(STM32H5)
        // ES0639 System: on STM32H5Exxx/5Fxxx a backup domain reset can be missed after a VBAT power-off, leaving the backup
        // domain (including BKPSRAM) with unpredictable content. The boot-time detection and software reset of the backup
        // domain described in ES0639 is left to the application.
        auto* base = reinterpret_cast<volatile uint32_t*>(BKPSRAM_BASE);
        auto* end = reinterpret_cast<volatile uint32_t*>(BKPSRAM_BASE + BKPSRAM_SIZE );
        return infra::MakeRange(base, end);
#else
        return infra::MakeRange(&peripheralRtc[0]->BKP0R, &peripheralRtc[0]->BKP19R + 1);
#endif
    }
}
