/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_PAINT_H
#define MKG_PROTOTYPE_PAINT_H

/* Paint in the original 512x256 layout before filtering. UV regions
 * belong to the specified retail model, never to a prototype. Use only
 * integer arithmetic in guest RAM, including patterns and highlights. */
static int outfit_limit(int a) { return a < 0 ? 0 : a > 31 ? 31 : a; }
static uint16_t outfit_rgb(int r, int g, int b) {
    return (uint16_t)(0x8000 | (outfit_limit(r) << 10) | (outfit_limit(g) << 5) | outfit_limit(b));
}
static int outfit_box(int x, int y, int u, int v, int w, int h) {
    return (unsigned)(x - u) < (unsigned)w && (unsigned)(y - v) < (unsigned)h;
}

/* Gold's pages have separate front, rear and frozen islands. The
 * recipes below leave the transparent pixels and the ice wash intact.
 * A dye keeps the retail value variation, a material adds highlights. */
static int outfit_light(uint16_t v) {
    return (2*((v>>10)&31) + 3*((v>>5)&31) + (v&31) + 3) / 6;
}
static uint16_t outfit_dye(int light, int r, int g, int b) {
    return outfit_rgb((light*r + 12)/24, (light*g + 12)/24, (light*b + 12)/24);
}
static uint16_t outfit_black(int light) {
    int t = 1 + (light*light + 32)/88;
    return outfit_rgb(t, t, t + (light >= 13));
}
static uint16_t outfit_steel(int light) {
    int t = outfit_limit(light);
    return outfit_rgb(t - t/9, t - t/16, t + 2);
}
static uint16_t outfit_gold(int light) {
    return outfit_dye(light, 31, 22, 7);
}
static unsigned outfit_grain(unsigned x, unsigned y) {
    unsigned a = x*0x9e3779b9u + y*0x4a39b70du;
    a ^= a >> 15;
    a *= 0x85ebca6bu;
    return a >> 24;
}

/* July CY_A had a mask, green bands and a nearly white specular peak.
 * Fit the diffuse and specular ranges separately in RGB555. In the
 * directly comparable first two panels, (30,25,0) becomes (21,26,3);
 * (31,31,0) becomes (22,28,3). Leave the frozen page and suit alone. */
static uint16_t outfit_lime(uint16_t v) {
    int r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    if (r < 3 || g <= b || r <= b + 1 || r + 1 < g) return v;
    if (b < 3)
        return outfit_rgb((64*r + 3*g + 44*b + 124)/100,
                          (79*r + 4*g + 61*b + 229)/100,
                          (14*r - 3*g + 30*b + 14)/100);
    if (b >= 12 && r == 31 && g == 31)
        return outfit_rgb((30*b + 2220)/100, (12*b + 2815)/100, (90*b + 350)/100);
    if (r - b < 5 && r < 25) return v;
    return outfit_rgb((51*r + 3*g + 32*b + 565)/100,
                      (66*r - 6*g + 15*b + 950)/100,
                      (13*r + 26*g + 84*b - 800)/100);
}

/* April TA_G: a spotted high collar, sleeves and leggings fading to
 * black. Offset each row, then vary the center and opening of each ring
 * at the scale of the texture. Use the normal high-detail Tanya head. */
static uint16_t outfit_rosettes(int x, int y, int light, int fade) {
    int row = y / 8, u = x + (row & 1)*4;
    unsigned s = outfit_grain(u/8, row);
    int dx = u%8 - (3 + (int)(s%3)), dy = y%8 - (3 + (int)(s/3%3));
    int dist = dx*dx + dy*dy + (int)(outfit_grain(x, y)%5);
    int tan = 18 + light/3;
    if (dist < 5) tan = 6 + light/4;
    else if (dist < 13 && !((s & 32) && dx > 0 && dy < -1)) tan = 1 + light/8;
    tan = tan*(31 - outfit_limit(fade))/31;
    if (tan < 3) return outfit_rgb(2, 1, 1);
    return outfit_dye(tan, 27, 20 + tan/6, 11 + tan/3);
}

/* The two torso projections overlap at the collarbone. Place the
 * lobes and shoulder edges in the same model space on each projection. */
