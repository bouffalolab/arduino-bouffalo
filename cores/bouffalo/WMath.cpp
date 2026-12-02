/*
 * random/randomSeed are only declared by api/Common.h. Until randomSeed() is given a nonzero seed,
 * Arduino random(max) and random(min, max) draw from the SDK libc random(): from bouffalo_sdk
 * v2.3.40 (libs 0.14.0) that reads the hardware TRNG on every call and falls back to a software LCG
 * only if the read fails; older packages return a fixed-seed sequence. A nonzero seed switches these
 * two functions to a private 31-bit LCG with the recurrence older SDK libc random() used, so a seed
 * repeats the sequence earlier packages gave. Seeding the SDK generator cannot do that: libc rand()
 * also reads the TRNG, srand() only seeds its failure fallback, and the BLE controller calls srand()
 * itself. randomSeed() never affects the zero-argument libc ::random() that lwIP, Wi-Fi and BLE use.
 * Match the official cores otherwise: a zero seed changes nothing; a zero upper bound or an empty
 * interval returns at once without drawing.
 */
#include <stdlib.h>

#include "Arduino.h"

static bool seeded;
static uint32_t lcg_state;

/**
 * @brief Return the next value in [0, 2^31): the private LCG once seeded, otherwise libc random().
 */
static long draw(void)
{
    if (!seeded) {
        return ::random();
    }
    lcg_state = (lcg_state * 1103515245u + 12345u) & 0x7fffffffu;
    return (long)lcg_state;
}

/**
 * @brief Seed the Core generator unless seed is zero, matching Arduino behavior.
 */
void randomSeed(unsigned long seed)
{
    if (seed != 0) {
        lcg_state = (uint32_t)seed;
        seeded = true;
    }
}

/**
 * @brief Return a pseudorandom value in the requested half-open interval, preserving Arduino
 * empty-range behavior.
 */
long random(long howbig)
{
    if (howbig == 0) {
        return 0;
    }
    return draw() % howbig;
}

/**
 * @brief Return a pseudorandom value in the requested half-open interval, preserving Arduino
 * empty-range behavior.
 */
long random(long howsmall, long howbig)
{
    if (howsmall >= howbig) {
        return howsmall;
    }
    return random(howbig - howsmall) + howsmall;
}
