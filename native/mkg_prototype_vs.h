/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */

#ifndef MKG_PROTOTYPE_VS_H
#define MKG_PROTOTYPE_VS_H

/* The retail VS_*_GE.IMG files contain finished, lit figures and a
 * separate half-size shadow. Keep the original guard, facial detail and
 * hand silhouettes. Give each material its own response to the light.
 * Coordinates here are local pixels in the full-size figure. */
enum { PORTRAIT_W = 234, PORTRAIT_H = 200 };
struct vs_sheet { uint32_t lba; int width, height; };
/* Match only the costumes that retain the silhouette of a retail
 * figure. The other costumes are posed in prototype_vs_model. */
static const struct vs_sheet vs_sheets[PROTO_COUNT] = {
    [KI_MK4]     = {543054,202,200}, /* Tanya */
    [RA_BLUE]    = {542014,234,200}, [RA_RED]   = {542014,234,200},
    [WG_BRONZE]  = {543184,215,200}, [WG_BLACK] = {543184,215,200},
    [JA_LEATHER] = {540842,239,186}, [JA_RED]   = {540842,239,186},
    [JX_STEEL]   = {541102,216,200}, [JC_GI]    = {540972,205,193},
    [LK_BLACK]   = {541492,232,197}
};

static int vs_hot(int v) { return v > 23 ? v - 23 : 0; }
static uint16_t vs_satin(int l) {
    int a = 1 + l*l/84 + vs_hot(l);
    return outfit_rgb(a,a,a + (a >= 3) + (a >= 7));
}
static uint16_t vs_blue(int l) {
    int h = vs_hot(l);
    return outfit_rgb(l/7 + h, l*2/5 + h, l + 1);
}
static uint16_t vs_skin(int l) {
    return outfit_rgb(l+3, l*4/5, l*3/5);
}

/* Use Tanya's guard and braid for the unmasked MK4 Kitana. */
static uint16_t vs_kitana(int x, int y, uint16_t v) {
    int l = outfit_light(v), r = v>>10&31, g = v>>5&31, b = v&31;
    int yellow = g*2 >= r+b+2 && r > b+4;
    int band = x >= 91 && x <= 129 && y >= 66 - (x-96)/3 && y <= 77 - (x-97)/3;
    if (y < 56 || (y < 78 && x <= 129 && !band && !yellow)) return v;
    int arm = (x < 74 && y >= 102) || (x > 158 && y > 89 && y < 154);
    int hand = (x < 30 && y <= 129) || (x >= 155 && x < 184 && y >= 106 && y < 139);
    if (band || (y < 78 && yellow))
        return vs_satin(12 + abs(x-115)/3 + (y-65)/2);
    if (arm || hand) {
        if (hand && !yellow) return v;
        return yellow || y > 136 || (x < 49 && y > 126) ? vs_satin(l) : v;
    }
    int neck = 95 - abs(x-103)/2;
    int front = x >= 79 - (y-82)/4 && x <= 139 + (y-82)/2 && y >= neck && y >= 82;
    int side = x < 100 ? (100-x)/2 : (x>135 ? (x-135)/2 : 0);
    if (y >= 163) {
        int hip = y - 163;
        if (x >= 98 + hip/3 && x < 158 - hip*2/5)
            return vs_satin(10 + side/2 + (x-101)/7 + l/5);
        return yellow && x<157 ? vs_skin(21) : v;
    }
    int cup = (x-137)*(x-137) + (y-108)*(y-108);
    int edge = 119 - (y-85)/4;
    int high = y-85;
    int inlay = y < 122 && y >= 84 && x > 74 && x < 157 &&
                x < 122 + (y-83)*2 && x >= 89 - (y-83) &&
                ((x >= edge && x <= 121 + high) || cup < 275 ||
                 (x >= 89-high/2 && x < 94-high/3 && y < 104) ||
                 (y >= 104 && x <= 88+(y-104)/3) || y > 117 - abs(x-101)/2);
    if (y >= 84 && y < 119 && x >= 82 && x < 119 && !inlay &&
        (l < 12 || yellow)) return vs_skin(23 + (x-82)/6);
    if ((y >= 119 && x >= 76 && x < 156) || inlay || (front && (yellow || l < 9))) {
        int sheen = y >= 128 ? 6 - abs(x-141)/3 :
                    15 - abs(y-102)/2 - abs(x-136)/2;
        int light = 10 + (sheen > 0 ? sheen : 0) + l/6;
        return vs_satin(light);
    }
    return yellow ? vs_satin(l) : v;
}

