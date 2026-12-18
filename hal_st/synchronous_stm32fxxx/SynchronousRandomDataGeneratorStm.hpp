#ifndef HAL_SYNCHRONOUS_RANDOM_DATA_GENERATOR_STM_HPP
#define HAL_SYNCHRONOUS_RANDOM_DATA_GENERATOR_STM_HPP

#include "generated/stm32fxxx/PeripheralTable.hpp"
#include "hal/synchronous_interfaces/SynchronousRandomDataGenerator.hpp"
#include <array>
#include <cstdint>

#if defined(HAS_PERIPHERAL_RNG)

namespace hal
{
    class SynchronousRandomDataGeneratorStm
        : public SynchronousRandomDataGenerator
    {
    public:
        SynchronousRandomDataGeneratorStm();
        ~SynchronousRandomDataGeneratorStm();

        void GenerateRandomData(infra::ByteRange result) override;

    private:
        void Reset();

#if defined(STM32H5E4xx) || defined(STM32H5E5xx) || defined(STM32H5F4xx) || defined(STM32H5F5xx)
        void RecoverFromSeedError();
        void CountSeedErrorRecovery();
        void AccumulateNoiseSourceErrors();
        uint32_t FailingNoiseSources() const;

        std::array<uint8_t, 9> noiseSourceErrors{};
        uint32_t consecutiveSeedErrorRecoveries = 0;
#endif
    };
}

#endif

#endif