static int outfit_neckline(int x, int y) {
    int d = abs(x - 32);
    if (y < 31) return 0;
    if (y >= 56) return 1;
    int outer = 24 - ((55-y)*(55-y)+24)/48;
    if (d >= outer) return 0;
    /* Start with the two shoulder straps, then flare into two small
     * scallops before the V meets the waist. */
    if (y < 42) return d > outer-6;
    if (d > 8) return 1;
    if (y < 49) return (d-9)*(d-9) + (y-45)*(y-45) < 12;
    return (d-5)*(d-5) + (y-51)*(y-51) < 14 || y >= 54-d/2;
}

/* TA_E's satin fades from a high pearl bodice to a plain black belt.
 * Gold's third look has a different neckline and keeps the flame. */
static uint16_t outfit_pearl(int x, int h, uint16_t skin, int l) {
    int d = abs(x%64-32);
    if (h < 25 || h < 35 + d/2) return skin;
    int r = (d-12)*(d-12)+(h-51)*(h-51);
    int sheen = r < 164 ? 11-r/15 : 0;
    int t = 17 - (h-42)/4 + sheen + (l-12)/4;
    if (h > 80) t -= (h-80)/2;
    return outfit_rgb(t+1,t,t+1);
}

static uint16_t outfit_tanya(unsigned suit, int x, int y, uint16_t v) {
    int r = (v >> 10) & 31, g = (v >> 5) & 31, b = v & 31;
    int leopard = suit == TA_LEOPARD, light = outfit_light(v);
    uint16_t fabric = outfit_black(6 + light*3/5);
    if (outfit_box(x,y,376,0,64,174) || outfit_box(x,y,256,0,120,96)) {
        if (suit == TA_PEARL) return v;
        if (leopard) {
            int eye = abs(x - (x < 408 ? 393 : 422)), dy = abs(y - 39);
            if (dy <= 1 && eye + dy < 5 && eye)
                return outfit_gold(31 - eye*2 - dy*4);
            if (y >= 62 && y < 75 && abs(x-407) < 12 && r > g*2 && b >= g)
                return outfit_black(light);
            return v;
        }
        if (b >= r || g >= r || r < 7) return v;
        if (r > 2*g + 6 && b >= g) return v;
        return outfit_rgb(r + (r+5)/8, g + (r+2)/5, b + (r+4)/8);
    }
    /* Compress the highlights where Tanya's gold trim used to be. */
    int value = 10 + ((r>18 ? 18 : r)*2 + b + 3)/6;
    uint16_t skin = outfit_rgb(value, value*3/4, value*9/16);
    if (suit == TA_PEARL) {
        skin = outfit_rgb(value-2,value*5/8,value*7/16);
        if (x < 128 && y < 102)
            return x >= 64 && y < 54 ? skin : outfit_pearl(x,y,skin,light);
        if (outfit_box(x,y,128,166,64,57)) return outfit_pearl(x,y-166,skin,light);
        if (outfit_box(x,y,320,96,32,64) || outfit_box(x,y,0,102,32,64)) {
            int h = y - (x >= 320 ? 96 : 102);
            if (h < 8) return skin;
            if (h < 13 || h >= 52) return outfit_black(light);
            int t = ((x+y)%5==0 || (x-y)%5==0) ? 6 : value-2;
            return outfit_rgb(t,t*5/8,t/2);
        }
    }
    if (x < 128 && y < 102) {
        if (leopard) return outfit_rosettes(x, y, light, 0);
        if (y < 26) return y >= 12 && y < 24 ? fabric : skin;
        if (x >= 64) return y < 58 ? skin : fabric;
        return outfit_neckline(x, y) ? fabric : skin;
    }
    if (outfit_box(x,y,128,166,64,57)) {
        if (leopard) return outfit_rosettes(x, y, light, 0);
        if (y < 187) return y >= 173 && y < 185 ? fabric : skin;
        return outfit_neckline(x - 128, y - 166) ? fabric : skin;
    }
    if (outfit_box(x,y,0,166,64,58) || outfit_box(x,y,224,160,64,60)) {
        if (leopard) return outfit_rosettes(x, y, light, 0);
        int front = x > 200, h = y - (front ? 160 : 166);
        int dx = abs(2*(x - (front ? 224 : 0)) - 63);
        return (dx < (front ? 48 : 52) - h*3/4 || h < 4) ? fabric : skin;
    }
    if (outfit_box(x,y,320,96,32,64) || outfit_box(x,y,0,102,32,64)) {
        int h = y - (x >= 320 ? 96 : 102);
        if (leopard) return outfit_rosettes(x, y, light, (h - 22)*6/5);
        return h >= 38 ? fabric : skin;
    }
    if (outfit_box(x,y,192,166,24,21)) return fabric;
    if (outfit_box(x,y,288,220,48,24)) {
        if (leopard) return outfit_rosettes(x, y, light, (x - 303)*2);
        return x < 320 ? skin : fabric;
    }
    if (outfit_box(x,y,32,102,64,64) || outfit_box(x,y,0,224,48,24) ||
        outfit_box(x,y,192,220,96,24) || outfit_box(x,y,416,216,96,24)) return fabric;
    if (outfit_box(x,y,416,174,96,42)) return leopard || (x - 416)%48 < 18 ? fabric : skin;
    return v;
}

