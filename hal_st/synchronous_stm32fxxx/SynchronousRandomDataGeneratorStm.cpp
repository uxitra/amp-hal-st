#include "hal_st/synchronous_stm32fxxx/SynchronousRandomDataGeneratorStm.hpp"
#include <bit>
#include DEVICE_HEADER

#if defined(HAS_PERIPHERAL_RNG)

#if defined(STM32H5E4xx) || defined(STM32H5E5xx) || defined(STM32H5F4xx) || defined(STM32H5F5xx)
namespace
{
    // RM0517 RNG error management: mask oscillators with more than 3 accumulated errors, but keep at least 6 active
    constexpr uint32_t noiseSourceErrorThreshold = 3;
    constexpr int minimumActiveNoiseSources = 6;
    constexpr uint32_t allNoiseSources = 0x1ff;
    constexpr uint32_t maximumConsecutiveSeedErrorRecoveries = 8;
}
#endif

namespace hal
{
    SynchronousRandomDataGeneratorStm::SynchronousRandomDataGeneratorStm()
    {
        __HAL_RCC_RNG_CLK_ENABLE();

#if defined(RNG_CR_CONDRST)
        RNG->CR |= RNG_CR_IE;
#endif
        RNG->CR |= RNG_CR_RNGEN;
#if defined(RNG_CR_CONDRST)
        if ((RNG->CR & RNG_CR_CONDRST) != 0)
            Reset();
#endif
    }

    SynchronousRandomDataGeneratorStm::~SynchronousRandomDataGeneratorStm()
    {
#if defined(RNG_CR_CONDRST)
        RNG->CR &= ~RNG_CR_IE;
#endif
        RNG->CR &= ~RNG_CR_RNGEN;
        __HAL_RCC_RNG_CLK_DISABLE();
    }

    void SynchronousRandomDataGeneratorStm::GenerateRandomData(infra::ByteRange result)
    {
        while (!result.empty())
        {
            if ((RNG->SR & RNG_SR_CEIS) != 0)
                std::abort(); // RNG clock must be set to at least HCLK / 16

            if ((RNG->SR & RNG_SR_SEIS) != 0)
            {
#if defined(STM32H5E4xx) || defined(STM32H5E5xx) || defined(STM32H5F4xx) || defined(STM32H5F5xx)
                RecoverFromSeedError();
#else
                // Seed error, reset RNG and try again
                Reset();
#endif
            }

#if defined(RNG_CR_CONDRST)
            if ((RNG->CR & RNG_CR_CONDRST) != 0)
                Reset();
#endif

            if ((RNG->SR & RNG_SR_DRDY) != 0)
            {
                uint32_t data = RNG->DR;
#if defined(STM32H5E4xx) || defined(STM32H5E5xx) || defined(STM32H5F4xx) || defined(STM32H5F5xx)
                consecutiveSeedErrorRecoveries = 0;
#endif
                infra::ByteRange dataRange = infra::MakeByteRange(data);
                dataRange.shrink_from_back_to(result.size());

                std::copy(dataRange.begin(), dataRange.end(), result.begin());
                result.pop_front(dataRange.size());
            }
        }
    }

    void SynchronousRandomDataGeneratorStm::Reset()
    {
#if defined(RNG_CR_CONDRST)
        RNG->CR &= ~RNG_CR_IE;
        RNG->CR &= ~RNG_CR_RNGEN;
#if defined(RNG_SR_BUSY)
        RNG->SR &= ~RNG_SR_BUSY;
#endif
        RNG->CR |= RNG_CR_CONDRST;
        RNG->CR &= ~RNG_CR_CONDRST;

        while ((RNG->CR & RNG_CR_CONDRST) != 0)
        {
        }
        RNG->SR &= ~RNG_SR_SEIS;
        RNG->CR |= RNG_CR_IE;
        RNG->CR |= RNG_CR_RNGEN;
#else
        static_cast<void>(RNG->DR);
        RNG->SR &= ~RNG_SR_SEIS;
        RNG->CR &= ~RNG_CR_RNGEN;
        RNG->CR |= RNG_CR_RNGEN;
        RNG->CR |= RNG_CR_IE;
#endif
    }

#if defined(STM32H5E4xx) || defined(STM32H5E5xx) || defined(STM32H5F4xx) || defined(STM32H5F5xx)
    // ES0639 RNG: seed errors may be reported continuously in specific environmental conditions. This is handled by
    // the RM0517 seed error management (auto-reset enabled): clear SEIS, and when the error persists or an oscillator
    // keeps failing, mask the failing oscillators and reset the conditioning logic. The recovery is bounded: when no
    // random data is obtained after a number of consecutive recoveries, the RNG is considered failing.
    void SynchronousRandomDataGeneratorStm::RecoverFromSeedError()
    {
        CountSeedErrorRecovery();
        AccumulateNoiseSourceErrors();
        RNG->SR &= ~RNG_SR_SEIS;

        if ((RNG->SR & RNG_SR_SECS) == 0 && (RNG->NSMR & FailingNoiseSources()) == 0)
            return;

        while (true)
        {
            const uint32_t enabledNoiseSources = RNG->NSCR & allNoiseSources;
            uint32_t activeNoiseSources = enabledNoiseSources & ~FailingNoiseSources();
            if (std::popcount(activeNoiseSources) < minimumActiveNoiseSources)
                activeNoiseSources = enabledNoiseSources;

            RNG->CR &= ~RNG_CR_RNGEN;
            while ((RNG->SR & RNG_SR_BUSY) != 0)
            {
            }

            RNG->CR |= RNG_CR_CONDRST;
            RNG->NSMR = activeNoiseSources;
            RNG->CR &= ~RNG_CR_CONDRST;
            while ((RNG->CR & RNG_CR_CONDRST) != 0)
            {
            }

            RNG->SR &= ~RNG_SR_SEIS;
            if ((RNG->SR & RNG_SR_SECS) == 0)
                break;

            CountSeedErrorRecovery();
            AccumulateNoiseSourceErrors();
        }

        RNG->CR |= RNG_CR_RNGEN;
    }

    void SynchronousRandomDataGeneratorStm::CountSeedErrorRecovery()
    {
        if (++consecutiveSeedErrorRecoveries > maximumConsecutiveSeedErrorRecoveries)
            std::abort(); // The RNG does not recover from seed errors
    }

    void SynchronousRandomDataGeneratorStm::AccumulateNoiseSourceErrors()
    {
        // RPERRi and ADERRi of oscillator i are located at bit i, oscillator i is masked by MOSCi at bit i - 1
        const uint32_t errors = ((RNG->HTSR[0] | RNG->HTSR[1]) >> RNG_HTSR0_RPERR1_Pos) & allNoiseSources;

        for (std::size_t i = 0; i != noiseSourceErrors.size(); ++i)
            if ((errors & (1UL << i)) != 0 && noiseSourceErrors[i] != UINT8_MAX)
                ++noiseSourceErrors[i];
    }

    uint32_t SynchronousRandomDataGeneratorStm::FailingNoiseSources() const
    {
        uint32_t failing = 0;

        for (std::size_t i = 0; i != noiseSourceErrors.size(); ++i)
            if (noiseSourceErrors[i] > noiseSourceErrorThreshold)
                failing |= 1UL << i;

        return failing;
    }
#endif
}
#endif
