#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "console.h"

/*
 * VSX unit test for Microwatt
 */

/* VSX Instructions */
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

/* Counters */
static int pass = 0;
static int fail = 0;
static int test_id = 1;

/* Convert single digit number to string */
static void print_num(int n)
{
    char c[2];
    c[0] = '0' + n;
    c[1] = '\0';
    puts(c);
}

/* Check function */
static void check(const char *name, uint64_t got, uint64_t expected)
{
    puts("Test ");
    print_num(test_id);
    puts(" (");
    puts(name);
    puts("): ");

    if (got == expected) {
        puts("PASS\n");
        pass++;
    } else {
        puts("FAIL\n");
        fail++;
    }

    test_id++;
}

/* ---------------- TESTS ---------------- */

static void test_vaddubm(void)
{
    uint64_t a = 0x0102030405060708ULL;
    uint64_t b = 0x0807060504030201ULL;
    uint64_t result = 0;
    uint64_t expect = 0x0909090909090909ULL;

    vsx_vaddubm(result, a, b);
    check("vaddubm", result, expect);
}

static void test_vsububm(void)
{
    uint64_t a = 0x0A0A0A0A0A0A0A0AULL;
    uint64_t b = 0x0101010101010101ULL;
    uint64_t result = 0;
    uint64_t expect = 0x0909090909090909ULL;

    vsx_vsububm(result, a, b);
    check("vsububm", result, expect);
}

static void test_vand(void)
{
    uint64_t a = 0xFF00FF00FF00FF00ULL;
    uint64_t b = 0xF0F0F0F0F0F0F0F0ULL;
    uint64_t result = 0;
    uint64_t expect = 0xF000F000F000F000ULL;

    vsx_vand(result, a, b);
    check("vand", result, expect);
}

static void test_vor(void)
{
    uint64_t a = 0xFF00FF00FF00FF00ULL;
    uint64_t b = 0x00FF00FF00FF00FFULL;
    uint64_t result = 0;
    uint64_t expect = 0xFFFFFFFFFFFFFFFFULL;

    vsx_vor(result, a, b);
    check("vor", result, expect);
}

/* ---------------- MAIN ---------------- */

int main(void)
{
    console_init();

    puts("=== VSX Unit Tests ===\n");

    test_vaddubm();
    test_vsububm();
    test_vand();
    test_vor();

    puts("\n=== Summary ===\n");

    puts("Passed: ");
    print_num(pass);
    puts("\n");

    puts("Failed: ");
    print_num(fail);
    puts("\n");

    if (fail == 0)
        puts("ALL TESTS PASSED\n");
    else
        puts("SOME TESTS FAILED\n");

    return 0;
}
