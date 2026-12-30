/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_NINJA_H
#define MKG_PROTOTYPE_NINJA_H

/* SC_G. The PC/Dreamcast tabard still needs a side and back, both
 * projected separately from the breastplate. Keep the eye strip. */
static uint16_t outfit_scorpion(int x, int y, uint16_t v) {
    int l = outfit_light(v);
    if (outfit_box(x,y,224,76,96,56)) {
        int d = abs(abs(x-272)-21);
        if (d < 7 && abs(y-109) <= 3) return outfit_rgb(31,29,24);
        return v;
    }
    if (outfit_box(x,y,432,138,48,40)) {
        int slat = (x-432)%6;
        if (abs(x-456) < 14 && y > 152 && slat < 2) return outfit_black(l);
        return outfit_steel(l + 1);
    }
    if (outfit_box(x,y,224,0,192,74)) {
        int u = (x-224)%96, dx = abs(u-48);
        int light = 21 - dx*dx/100 + l/5 + (int)(outfit_grain(x,y)%3);
        if (x >= 320) {
            if (y < 6 + dx/3 || dx < 2) light -= 5;
            return outfit_dye(light, 26, 16, 11);
        }
        int d = y - (29 + dx/4 + (int)(outfit_grain(x,y)%5));
        if (d < 0 || dx > 41 - y/5) {
            if (y < 8 && dx < 15) return outfit_black(l);
            return outfit_dye(light, 28, 17, 11);
        }
        /* A broken row of pale ribs within the red paint, with a
         * narrow dark sternum running down the center. */
        int h = (y + 4 + dx/4 + (int)(outfit_grain(x,y)%2)) % 10;
        if (dx > 3 && dx < 27 - y/11 && h < 5 && d > 3)
            return outfit_dye(light + 1 - h*2, 30, 20, 16);
        return outfit_dye(light + (h < 7 ? 0 : -5), dx < 3 ? 13 : 24, 3, 2);
    }
    if (outfit_box(x,y,48,112,48,50)) return v;
    if (outfit_box(x,y,48,164,96,44)) {
        int a = (x - 48) % 54, b = y - 164;
        if (a < 5 || abs(a - b) < 5 || abs(a + b - 44) < 5) return outfit_black(l);
        return a > 11 && a < 34 ? outfit_dye(l+2, 24,5,4) : v;
    }
    if (outfit_box(x,y,336,180,48,30) || outfit_box(x,y,192,184,48,30)) {
        if ((v&31) >= ((v>>5)&31)) return outfit_black(l);
        return outfit_dye(l, 22, 13, 9);
    }
    if (outfit_box(x,y,80,0,120,110) || outfit_box(x,y,0,0,48,168) ||
        outfit_box(x,y,192,138,24,32) || outfit_box(x,y,192,214,144,22) ||
        outfit_box(x,y,384,186,48,28) || outfit_box(x,y,288,180,48,30) ||
        outfit_box(x,y,432,216,48,18) || outfit_box(x,y,416,74,24,62) ||
        outfit_box(x,y,482,0,22,69) || outfit_box(x,y,368,76,48,52) ||
        outfit_box(x,y,144,138,48,48) || outfit_box(x,y,320,76,48,52))
        return outfit_black(l + (l <= 12 ? 5 : 0));
    return v;
}

static uint16_t outfit_noob(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), violet = suit == NOOB_VIOLET;
    int r = (v>>10)&31, g = (v>>5)&31, b = v&31;
    if (outfit_box(x,y,48,112,96,50)) {
        if (b > r && b > g) {
            int t = (b - r)*2;
            return violet ? outfit_rgb(t-11,t+2,t+3) : outfit_rgb(t+3,t-7,t-22);
        }
        return violet ? outfit_dye(l+4,19,3,25) : outfit_dye(l+2,29,6,4);
    }
    if (outfit_box(x,y,392,0,96,74)) return outfit_steel(l+1);
    if (outfit_box(x,y,200,0,192,74)) {
        int d = abs((x-200)%96 - 48);
        int edge = 19 - y/10;
        int hi = (y+2)%15;
        int t = 15 + l - d*d/73 - (hi < 3 ? 5 : 0);
        if (d <= edge) {
            if (edge-d <= 2) return outfit_steel(14+l);
            if (violet) {
                if (y < 6) return outfit_dye(t, 13,2,16);
                if (y > 14 && y < 33 && abs(d + (y-18)/2 - 10) < 2) return outfit_steel(t+4);
                return outfit_steel(t-3);
            }
            return outfit_dye(t, 22,4,3);
        }
        if (d == edge+5) return outfit_steel(l+5);
        return violet ? outfit_dye(l + 6,12,8,16) : outfit_black(l+7);
    }
    if (outfit_box(x,y,144,150,106,48) || outfit_box(x,y,360,76,48,52) ||
        outfit_box(x,y,264,76,48,52) || outfit_box(x,y,360,128,48,48)) {
        if (x < 250 && abs(x-204) <= 6) {
            if (abs(x-204) >= 4) return outfit_steel(11+l);
            return outfit_black(l);
        }
        return violet ? outfit_dye(l+8,18,4,22) : outfit_dye(l+5,27,5,4);
    }
    if (outfit_box(x,y,368,182,38,22) || outfit_box(x,y,48,162,48,44))
        return outfit_steel(l+3);
    return v;
}

