/* Gold's own single-number formatter and byte-string helpers, independent
 * of the host locale. The caller's pointers and return value count bytes.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define letter(a) GLOBAL(uint8_t, (a))

static uint32_t size_of_text(uint32_t at, unsigned cost) {
    unsigned n = 0;
    while (letter(at + n)) {
        if (n) spend(cost);
        ++n;
    }
    return n;
}
static uint32_t copy_text(uint32_t out, uint32_t input, int first) {
    unsigned i = 0;
    for (;;) {
        if (i && (first || i > 1)) spend(5);
        uint8_t v = letter(input + i);
        letter(out + i) = v;
        if (!v) return i;
        ++i;
    }
}
static void copy_count(uint32_t out, uint32_t in, int32_t n) {
    for (int32_t i = 0; i < n; i++) {
        if (i) spend(6);
        letter(out++) = letter(in++);
    }
    letter(out) = 0;
}

PORT(8c061ba0, 24) {
    spend(ROUTINE);
    uint32_t out = c->r[5];
    letter(out) = '0';
    letter(out + 1) = 'X';
    for (unsigned i = 0; i < 8; ++i)
        letter(out + 9 - i) = letter(0x8C2F22D8u + ((c->r[4] >> (4 * i)) & 15));
    letter(out + 10) = 0;
}

static uint32_t digits(uint32_t out, unsigned value) {
    spend(ROUTINE);
    while (value) {
        /* Gold truncates the single-precision quotient. For large values
         * rounding can move it by more than one, so the byte below comes
         * from the original value and the rounded quotient together. */
        uint32_t next = (uint32_t)((float)value * 0.1f);
        spend(ROUTINE);
        --out;
        letter(out) = (uint8_t)('0' + (value - next * 10u));
        value = next;
        if (value) spend(27);
    }
    return out;
}

PORT(8c061c20, 1000) {
    uint32_t *end = &REGISTER(c->r[4]);
    *end = digits(*end, c->r[5]);
}

static uint32_t decimal(unsigned number, int sign) {
    spend(ROUTINE);
    uint32_t out = 0x8C595D54u;
    letter(out) = 0;
    if (!number) { letter(out - 1) = '0'; return out - 1; }
    int negative = sign && (int32_t)number < 0;
    out = digits(out, negative ? 0u - number : number);
    if (negative) {
        --out;
        letter(out) = '-';
    }
    return out;
}
PORT(8c061ca0, 1000) { c->r[0] = decimal(c->r[4], c->r[5] == 0); }

/* The stack form is a literal copy. The extra arguments supplied by the
 * results page are ignored, even when the text contains a percent sign. */
PORT(8c061d00, 10000) {
    spend(ROUTINE);
    uint32_t n = copy_text(c->r[4], REGISTER(c->r[15]), 1);
    c->r[0] = c->r[4] + n + 1;
}
PORT(8c061d40, 10000) {
    spend(ROUTINE);
    copy_text(c->r[4], c->r[5], 0);
    c->r[0] = c->r[4];
}
PORT(8c061d80, 10000) {
    spend(ROUTINE);
    copy_count(c->r[4], c->r[5], (int32_t)c->r[6]);
    c->r[0] = c->r[4];
}
PORT(8c061dc0, 10000) {
    spend(ROUTINE);
    uint32_t end = c->r[4] + size_of_text(c->r[4], 4);
    copy_text(end, c->r[5], 1);
    c->r[0] = c->r[4];
}
PORT(8c061e00, 10000) {
    spend(ROUTINE);
    uint32_t n = copy_text(c->r[4], c->r[5], 0);
    copy_text(c->r[4] + n, c->r[6], 1);
    c->r[0] = c->r[4];
}

PORT(8c061e60, 100000) {
    spend(ROUTINE);
    uint32_t out = c->r[4], in = c->r[5];
    while (letter(in)) {
        if (in != c->r[5]) spend(90);
        uint8_t ch = letter(in);
        ++in;
        if (ch != '%' || letter(in) == '%') {
            if (ch == '%') ++in;
            letter(out) = ch;
            ++out;
            continue;
        }
        int zeros = letter(in) == '0';
        in += zeros;
        unsigned width = 0;
        while (letter(in) >= '1' && letter(in) <= '8') {
            if (width) spend(14);
            width = (uint8_t)(10 * width + letter(in) - '0');
            ++in;
        }
        if (letter(in)) ++in;
        uint32_t text = decimal(c->r[6], 1);
        if (width) {
            spend(ROUTINE);
            uint32_t length = size_of_text(text, 5);
            for (unsigned i = length; i < width; ++i) {
                if (i != length) spend(8);
                letter(out) = zeros ? '0' : ' ';
                ++out;
            }
        }
        for (unsigned i = 0; letter(text + i); ++i) {
            if (i) spend(6);
            letter(out) = letter(text + i);
            ++out;
        }
    }
    letter(out) = 0;
    c->r[0] = c->r[4];
}

