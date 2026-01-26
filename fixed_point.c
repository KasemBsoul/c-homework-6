#include "fixed_point.h"
#include <stdio.h>
#include <stdint.h>

// prints raw / 2^q with exactly 6 digits after the dot (truncated)
void print_fixed(int16_t raw, int16_t q) {
    int32_t r = (int32_t)raw;
    int negative = 0;

    if (r < 0) {
        negative = 1;
        r = -r; // ok in int32_t, avoids issues for -32768
    }

    // integer part is just the top bits
    int32_t int_part = (q == 0) ? r : (r >> q);

    // fractional bits are the bottom q bits
    int32_t frac_bits = 0;
    if (q > 0) {
        frac_bits = r & ((1 << q) - 1);
    }

    // scale fractional part to 6 decimals using truncation
    int32_t frac_6 = 0;
    if (q > 0) {
        frac_6 = (int32_t)(((int64_t)frac_bits * 1000000) >> q);
    }

    if (negative) printf("-");
    printf("%d.%06d", (int)int_part, (int)frac_6);
}

int16_t add_fixed(int16_t a, int16_t b) {
    // raw addition (same q assumed)
    return (int16_t)(a + b);
}

int16_t subtract_fixed(int16_t a, int16_t b) {
    // raw subtraction (same q assumed)
    return (int16_t)(a - b);
}

int16_t multiply_fixed(int16_t a, int16_t b, int16_t q) {
    // multiply in a wider type, then shift back by q
    int64_t prod = (int64_t)a * (int64_t)b;

    if (q > 0) {
        prod = prod >> q;
    }

    return (int16_t)prod;
}

void eval_poly_ax2_minus_bx_plus_c_fixed(int16_t x, int16_t a, int16_t b, int16_t c, int16_t q) {
    // y = a*x^2 - b*x + c  (all in raw fixed-point)
    int16_t x2 = multiply_fixed(x, x, q);
    int16_t ax2 = multiply_fixed(a, x2, q);
    int16_t bx = multiply_fixed(b, x, q);

    int16_t y = subtract_fixed(ax2, bx);
    y = add_fixed(y, c);

    printf("the polynomial output for a=");
    print_fixed(a, q);
    printf(", b=");
    print_fixed(b, q);
    printf(", c=");
    print_fixed(c, q);
    printf(" is ");
    print_fixed(y, q);
    printf("\n");
}