/* Refit fabrics on the corresponding front plate. Keep the fingers,
 * faces, sunglasses and weapons in their original light. */
static uint16_t vs_martial(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), b = v&31, r = (v>>10)&31;
    if (suit == JX_STEEL) {
        if (y < 53 || (y < 66 - abs(x-94)/4 && x < 137)) return v;
        if (y > 176 + (x-103)/5 && x < 116) return vs_satin(l);
        if (x < 51 || (x > 148 && y > 111) || b > r) return outfit_steel(3 + l);
        int shine = 11 - abs(y-110) / 2 - abs(x-116)/5;
        return outfit_steel(l + 4 + (shine > 0 ? shine : 0));
    }
    if (suit == RA_BLUE || suit == RA_RED) {
        if (y < 34 && x < 164) {
            int d = (x-100)*(x-100)/32 + (y-14)*(y-14);
            if (d < 21) return outfit_steel(l+6);
            return outfit_steel(l*3/4 + 3 + outfit_glint(x,y)/2);
        }
        if ((y < 67 && x > 66 && x < 126) || (r > b + 2 &&
            ((x < 30 && y > 106 && y < 152) || (x >= 142 && x < 189 && y >= 168)))) return v;
        if (b > r + 2 && x >= 57 && x < 174) {
            int t = (b + l)/2;
            return suit == RA_BLUE ? vs_blue(t) : outfit_rgb(t, t/6+vs_hot(t), t/7+vs_hot(t));
        }
        if (x < 79 - (y-114)/4 || x >= 151 + (y-115)/5)
            return x > 151 && x + y/2 < 241 && l < 12 ? outfit_steel(l) : vs_satin(l+3);
        if (y < 98 - abs(x-100)*2/3 || y > 164 || x < 75 || x > 138) return vs_satin(l);
        int bar = (y + (x-98)*(x-98)/188)%14;
        return outfit_steel(bar < 3 ? 4 : l*3/4 + 6 - bar/2);
    }
    if (suit == JC_GI) {
        if (y <= 54 || (x < 24 && y > 109 && y < 136 && r>b) ||
            (y > 155 && x >= 110 && x < 150 && r > b)) return v;
        int mid = 79 + (y-72)/6;
        int edge = abs(x-mid) - (34-(y-70)/3);
        if (edge <= -4 && y < 174) return v;
        if (edge <= 2 && y < 176) return vs_blue(13+l/2);
        if (y >= 141 && (x < 36 || x >= 148)) return vs_blue(3+l*2/3);
        if (x > 141 && y > 92 && abs(y-103+(x-171)/3) < 4) return outfit_steel(l);
        return vs_satin(l+3);
    }
    if (suit == LK_BLACK) {
        if (y < 60 || (l < 6 && y < 77)) return b > r+3 ? vs_satin(l+3) : v;
        if ((x < 36 && y < 113 && r > b) || (y > 151 && x >= 134 && x < 184 && r > b)) return v;
        if ((y >= 111 && x <= 39 + (y-135)/4) || (y >= 147 - (x-184)/3 && x >= 172)) {
            if (l < 4) return v;
            if (b > r || x < 10 || (x > 168 && x < 187)) return outfit_steel(l+8);
            if (((x+2*y)%23 < 3) || (abs(x-2*y)%17 < 2)) return vs_satin(12);
            return vs_skin(l+1);
        }
        int d = abs(x - (89 + (y-67)/9));
        if (d <= 26 - (y-67)/5 && y < 179) return v;
        if (d < 31 - (y-67)/5) return outfit_black(l/2);
        return vs_satin(4 + l*4/5);
    }
    return v;
}

static int vs_clamp(int x, int top) { return x < 0 ? 0 : x > top ? top : x; }
static uint16_t vs_jarek(unsigned suit, int x, int y, uint16_t v) {
    int red = suit == JA_RED, l = outfit_light(v);
    if (y > 145 && x > 92 && y > 161 - (x-134)/3) {
        if (red && (v>>5&31) > (v>>10&31)) return outfit_dye(l+4,24,2,2);
        return v;
    }
    if (y < 43 || (x < 95 && y < 74 - (x-73)) || (x >= 157 && y < 102)) return v;
    if (x > 158 || x < 56 + (y-87)/3) {
        if (red && x < 51 && y > 148) return outfit_dye(l+1,23,4,3);
        return v;
    }
    int h = y - 40;
    int center = 88 + h*3/8;
    int u = (x-center)*6/5 + 48;
    if ((x-135)*(x-135)+(y-62)*(y-62) < 529)
        return outfit_jarek(suit,160+vs_clamp(x-112,47),y-41,v);
    if (u < 0 || u > 95) return red ? outfit_dye(l+3,19,3,2) : outfit_dye(l,15,8,5);
    return outfit_jarek(suit,u,vs_clamp(25+h*4/5,168),v);
}