PORT(8c061f80, 10000) {
    spend(ROUTINE);
    unsigned n = copy_text(c->r[4], c->r[5], 0);
    uint32_t out = c->r[4] + n - 4;
    int32_t value = (int32_t)c->r[6];
    unsigned tens = value > 10 ? ((unsigned)value - 1) / 10 : 0;
    if (tens) spend(4 * (tens - 1));
    letter(out) = letter(0x8C2F2348u + tens);
    letter(out + 1) = letter(0x8C2F2348u + value - 10 * tens);
    letter(out + 2) = 0;
    c->r[0] = c->r[4];
}
PORT(8c061fe0, 10000) {
    spend(ROUTINE);
    uint32_t end = c->r[4] + copy_text(c->r[4], c->r[5], 0);
    for (unsigned i = 0; i < 8; ++i)
        letter(end + 7 - i) = letter(0x8C2F2354u + ((c->r[6] >> (4 * i)) & 15));
    spend(7 * 8);
    letter(end + 8) = 0;
    c->r[0] = c->r[4];
}
PORT(8c062040, 10000) {
    spend(ROUTINE);
    uint32_t end = c->r[4] + size_of_text(c->r[4], 4);
    copy_count(end, c->r[5], (int32_t)c->r[6]);
    c->r[0] = c->r[4];
}
PORT(8c062080, 10000) { spend(ROUTINE); c->r[0] = size_of_text(c->r[4], 5); }

static int change_case(int ch, int upper) {
    spend(ROUTINE);
    if (upper && ch >= 'a' && ch <= 'z') return ch - 32;
    if (!upper && ch >= 'A' && ch <= 'Z') return ch + 32;
    return ch;
}
static int compare(uint32_t a, uint32_t b, int fold) {
    spend(ROUTINE);
    for (unsigned i = 0; ; ++i) {
        if (i) spend(fold ? 22 : 27);
        int x = (int8_t)letter(a + i), y = (int8_t)letter(b + i);
        if (!x && !y) return 0;
        if (fold) { x = change_case(x, 1); y = change_case(y, 1); }
        if (x != y) return x < y ? -1 : 1;
    }
}
PORT(8c0620a0, 10000) { c->r[0] = (uint32_t)compare(c->r[4], c->r[5], 0); }
PORT(8c0620e0, 10000) {
    spend(ROUTINE);
    c->r[0] = 0;
    for (int32_t i = 0; i < (int32_t)c->r[6]; ++i) {
        if (i) spend(20);
        int x = (int8_t)letter(c->r[4] + i), y = (int8_t)letter(c->r[5] + i);
        if (!x || x < y) { c->r[0] = UINT32_MAX; break; }
        if (!y || x > y) { c->r[0] = 1; break; }
    }
}
PORT(8c062120, 10000) { c->r[0] = (uint32_t)compare(c->r[4], c->r[5], 1); }
static void convert(kr_ctx *c, int upper) {
    spend(ROUTINE);
    c->r[0] = c->r[4];
    for (unsigned i = 0; letter(c->r[4] + i); ++i) {
        if (i) spend(7);
        uint32_t at = c->r[4] + i;
        letter(at) = (uint8_t)change_case((int8_t)letter(at), upper);
    }
}
PORT(8c062180, 10000) { convert(c, 1); }
PORT(8c0621c0, 10000) { convert(c, 0); }
PORT(8c062200, 24) { c->r[0] = (uint32_t)change_case((int8_t)c->r[4], 0); }
PORT(8c062220, 24) { c->r[0] = (uint32_t)change_case((int8_t)c->r[4], 1); }
PORT(8c062240, 24) {
    spend(ROUTINE);
    c->r[0] = c->r[4] > 35 ? 0u : letter(0x8C2F2368u + c->r[4]);
}
