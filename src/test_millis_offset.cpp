/**
 * Author: sascha_lammers@gmx.de
 */

// Test option for the millis()/micros() overflow: KFC_TEST_MILLIS_OFFSET starts millis() at the given value instead
// of 0, KFC_TEST_MICROS_OFFSET micros(). The linker redirects every call of the core function to the functions below:
// scripts/extra_script.py adds -Wl,--wrap=millis (-Wl,--wrap=micros) when the define is set.
//
//   -D KFC_TEST_MILLIS_OFFSET=0x7ffb6c20     2^31 - 5 minutes: a signed difference flips 5 minutes after the boot
//   -D KFC_TEST_MILLIS_OFFSET=0xfffb6c20     2^32 - 5 minutes: millis() overflows 5 minutes after the boot
//   -D KFC_TEST_MICROS_OFFSET=0xfffb6c20     micros() overflows 5 minutes after the boot
//
// Calls inside the object file of the core that defines millis()/micros() are not redirected. millis64() and
// micros64() keep their value.

#include <Arduino.h>

#if KFC_TEST_MILLIS_OFFSET

extern "C" {

    unsigned long __real_millis();

    unsigned long IRAM_ATTR __wrap_millis()
    {
        return __real_millis() + static_cast<unsigned long>(KFC_TEST_MILLIS_OFFSET);
    }

}

#endif

#if KFC_TEST_MICROS_OFFSET

extern "C" {

    unsigned long __real_micros();

    unsigned long IRAM_ATTR __wrap_micros()
    {
        return __real_micros() + static_cast<unsigned long>(KFC_TEST_MICROS_OFFSET);
    }

}

#endif
