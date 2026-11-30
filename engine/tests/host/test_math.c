// Host-compiled tests for the fixed-point and math helpers in engine/src/engine.h.
// Build and run with engine/tests/host/run.sh.
#include <stdio.h>
#include <limits.h>
#include "engine.h"

static int failures = 0;
static int checks = 0;

#define CHECK_EQ(actual, expected) do { \
    long long a_ = (long long)(actual), e_ = (long long)(expected); \
    checks++; \
    if (a_ != e_) { \
        failures++; \
        printf("FAIL %s:%d: %s == %lld, expected %lld\n", __FILE__, __LINE__, #actual, a_, e_); \
    } \
} while (0)

static void test_fx_basics(void) {
    CHECK_EQ(FX_ONE, 256);
    CHECK_EQ(FX(1.5), 384);
    CHECK_EQ(FX(-1.5), -384);
    CHECK_EQ(FX_INT(384), 1);
    // FX_INT is an arithmetic shift: it floors, so negatives round toward -inf.
    CHECK_EQ(FX_INT(-384), -2);
    CHECK_EQ(FX_INT(-1), -1);
    CHECK_EQ(FX_INT(255), 0);
}

static void test_fx_mul(void) {
    CHECK_EQ(fx_mul(FX(2), FX(3)), FX(6));
    CHECK_EQ(fx_mul(FX(1.5), FX(1.5)), FX(2.25));
    CHECK_EQ(fx_mul(FX(-2), FX(3)), FX(-6));
    CHECK_EQ(fx_mul(FX(2), FX(-3)), FX(-6));
    CHECK_EQ(fx_mul(FX(-2), FX(-3)), FX(6));
    CHECK_EQ(fx_mul(0, FX(5)), 0);
    CHECK_EQ(fx_mul(FX_ONE, 1234), 1234);
    CHECK_EQ(fx_mul(FX_ONE, -1234), -1234);
    // >>8 floors, so truncation goes toward negative infinity.
    CHECK_EQ(fx_mul(1, 1), 0);        // 1/65536 -> 0
    CHECK_EQ(fx_mul(-1, 1), -1);      // -1>>8 == -1, not 0
    CHECK_EQ(fx_mul(1, -1), -1);
    CHECK_EQ(fx_mul(-1, -1), 0);
    CHECK_EQ(fx_mul(255, 1), 0);
    CHECK_EQ(fx_mul(-255, 1), -1);
    CHECK_EQ(fx_mul(-256, 1), -1);
    CHECK_EQ(fx_mul(-257, 1), -2);
    CHECK_EQ(fx_mul(128, 3), 1);      // 384>>8
    CHECK_EQ(fx_mul(-128, 3), -2);    // -384>>8 floors to -2 (symmetric would be -1)
    // 64-bit intermediate: no overflow before the shift.
    CHECK_EQ(fx_mul(FX(1000), FX(1000)), (fixed)(1000000LL * 256));
}

static void test_fx_div(void) {
    CHECK_EQ(fx_div(FX(6), FX(3)), FX(2));
    CHECK_EQ(fx_div(FX(1), FX(2)), FX(0.5));
    CHECK_EQ(fx_div(FX(-6), FX(3)), FX(-2));
    CHECK_EQ(fx_div(FX(6), FX(-3)), FX(-2));
    CHECK_EQ(fx_div(FX(-6), FX(-3)), FX(2));
    // Division by zero returns 0 rather than trapping.
    CHECK_EQ(fx_div(FX(5), 0), 0);
    CHECK_EQ(fx_div(FX(-5), 0), 0);
    CHECK_EQ(fx_div(0, 0), 0);
    CHECK_EQ(fx_div(0, FX(3)), 0);
    // C integer division truncates toward zero, unlike fx_mul's floor.
    CHECK_EQ(fx_div(FX(1), FX(3)), 85);     // 256*256/768 = 85.33
    CHECK_EQ(fx_div(FX(-1), FX(3)), -85);   // -85.33 -> -85, not -86
    CHECK_EQ(fx_div(FX(1), FX(-3)), -85);
}

static void test_clamp(void) {
    CHECK_EQ(clamp(5, 0, 10), 5);
    CHECK_EQ(clamp(-5, 0, 10), 0);
    CHECK_EQ(clamp(15, 0, 10), 10);
    CHECK_EQ(clamp(0, 0, 10), 0);
    CHECK_EQ(clamp(10, 0, 10), 10);
    CHECK_EQ(clamp(-5, -10, -1), -5);
    CHECK_EQ(clamp(-20, -10, -1), -10);
    CHECK_EQ(clamp(7, 3, 3), 3);
    // Inverted range (lo > hi): the lo check wins for values below lo,
    // and values above hi but not below lo return hi.
    CHECK_EQ(clamp(5, 10, 0), 10);   // 5 < 10 -> lo
    CHECK_EQ(clamp(15, 10, 0), 0);   // 15 > 0 -> hi
}

static void test_iabs(void) {
    CHECK_EQ(iabs(0), 0);
    CHECK_EQ(iabs(5), 5);
    CHECK_EQ(iabs(-5), 5);
    CHECK_EQ(iabs(-1), 1);
    CHECK_EQ(iabs(INT_MAX), INT_MAX);
    CHECK_EQ(iabs(-INT_MAX), INT_MAX);
    // iabs(INT_MIN) overflows (undefined behavior); intentionally not tested.
}

static void test_sign(void) {
    CHECK_EQ(sign(0), 0);
    CHECK_EQ(sign(1), 1);
    CHECK_EQ(sign(100), 1);
    CHECK_EQ(sign(-1), -1);
    CHECK_EQ(sign(-100), -1);
    CHECK_EQ(sign(INT_MAX), 1);
    CHECK_EQ(sign(INT_MIN), -1);
}

int main(void) {
    test_fx_basics();
    test_fx_mul();
    test_fx_div();
    test_clamp();
    test_iabs();
    test_sign();
    if (failures) {
        printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    printf("all %d checks passed\n", checks);
    return 0;
}
