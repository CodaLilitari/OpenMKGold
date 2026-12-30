/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_FIELD_H
#define MKG_PROTOTYPE_FIELD_H

/* SB_G has broad, overlapping, irregular gray spots. Warp both axes
 * before selecting the nearest patch. Keep the shading under the print. */
static uint16_t outfit_fatigue(int x, int y, int l) {
    x += 12 + (int)(outfit_grain(x/3,y/5)%3);
    y += 12 + (int)(outfit_grain(x/4,y/3)%3);
    int nearest = 300, color = 0;
    for (int j = y/6-1; j <= y/6+1; ++j)
        for (int i = x/8-1; i <= x/8+1; ++i) {
            unsigned seed = outfit_grain(i, j);
            int dx = x - i*8 - (int)(seed%7), dy = y - j*6 - (int)((seed/5)%6);
            if (dx*dx + 2*dy*dy < nearest) {
                nearest = dx*dx + 2*dy*dy;
                color = 6 + (int)(seed/64)*3;
            }
        }
    int value = color + (l-8)/4;
    return outfit_rgb(value,value,value+1);
}

/* SB_GEO parts 2 and 29 have the same cap in the normal and frozen
 * heads. Fold both sides of the bill back onto the hairline. In ME_GEO
 * the extra shoulder sash would cover the ink. Collapse its one strip
 * without renumbering joints used by the fight and finisher scripts.
 * All edits are copies of XYZ fields within this seat's private GEO. */
static int outfit_fit_part(uint8_t *geo, unsigned bytes, unsigned part, int cap) {
    unsigned entry = 32*(part+1), groups = cap ? 14 : 1;
    if (bytes < 64 || entry > bytes-32 || (meat_word(geo+entry)>>16) != groups ||
        meat_word(geo+entry+4) > bytes-entry-4) return 0;
    unsigned start = entry + 4 + meat_word(geo+entry+4), strip = start;
    for (unsigned i = 0; i < groups; ++i) {
        if (strip > bytes-32) return 0;
        unsigned count = meat_word(geo+strip+4)>>16;
        if (count > (bytes-strip-32)/32 || (!i && count != (cap ? 40u : 127u)) ||
            (i==13 && count != 12)) return 0;
        if (i+1 < groups) strip += 32*(1+count);
    }
    uint8_t *first = geo + start + 32 + 12, *last = geo + strip + 32 + 12;
    if (cap) {
        for (int i = 0; i < 10; i += 2) {
            memcpy(first + (i+1)*32, first+i*32, 12);
            memcpy(last + (i+1)*32, last+(i+2)*32, 12);
        }
        memcpy(first + 39*32, first + 38*32, 12);
    } else {
        for (int i = 1; i < 127; ++i) memcpy(first + i*32, first, 12);
    }
    return 1;
}

/* Match the unarmored shoulder line of the early Scorpion outfit.
 * SC_GEO shares its sharp outer seam between front and back strips.
 * Fold both copies inside the shoulder of each model. The result
 * falls below the cutoff, so a repeat upload is a no-op. */
static int outfit_slope(uint8_t *geo, unsigned bytes, unsigned part) {
    unsigned entry = 32*(part+1);
    if (entry + 32 > bytes || (meat_word(geo+entry)>>16) != 27 ||
        meat_word(geo+entry+4) > bytes-entry-4) return 0;
    unsigned strip = entry + 4 + meat_word(geo+entry+4);
    for (unsigned i = 0; i < 27; ++i) {
        if (strip > bytes-32) return 0;
        unsigned n = meat_word(geo+strip+4)>>16;
        strip += 32;
        if (n < 3 || n > (bytes-strip)/32) return 0;
        for (unsigned k = 0; k < n; ++k, strip += 32) {
            float x, y;
            memcpy(&x, geo+strip+12, 4);
            memcpy(&y, geo+strip+16, 4);
            if (!(fabsf(x) > .23046875f && fabsf(x) < .3046875f && y < -.3125f && y > -.50f)) continue;
            float edge = fabsf(x) - .203125f;
            x = copysignf(.203125f + edge*.25f,x);
            y += edge*.75f;
            memcpy(geo+strip+12, &x, 4);
            memcpy(geo+strip+16, &y, 4);
        }
    }
    return 1;
}