static uint16_t outfit_subzero(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), blue = suit == SZ_STEEL;
    if (outfit_box(x,y,64,102,64,50)) {
        int d = abs(x-96), h = y-102;
        int t = 8 + l/2 + (v&31)/4 + outfit_glint(x,h)/2;
        int inset = d + (h < 10 ? 10-h : 0);
        if (h < 7 + d/2 && h > 3 + d/2) return outfit_steel(t+9);
        if (inset <= 6 && h > 11) {
            if (h < 15 || h%7 < 3) return outfit_black(l/2);
            return outfit_steel(t-3);
        }
        if (inset <= 9) return outfit_steel(t+4);
        if (d > 12 && d < 24 && h > 17 + d/3 && h < 41 && (h+d/2)%7 < 3)
            return outfit_black(l/2);
        return blue ? outfit_dye(t,21,21,24) : outfit_dye(t,22,19,21);
    }
    if (outfit_box(x,y,160,132,96,48)) {
        if (y < 146) return outfit_steel(11 + (l%7) - (y > 143 ? 6 : 0));
        return v;
    }
    if (outfit_box(x,y,184,0,192,74)) {
        int d = abs((x-184)%96 - 48), shine = outfit_glint(x,y);
        int t = 13 + l/3 + shine/2 - (d-18)*(d-18)/48;
        if (y < 11 && d < y + 12) {
            if (d < 4 && y > 4) return outfit_steel(t+5);
            return outfit_steel((y%4 == 0 ? 3 : 9) + shine);
        }
        if (x >= 280) {
            int edge = abs(d - (30-y/8));
            if (d < 6 || edge < 3) return outfit_steel(t + shine);
            if (d < 12 || edge < 6) return outfit_black(t);
            return outfit_dye(t,7,15,24);
        }
        /* Domed plates at the collar, split into three smaller facets
         * below each arm. The inlay on the second suit is solid. */
        if (y < 40) {
            int ring = (d-18)*(d-18) + (y-24)*(y-24)*2;
            if (ring < 260) {
                int spec = 17 - abs(2*y+d-49);
                int level = 20 + shine/2 + l/4 - ring/22 - (y-22)/3;
                if (spec > 9) level += spec-9;
                if (!blue && y < 18 && d > 14) level -= 6;
                return outfit_dye(level,6,15,25);
            }
            if (ring < 292) return outfit_black(t);
            if (ring < 349) return outfit_steel(t + (y > 23 ? 4 : -3));
            if (d > 38 && y < 26) return outfit_steel(t + shine);
            return outfit_black(t-2);
        }
        int edge = d + (y-40)/5;
        if (edge > 36 || (y > 63 && d < 8)) return outfit_black(t);
        if (edge > 31) return outfit_steel(t-2);
        if (d < 3) return outfit_steel(t+2);
        int rib = (y - 40 + abs(d-9)/3)%14;
        if (d < 15 && y >= 42) {
            if (rib < 3 || d == 14) return outfit_black(t-4);
            if (rib < 6 || d <= 5) return outfit_steel(t+8-rib);
            return outfit_dye(t + shine/2,10,16,24);
        }
        if (rib < 3 || edge >= 29) return outfit_steel(t + (rib==1 ? 2 : -5));
        return outfit_dye(t+5-rib/2,5,14,25);
    }
    if (outfit_box(x,y,440,180,64,28)) {
        if (x < 456) return outfit_steel(l+3);
        return blue ? outfit_dye(l + 3, 6,13,26) : v;
    }
    if (outfit_box(x,y,64,0,94,102)) return outfit_steel(l*2/3 + outfit_glint(x,y));
    if (outfit_box(x,y,184,76,96,56)) {
        int d = abs((x-184)%48-24);
        return y < 90 && d < 20 ? outfit_steel(14+l/2) : outfit_dye(l+1,5,13,25);
    }
    if (outfit_box(x,y,376,0,64,74)) return blue ? outfit_dye(l+5, 3,8,20) : v;
    if (outfit_box(x,y,0,0,32,112) || outfit_box(x,y,160,0,24,84))
        return blue ? v : outfit_steel(l+4);
    if (outfit_box(x,y,440,210,64,26) || outfit_box(x,y,0,198,64,26) ||
        outfit_box(x,y,304,190,48,28)) return blue ? v : outfit_steel(l);
    if (outfit_box(x,y,392,142,48,42) || outfit_box(x,y,456,74,48,54))
        return outfit_steel(l+2);
    return v;
}