/* Use the same light direction for the hardware on the different suits.
 * A narrow reflection crosses each brushed plate. Studs use an inset
 * socket, a raised lip and an off-center highlight. Zero is outside. */
static int outfit_glint(int x, int y) {
    int stripe = abs((3*x + 2*y + 1024)%64 - 32);
    return (stripe < 6 ? 6-stripe : stripe > 20 ? -2 : 0) +
           (int)(outfit_grain(x,y)%3) - 1;
}

static uint16_t outfit_stud(int x, int y, int r, int gold) {
    int k = (x*x + y*y) * 100 / (r*r);
    if (k > 100) return 0;
    if (k > 80) return outfit_rgb(2,1,2);
    int shade = k > 45 ? 18 + (x + y)*11/r : 24 - k/5 - (x + y)*12/r;
    if (k < 18 && y < 0) return outfit_rgb(31,31,28);
    return gold ? outfit_gold(shade) : outfit_steel(shade);
}

#include "mkg_prototype_ninja.h"

#include "mkg_prototype_armor.h"

#include "mkg_prototype_field.h"

static uint16_t prototype_pixel(unsigned suit, int x, int y, uint16_t v) {
    if (!(v & 0x8000u)) return v;
    switch (suit) {
    case CY_LIME: return outfit_lime(v);
    case KI_MK4: case TA_LEOPARD: case TA_PEARL: return outfit_tanya(suit, x, y, v);
    case SC_RIBS: return outfit_scorpion(x, y, v);
    case SC_SILVER: return v; /* Noob's second model already wears this design. */
    case NOOB_RED: case NOOB_VIOLET: return outfit_noob(suit, x, y, v);
    case SZ_STEEL: case SZ_FROST: return outfit_subzero(suit, x, y, v);
    case RE_HOOD: case RE_SCALES: return outfit_reptile(suit, x, y, v);
    case RA_BLUE: case RA_RED: return outfit_raiden(suit, x, y, v);
    case WG_BRONZE: case WG_BLACK: return outfit_fujin(suit, x, y, v);
    case SH_SILVER: case SH_RED: return outfit_shinnok(suit, x, y, v);
    case QC_IVORY: case QC_GOLD: return outfit_quan(suit, x, y, v);
    case SB_CAMO: case SB_CRIMSON: return outfit_sonya(suit, x, y, v);
    case JX_STEEL: return outfit_jax(x, y, v);
    case JC_GI: return outfit_cage(x, y, v);
    case ME_INK: return outfit_kai(x, y, v);
    case LK_BLACK: return outfit_liu(x, y, v);
    case NS_LEGION: case NS_EMBER: return outfit_reiko(suit, x, y, v);
    case JA_LEATHER: case JA_RED: return outfit_jarek(suit, x, y, v);
    default: return v;
    }
}

static void prototype_paint(uint8_t *img, unsigned suit) {
    uint8_t *page = img;
    if (suit == ME_INK) outfit_bare_torso(page);
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 512; ++x, img += 2) {
            uint16_t v = (uint16_t)(img[0] | img[1] << 8);
            uint16_t out = prototype_pixel(suit, x, y, v);
            img[0] = (uint8_t)out;
            img[1] = (uint8_t)(out >> 8);
        }
    }
    if (suit == SB_CAMO || suit == SB_CRIMSON) outfit_sonya_crown(page);
    if (suit == SB_CRIMSON) outfit_medallion(page);
}

#endif