static int outfit_fit(uint8_t *geo, unsigned suit) {
    unsigned bytes = prototype_source(suit)->bytes;
    if (meat_word(geo) != 0x76312e30u || meat_word(geo+4) != bytes) return 0;
    int live, frozen;
    if (suit == SB_CAMO || suit == SB_CRIMSON) {
        live = outfit_fit_part(geo, bytes, 2, 1);
        frozen = outfit_fit_part(geo, bytes, 29, 1);
    } else if (suit == ME_INK) {
        live = outfit_fit_part(geo, bytes, 10, 0);
        frozen = outfit_fit_part(geo, bytes, 27, 0);
    } else if (suit == SC_RIBS) {
        live = outfit_slope(geo, bytes, 1);
        frozen = outfit_slope(geo, bytes, 22);
    } else return 0;
    return live || frozen;
}

/* Reuse the blonde streaks from the side of the same head. */
static void outfit_sonya_crown(uint8_t *img) {
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 32; ++x) {
            int u = 428 + 2*y + x/3, v = 105 + (x*5+y)/9;
            const uint8_t *src = img + 2*(512*v + u);
            uint16_t hair = outfit_dye(outfit_light((uint16_t)(src[0] | src[1]<<8)) - 3,24,18,12);
            uint8_t *to = img + 2*((132+y)*512 + x);
            to[0] = (uint8_t)hair;
            to[1] = (uint8_t)(hair >> 8);
        }
}

static uint16_t outfit_crimson(int l) {
    l = outfit_limit(l);
    int gloss = l > 24 ? (l-24)*2 : 0;
    return outfit_rgb(l+1, gloss, l/4+gloss);
}

static uint16_t outfit_sonya(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), camo = suit == SB_CAMO;
    int t = 12 + l/2;
    if (outfit_box(x,y,128,0,128,96)) {
        int dx = abs(x%64 - 32);
        if (camo) {
            if (y <= 18 || dx >= 15 + (y-18)/2 || (dx < 7 && y < 31-dx/2)) {
                if (((v>>10)&31) > ((v>>5)&31)+2 && y < 22) return v;
                return outfit_dye(12 + l/2, 30,21,17);
            }
            return y < 89 ? outfit_fatigue(x,y,l) : outfit_black(l);
        }
        if (y > 87) return outfit_crimson(8+(y-87)/2);
        if (y < 18) return outfit_crimson(16 + l/3 - dx/3 - (y<4 ? 4 : 0));
        int z = dx - 12;
        if (x < 192 && y > 24 && y < 58) {
            int oval = 3*z*z + 2*(y-42)*(y-42);
            int shine = 100 - z*z*3 - (y-37)*(y-37)*4;
            t = oval < 510 ? 25 - oval/39 : 11 + (y-24)/6 + l/5;
            if (oval >= 449 && oval < 585) t = 6 + abs(oval-517)/10;
            if (y > 47 && oval < 510) t -= (y-47)/2;
            if (shine > 0) t += shine/13;
        } else if (x < 192 && y >= 58) {
            int w = 15 - (y-58)/9, q = (y-58)%10;
            int spec = 15 - (dx-7)*(dx-7)/3 - (q-4)*(q-4);
            if (dx >= w) t = 14 - (dx-w)/4 + l/5;
            else if (dx < 2 || dx == w-1 || q == 0) t = 5;
            else t = 23 - (q-3)*(q-3)/3 - abs(dx-7) + (spec>0 ? spec/2 : 0);
        } else t = 21 - dx/4 + (l-8)/3;
        return outfit_crimson(t);
    }
    if (outfit_box(x,y,352,98,32,31)) {
        int u = x-368, v0 = y-113;
        return camo ? outfit_fatigue(x,y,l) : outfit_crimson(23 - (u*u+v0*v0)/22 + (l-10)/4);
    }
    if (outfit_box(x,y,192,98,64,62) || outfit_box(x,y,192,180,32,10) ||
        outfit_box(x,y,480,168,16,12) || outfit_box(x,y,100,146,2,2)) {
        if (camo) return y < 108 || y >= 180 ? outfit_black(l+6) : outfit_fatigue(x,y,l);
        int h = y-98;
        return outfit_crimson(abs(abs(x-224)*2 - (60-h)) < 3 ? 6 : t);
    }
    if (outfit_box(x,y,384,0,64,96) || outfit_box(x,y,384,96,16,88)) {
        int h = y >= 96 ? y-96 : y;
        if (camo) {
            if (h < 22 || h >= 64) return outfit_fatigue(x,y,l);
            return outfit_dye(16 + l/3,29,20,16);
        }
        return outfit_crimson(h == 64 ? 9 : t);
    }
    if (outfit_box(x,y,320,174,64,10) || outfit_box(x,y,64,130,16,24) ||
        outfit_box(x,y,96,128,32,18) || outfit_box(x,y,102,146,4,2)) {
        if (!camo) return outfit_dye(t,27,1,5);
        return y >= 174 ? outfit_black(l+3) : outfit_fatigue(x,y,l);
    }
    if (outfit_box(x,y,320,152,64,22) || outfit_box(x,y,0,156,64,18) ||
        outfit_box(x,y,192,162,64,17) || outfit_box(x,y,32,100,64,26) ||
        outfit_box(x,y,98,146,2,2)) {
        if (!camo) return outfit_crimson(t + 3 - abs(y%18-9)/2);
        return outfit_dye(12 + l/2,30,21,17);
    }
    if (outfit_box(x,y,0,132,32,16) || outfit_box(x,y,96,146,2,2))
        return outfit_dye(14+l/3,28,21,13);
    return v;
}

