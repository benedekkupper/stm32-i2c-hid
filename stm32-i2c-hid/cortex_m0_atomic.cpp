// https://stackoverflow.com/questions/74333402/how-to-implement-atomic-operations-on-multi-core-cortex-m0-m0-no-swp-no-ldr
// https://stackoverflow.com/questions/71626597/what-are-the-various-ways-to-disable-and-re-enable-interrupts-in-stm32-microcont
#include "st/stm32cmsis.h"

class interrupt_lock
{
    uint32_t priomask_;

  public:
    interrupt_lock()
    {
        priomask_ = __get_PRIMASK();
        __disable_irq();
    }

    ~interrupt_lock()
    {
        if (priomask_ == 0)
        {
            __enable_irq();
        }
    }
};

#if __CORTEX_M < 3
#include <cstdint>

// the ARMv6-M architecture lacks exclusive access instructions,
// so the compiler emits library calls for atomic read-modify-write operations
template <typename T>
static bool atomic_compare_exchange(volatile void* ptr, void* expected, T desired)
{
    interrupt_lock lock;
    T value = *static_cast<volatile T*>(ptr);
    if (value == *static_cast<T*>(expected))
    {
        *static_cast<volatile T*>(ptr) = desired;
        return true;
    }
    *static_cast<T*>(expected) = value;
    return false;
}

extern "C" bool __atomic_compare_exchange_1(volatile void* ptr, void* expected, uint8_t desired,
                                            [[maybe_unused]] bool weak,
                                            [[maybe_unused]] int success_memorder,
                                            [[maybe_unused]] int failure_memorder)
{
    return atomic_compare_exchange(ptr, expected, desired);
}

extern "C" bool __atomic_compare_exchange_2(volatile void* ptr, void* expected, uint16_t desired,
                                            [[maybe_unused]] bool weak,
                                            [[maybe_unused]] int success_memorder,
                                            [[maybe_unused]] int failure_memorder)
{
    return atomic_compare_exchange(ptr, expected, desired);
}

extern "C" bool __atomic_compare_exchange_4(volatile void* ptr, void* expected,
                                            unsigned int desired, [[maybe_unused]] bool weak,
                                            [[maybe_unused]] int success_memorder,
                                            [[maybe_unused]] int failure_memorder)
{
    return atomic_compare_exchange(ptr, expected, desired);
}

#endif