static uint16_t vs_fujin(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), bronze = suit == WG_BRONZE;
    if (y < 59 || (x < 90 && y < 82) || (x < 52 && y >= 94)) return v;
    if (x > 129 && y >= 160) {
        if (x < 172 && y <= 191 && (v>>10&31) > (v&31)+4) return v;
        return bronze ? outfit_gold(l+2) : vs_satin(l+3);
    }
    if (x > 134 + (y-59)/4 || x < 38 + (y-108)/2) return v;
    if (y >= 181 - (x-116)/4) return bronze ? v : vs_satin(l);
    int u = 32+(x-91-(y-105)/3)/2;
    int h = 21 + (y-103+(x-71)/3)*2/5;
    if (u < 2 || u > 62 || h >= 58) return vs_satin(l);
    return outfit_fujin(suit,256+u,vs_clamp(h,57),v);
}

static struct vs_sheet wardrobe_sheet(unsigned suit) {
    return suit < PROTO_COUNT ? vs_sheets[suit] : (struct vs_sheet){0};
}

static uint16_t prototype_vs_pixel(unsigned suit, int x, int y, uint16_t v) {
    if (!(v & 0x8000u)) return 0;
    switch (suit) {
    case JA_LEATHER: case JA_RED: return vs_jarek(suit,x,y,v);
    case WG_BRONZE: case WG_BLACK: return vs_fujin(suit,x,y,v);
    case JX_STEEL: case RA_BLUE: case RA_RED: case LK_BLACK: case JC_GI:
        return vs_martial(suit,x,y,v);
    case KI_MK4: return vs_kitana(x,y,v);
    default: return v;
    }
}

/* The common pose quad is 234 x 200. Keep the crop against the
 * outside edge. Larger plates lose up to five columns on each side. */
static int prototype_vs_sheet(uint16_t *out, unsigned suit) {
    struct vs_sheet src = wardrobe_sheet(suit);
    if (!src.lba) return 0;
    enum { SECTORS = (64 + 1024 * PORTRAIT_H + 2047) / 2048 };
    uint8_t *raw = malloc(2048 * SECTORS);
    if (!raw) return 0;
    int ok = kr_disc_read(src.lba, SECTORS, raw) == SECTORS &&
             meat_word(raw) == 0x76312e30 && meat_word(raw+4) == 0x40040 &&
             meat_word(raw+32) == 0x01000200;
    if (ok) {
        int dx = PORTRAIT_W - src.width, dy = PORTRAIT_H - src.height;
        if (dx < 0) dx /= 2;
        memset(out, 0, PORTRAIT_W * PORTRAIT_H * sizeof *out);
        for (int y = 0; y < src.height; ++y) {
            for (int x = 0; x < src.width; ++x) {
                if ((unsigned)(x+dx) >= PORTRAIT_W) continue;
                const uint8_t *p = raw + 64 + y*1024 + 2*x;
                uint16_t v = (uint16_t)(p[0] | p[1]<<8);
                out[(y+dy)*PORTRAIT_W+x+dx] = prototype_vs_pixel(suit,x,y,v);
            }
        }
    }
    free(raw);
    return ok;
}

/* The second quad is a 128 x 100 silhouette. Rebuild it from the
 * actual figure instead of leaving a different fighter in the page. */
static void prototype_vs_pack(uint8_t *img, const uint16_t *art) {
    memset(img, 0, 0x40000);
    for (unsigned y = 0; y < PORTRAIT_H; ++y) {
        for (unsigned x = 0; x < PORTRAIT_W; ++x) {
            unsigned v = art[y*PORTRAIT_W + x];
            if (!v) continue;
            uint8_t *pixel = img + 1024*y + 2*x;
            pixel[0] = (uint8_t)v;
            pixel[1] = (uint8_t)(v>>8);
            uint8_t *shadow = img + 1024*(y/2) + 2*(234 + x*128/PORTRAIT_W);
            shadow[0] = 0xef;
            shadow[1] = 0xbd;
        }
    }
}

#endif