/* A second retail source supplies matching detail without adding a
 * new asset or requiring either prototype. Read only the rows used. */
static uint8_t *outfit_panel(unsigned lba, unsigned rows) {
    unsigned count = (64 + 1024*rows + 2047) / 2048;
    uint8_t *page = malloc(count * 2048);
    if (page && kr_disc_read(lba, count, page) == count && meat_word(page) == 0x76312e30 &&
        meat_word(page+4) == 0x40040 && meat_word(page+32) == 0x01000200) return page;
    free(page);
    return NULL;
}

/* Stencil the round dragon from the player's MODE_SEL.IMG onto the
 * back of SB_E. Only the top 90 rows are needed. A failed read leaves
 * a plain red panel. No image data is embedded in this recipe. */
static void outfit_medallion(uint8_t *img) {
    uint8_t *page = outfit_panel(239294, 90);
    if (page) {
        for (int y = -19; y <= 19; ++y) {
            for (int x = -19; x <= 19; ++x) {
                if (x*x + y*y > 19*19) continue;
                int u = 68 + x*40/19, t = 53 + y*35/19;
                const uint8_t *q = page + 64 + 2*(t*512 + u);
                if (outfit_light((uint16_t)(q[0] | q[1]<<8)) > 5 && x*x+y*y < 17*17) continue;
                uint8_t *dst = img + 2*((y+44)*512 + x+224);
                dst[0] = 1;
                dst[1] = 0x84;
            }
        }
    }
    free(page);
}

static uint16_t outfit_jax(int x, int y, uint16_t v) {
    int l = outfit_light(v);
    if (outfit_box(x,y,192,0,192,108)) {
        int d = abs(x%96 - 48);
        int front = x < 288;
        int shine = 13 - ((d-15)*(d-15) + (y-47)*(y-47)*2)/23;
        int value = 10 + l/2 + (shine > 0 ? shine : 0);
        if (y < 25 && d < 19) value += 5;
        if (front && abs(59 - y - d*d/128) < 3) value -= 8;
        if (front && y > 61) value -= d/6;
        return outfit_steel(value);
    }
    if (outfit_box(x,y,64,194,64,56) || outfit_box(x,y,224,190,32,26)) return outfit_steel(5+l);
    if (outfit_box(x,y,384,88,96,84) || outfit_box(x,y,392,172,96,66) ||
        outfit_box(x,y,288,108,32,76) || outfit_box(x,y,480,84,32,76) ||
        outfit_box(x,y,160,122,32,64) || outfit_box(x,y,384,0,32,88))
        return outfit_black(l+6);
    return v;
}

static uint16_t outfit_cage(int x, int y, uint16_t v) {
    int l = outfit_light(v);
    if (outfit_box(x,y,192,0,192,106)) {
        int d = x%96 - 48, edge = abs(d);
        if (y < 16) return v;
        if (x < 288) {
            int right = 26 - (y-16)/2, left = 23 - (y-16)/3;
            if (d < right && d > -left) return v;
            if (abs(d - right + 1) < 5 || (y < 72 && abs(d+left) < 5))
                return outfit_dye(l+1, 4,9,21);
            if (y < 35 && edge > 24 && y > 52-edge) return outfit_steel(l);
        } else if (y < 29 && edge < 26) return outfit_black(l);
        if (y > 92) return outfit_dye(l+2,4,9,22);
        return outfit_black(l+2);
    }
    if (outfit_box(x,y,176,194,64,30)) {
        if (x < 181 || (x>=194 && x<=198)) return outfit_steel(l+2);
        return outfit_black(l+3);
    }
    if (outfit_box(x,y,320,184,58,36) || outfit_box(x,y,314,222,64,26)) {
        if (x > 364) return outfit_black(l+3);
        return outfit_dye(l+1, 7,10,19);
    }
    return v;
}

