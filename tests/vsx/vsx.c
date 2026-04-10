#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "console.h"

#define TEST "Test "
#define PASS "PASS\n"
#define FAIL "FAIL\n"

/*
 * VSX unit test for Microwatt
 *
 * Pre-computed opcodes with RT=r5, RA=r3, RB=r4:
 *   (60<<26)|(5<<21)|(3<<16)|(4<<11)|(XO<<1)
 *   XO=0 vaddubm : 0xF0A32000
 *   XO=1 vsububm : 0xF0A32002
 *   XO=2 vand    : 0xF0A32004
 *   XO=3 vor     : 0xF0A32006
 */

#define vsx_vaddubm(result, a, b)                     \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32000\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

#define vsx_vsububm(result, a, b)                     \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32002\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

#define vsx_vand(result, a, b)                        \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32004\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

#define vsx_vor(result, a, b)                         \
    do {                                               \
        register uint64_t _a __asm__("r3") = (a);     \
        register uint64_t _b __asm__("r4") = (b);     \
        register uint64_t _r __asm__("r5");            \
        __asm__ volatile(".long 0xF0A32006\n\t"        \
            : "=r"(_r) : "r"(_a), "r"(_b));           \
        (result) = _r;                                 \
    } while(0)

/* Simple pass/fail output matching misc.c style */
static int pass = 0;
static int fail = 0;

static void check(const char *name, uint64_t got, uint64_t expected)
{
    puts(TEST);
    puts(name);
    puts(": ");
    if (got == expected) {
        puts(PASS);
        pass++;
    } else {
        puts(FAIL);
        fail++;
    }
}

/* -------------------------------------------------------
 * Test 1: vsx_vaddubm
 * A = 0x0102030405060708
 * B = 0x0807060504030201
 * Each byte pair sums to 0x09 → 0x0909090909090909
 * ------------------------------------------------------- */
static void test_vaddubm(void)
{
    uint64_t a      = 0x0102030405060708ULL;
    uint64_t b      = 0x0807060504030201ULL;
    uint64_t result = 0;
    uint64_t expect = 0x0909090909090909ULL;

    vsx_vaddubm(result, a, b);
    check("vaddubm", result, expect);
}

/* -------------------------------------------------------
 * Test 2: vsx_vsububm
 * A = 0x0A0A0A0A0A0A0A0A
 * B = 0x0101010101010101
 * Expected: 0x0909090909090909
 * ------------------------------------------------------- */
static void test_vsububm(void)
{
    uint64_t a      = 0x0A0A0A0A0A0A0A0AULL;
    uint64_t b      = 0x0101010101010101ULL;
    uint64_t result = 0;
    uint64_t expect = 0x0909090909090909ULL;

    vsx_vsububm(result, a, b);
    check("vsububm", result, expect);
}

/* -------------------------------------------------------
 * Test 3: vsx_vand
 * A = 0xFF00FF00FF00FF00
 * B = 0xF0F0F0F0F0F0F0F0
 * Expected: 0xF000F000F000F000
 * ------------------------------------------------------- */
static void test_vand(void)
{
    uint64_t a      = 0xFF00FF00FF00FF00ULL;
    uint64_t b      = 0xF0F0F0F0F0F0F0F0ULL;
    uint64_t result = 0;
    uint64_t expect = 0xF000F000F000F000ULL;

    vsx_vand(result, a, b);
    check("vand   ", result, expect);
}

/* -------------------------------------------------------
 * Test 4: vsx_vor
 * A = 0xFF00FF00FF00FF00
 * B = 0x00FF00FF00FF00FF
 * Expected: 0xFFFFFFFFFFFFFFFF
 * ------------------------------------------------------- */
static void test_vor(void)
{
    uint64_t a      = 0xFF00FF00FF00FF00ULL;
    uint64_t b      = 0x00FF00FF00FF00FFULL;
    uint64_t result = 0;
    uint64_t expect = 0xFFFFFFFFFFFFFFFFULL;

    vsx_vor(result, a, b);
    check("vor    ", result, expect);
}

int main(void)
{
    console_init();

    puts("=== VSX Unit Tests ===\n");

    test_vaddubm();
    test_vsububm();
    test_vand();
    test_vor();

    puts("=== Summary ===\n");
    if (fail == 0)
        puts("ALL TESTS PASSED\n");
    else
        puts("SOME TESTS FAILED\n");

    return 0;
}