static uint16_t outfit_scales(int x, int y, int l) {
    int u = (x + 3*(y/6 & 1)) % 7, v = y % 6;
    int edge = abs(u - 3)*2 + abs(v - 3);
    int t = 6 + l/2 + (edge < 6 ? 2-v/2 : -3);
    return outfit_dye(t, 13,23,19);
}

static uint16_t outfit_reptile(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v);
    if (suit == RE_HOOD) {
        /* Both palms use one solid 2x2 patch, separate from the fingers.
         * The swatch directly above it also colors the hips. */
        if (outfit_box(x,y,508,2,2,2)) return outfit_rgb(4,10,7);
        if (outfit_box(x,y,104,166,48,29)) return outfit_scales(x,y,l+4);
        if (outfit_box(x,y,410,182,102,26) || outfit_box(x,y,200,168,116,26))
            return outfit_black(l+6);
        return v;
    }
    /* A flat two-texel swatch, apart from both pelvis projections. */
    if (outfit_box(x,y,472,92,2,2)) return outfit_rgb(5,10,8);
    if (outfit_box(x,y,384,0,96,90)) {
        int dx = abs(x-432);
        if (abs(y-20) <= 2 && abs(dx-20) <= 9 && abs(dx-20) + 2*abs(y-20)<10)
            return outfit_rgb(31,30,9);
        if (abs(y-20) <= 4 && abs(dx-20) < 14) return outfit_black(l);
        return outfit_steel(6 + l - dx/12);
    }
    if (outfit_box(x,y,66,106,62,66) || outfit_box(x,y,128,176,48,46) ||
        outfit_box(x,y,128,224,48,24)) return outfit_steel(l+5);
    if (outfit_box(x,y,0,0,64,104) || outfit_box(x,y,192,0,64,98)) {
        int d = abs(x%64 - 32);
        if (y > 61 - d/3) return outfit_scales(x,y,l);
        int pec = (d-13)*(d-13) + (y-41)*(y-41);
        int spec = pec < 200 ? 8 - pec/25 : 0;
        return outfit_steel(9 + l/2 + spec);
    }
    if (outfit_box(x,y,384,92,48,90)) return x < 407 ? outfit_steel(l) : outfit_scales(x,y,l);
    if (outfit_box(x,y,256,100,64,68) || outfit_box(x,y,128,100,64,74) ||
        outfit_box(x,y,176,212,64,30) || outfit_box(x,y,320,0,32,98) ||
        outfit_box(x,y,480,0,32,88) || outfit_box(x,y,384,222,48,28))
        return outfit_scales(x,y,l);
    if (outfit_box(x,y,128,0,32,100) || outfit_box(x,y,344,98,24,62)) {
        int h = y < 100 ? y : y - 98;
        if (h < 24) return outfit_scales(x,y,l);
        int wrap = (h + x/4) % 12;
        return outfit_dye((wrap < 2 ? 7 : 19) + l/3, 25,25,23);
    }
    if (outfit_box(x,y,176,176,48,34) || outfit_box(x,y,376,182,51,38) ||
        outfit_box(x,y,451,192,21,22))
        return outfit_dye(13 + l/2 + x%9, 25,25,23);
    if (outfit_box(x,y,432,92,35,86) || outfit_box(x,y,40,174,24,38) ||
        outfit_box(x,y,320,98,24,29) || outfit_box(x,y,320,196,24,12))
        return outfit_steel(l+4);
    return v;
}

#endif