/* ME_E_GEO contains both bare torso panels under the jacket. The
 * order is reversed from ME_GEO: front on the left, back on the right. */
static void outfit_bare_torso(uint8_t *img) {
    uint8_t *page = outfit_panel(237643, 84);
    if (!page) return;
    for (unsigned y = 0; y < 84; ++y) {
        unsigned off = (512*y + 96)*2;
        memcpy(img+off, page+64+off+96*2, 96*2);
        memcpy(img+off+96*2, page+64+off, 96*2);
    }
    free(page);
}

/* ME_G keeps the teal sash, replaces the white stripes with a pair
 * of black strokes, and repeats them on the outer upper arm. */
static uint16_t outfit_kai(int x, int y, uint16_t v) {
    int l = outfit_light(v);
    int r = (v>>10)&31, b = v&31;
    if (outfit_box(x,y,96,0,192,115)) {
        int u = x%96 - 48;
        if (y >= 84) return outfit_dye(l+6,3,16,20);
        if (x >= 192 && y >= 41) {
            int a = 2*u - (y-69), b0 = 3*u + y-66;
            if ((y>50 && abs(a) <= (y-48)/4) || (abs(b0) <= (y-40)/4)) return outfit_black(5);
            if (y > 72 && abs(u+10)*2 <= y-72) return outfit_black(6);
        }
        if (b + 3 >= r) return outfit_dye(13 + (l-20)/3, 23,15,10);
        return v;
    }
    if (outfit_box(x,y,0,188,64,29)) {
        int h = y-202;
        int sweep = h + (x-39)*(x-39)/112;
        if ((x>8 && x<57 && abs(sweep+1) <= (x<39 ? x-7 : 57-x)/4) ||
            (x>23 && x<61 && abs(2*h - x + 42) < (61-x)/4)) return outfit_black(4);
        return outfit_dye(12 + l/6,23,15,10);
    }
    if (outfit_box(x,y,288,0,96,104)) return v;
    if (outfit_box(x,y,0,0,96,116) && r >= b + 2 && r > ((v>>5)&31)*2+1 && y<86)
        return outfit_dye(l + 4,4,16,23);
    if (outfit_box(x,y,384,216,48,22) || outfit_box(x,y,64,170,32,44) ||
        outfit_box(x,y,448,0,32,98) || outfit_box(x,y,480,98,32,88) ||
        outfit_box(x,y,256,114,32,58) || outfit_box(x,y,384,102,96,90) ||
        outfit_box(x,y,384,0,32,102)) return outfit_dye(l + 5,4,15,20);
    if (outfit_box(x,y,176,192,48,22) || outfit_box(x,y,384,192,48,22))
        return outfit_dye(12 + l/6,23,15,10);
    return v;
}

/* LK_G is already close to Gold's third outfit. The dark headband,
 * inked forearms and light wrist wraps distinguish the April one. */
static uint16_t outfit_liu(int x, int y, uint16_t v) {
    int l = outfit_light(v);
    if (outfit_box(x,y,48,0,96,32) || outfit_box(x,y,368,88,48,76))
        return outfit_black(l);
    if (outfit_box(x,y,384,214,86,31)) {
        int u = x-384, h = y-214;
        if (u >= 69) return outfit_steel(18 + l/2 - ((u+h/5)%7 < 2 ? 4 : 0));
        int p = (u + h/2)%32 - 16, q = (2*h + u)%20 - 10;
        int tip = abs(2*h - 27 - (u%19-9)*(u%19-9)/5);
        int line = abs(2*p+q) < 3 || abs(abs(q) + abs(p)/2 - 10) <= 1;
        int ink = (u>2 && u<66) && (line || tip < 2 || h == 4 || h == 27);
        return outfit_dye(13 + l/4 - (ink ? 10 : 0),26,18,12);
    }
    if (outfit_box(x,y,336,0,32,86) && y>59) return outfit_steel(l+4);
    return v;
}

#endif
