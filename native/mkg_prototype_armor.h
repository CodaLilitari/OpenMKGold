/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_ARMOR_H
#define MKG_PROTOTYPE_ARMOR_H

/* Use the original RA instead of the unlettered third Gi. Its rear
 * emblem and hanging panel are both present on the April designs. */
static uint16_t outfit_raiden(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v);
    int red = suit == RA_RED;
    int r = (v>>10)&31, b = v&31;
    if (outfit_box(x,y,192,0,96,96)) {
        int u = x-240, h = y-48, rr = u*u + h*h;
        int shade = 10 + l/3 + (u + h)/15;
        if (rr < 170) shade = 28 - rr/12;
        else if (rr < 235) shade = 7;
        else if (rr < 1250) shade += 6 - rr/180;
        else shade += (rr/136)%5 - 2;
        return outfit_steel(shade);
    }
    if (outfit_box(x,y,400,0,96,140)) {
        int d = abs(x-448);
        if (y < 70 && d*d + (y-45)*(y-45) < 400) return v;
        if (b > r + 3) {
            int t = l + 3;
            return red ? outfit_dye(t,29,4,4) : outfit_dye(t,4,8,22);
        }
        if (y < 70) return outfit_steel(4 + l*2/3);
        if (d <= 18 - (y - 72)/3) {
            int t = (y-70)%10;
            return outfit_steel(t < 2 ? 5 : 6 + l/2 + t/2);
        }
        return outfit_steel(l*3/4);
    }
    if (outfit_box(x,y,288,0,48,94)) {
        return red ? outfit_dye(l+1,27,2,2) : outfit_dye(l+1,2,7,22);
    }
    if (outfit_box(x,y,96,0,48,116) || outfit_box(x,y,48,196,48,22) ||
        outfit_box(x,y,224,200,48,18) || outfit_box(x,y,464,142,48,44) ||
        outfit_box(x,y,344,188,24,24)) return outfit_black(l - l/5);
    if (outfit_box(x,y,96,178,47,22) || outfit_box(x,y,0,172,46,23))
        return outfit_steel(7 + l*3/4);
    if (outfit_box(x,y,320,146,48,42) || outfit_box(x,y,240,158,48,40) ||
        outfit_box(x,y,144,118,48,60) || outfit_box(x,y,192,96,24,62) ||
        outfit_box(x,y,216,96,24,62) || outfit_box(x,y,176,196,48,22))
        return outfit_steel(l*4/5);
    return v;
}

static uint16_t outfit_fujin(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), bronze = suit == WG_BRONZE;
    if (outfit_box(x,y,256,0,64,74) || outfit_box(x,y,384,0,64,72)) {
        int d = abs(x%64 - 32), shine = outfit_glint(x,y);
        int chest = (d-14)*(d-14) + (y-29)*(y-29);
        int neck = y + d*d/18;
        int arm = d + (y > 35 ? 7 : y/5);
        if (y >= 58) return x < 320 ? v : outfit_gold(10 + y%5);
        if (neck < 18) return bronze ? v : outfit_black(9);
        if (neck < 21) return outfit_gold(neck == 19 ? 25 : 8);
        if (arm > 28 && y < 45) {
            if (arm < 31) return outfit_black(l/2+7);
            return arm > 34 ? outfit_black(l+1) : outfit_steel(11 + l/2);
        }
        if (bronze) {
            uint16_t clasp = outfit_stud(d-14,y-22,8,0);
            if (clasp) return clasp;
            if (abs(d-14) < 8 && y < 22) return outfit_dye(6+l/2,20,6,1);
        } else {
            int rim = y - 45 - d*d/28;
            if (rim >= 0) return rim < 2 ? outfit_gold(23) : outfit_black(l/2+4);
        }
        int t = 13 + l/5 + shine/2 + (y < 37 ? 3 : -4);
        if (chest < 198) t += 7 - chest/17;
        if (y > 48) t += (y-48)/2;
        if (abs(42-y + d/6) <= 1) t -= 5;
        return outfit_dye(t,25,14,5);
    }
    if (outfit_box(x,y,384,74,64,52) || outfit_box(x,y,64,82,32,40) ||
        outfit_box(x,y,224,78,32,40)) {
        if (y >= 115 && x < 256) return outfit_gold(l);
        return bronze ? outfit_dye(l+4,27,6,2) : outfit_black(l+2);
    }
    if (outfit_box(x,y,192,142,32,16)) return outfit_steel(l+1);
    if (outfit_box(x,y,192,122,32,18) || outfit_box(x,y,384,126,64,23))
        return outfit_black(l+3);
    if (outfit_box(x,y,0,0,32,114) || outfit_box(x,y,192,78,16,44) ||
        outfit_box(x,y,288,142,32,14)) {
        if (!bronze) return outfit_black(l+6);
        if (x < 32 && y < 19) return outfit_dye(13 + l/2,27,6,2);
        return outfit_gold(7 + l);
    }
    return v;
}

/* SH has a separate collar object in addition to the body. Both
 * projections meet at the split down the front of the tabard. */
static uint16_t outfit_shinnok(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), red = suit == SH_RED;
    uint16_t wine = outfit_dye(11 + l, 25,2,3);
    if (outfit_box(x,y,64,118,48,50)) {
        if (red) return wine;
        int u = abs(x-88);
        if (y == 134 || y == 135 || (u < 2 && y >= 123 && y < 133)) return outfit_gold(25);
        return outfit_black(l+4);
    }
    if (outfit_box(x,y,208,0,192,95) || outfit_box(x,y,208,95,96,17)) {
        int d = abs((x-208)%96-48);
        int t = 13 + l/2 - d/6;
        if (red) {
            if (y < 21 || y > 78) return outfit_black(l+5);
            if (x < 304 && d < 8 && y < 68) return outfit_black(l+4);
            return outfit_dye(t+5,30,2,3);
        }
        if (d < 2 && y > 55) return outfit_gold(17);
        int arc = (d-20)*(d-20) + (y-42)*(y-42)*2;
        if (arc < 530) return outfit_steel(t+13-arc/30);
        if (arc < 615) return outfit_black(l);
        if (y > 56 && d < 29 - (y-56)/4)
            return outfit_steel(t + (y%11<3 ? -6 : 1));
        return outfit_black(l+4);
    }
    if (outfit_box(x,y,400,0,96,90) || outfit_box(x,y,112,192,96,38)) {
        int d = abs(x < 400 ? x-160 : x-448);
        if (red) {
            if (x >= 400 && abs(2*d - (56-y/2)) < 5) return outfit_gold(24);
            return d < 4 ? outfit_black(l+2) : outfit_dye(l+3,29,2,3);
        }
        if (x >= 400 && d <= 3) return outfit_gold(18);
        if (x >= 400 && y < 11 && d < 20) return outfit_black(l);
        return outfit_steel(3+l);
    }
    if (outfit_box(x,y,400,92,48,80)) {
        int d = abs(x-424);
        if (red) return wine;
        if (d > 19 || y < 97 || y > 165) return outfit_gold(21);
        return outfit_steel(8 + l + d/3);
    }
    if (outfit_box(x,y,0,0,48,118) || outfit_box(x,y,64,170,48,40) ||
        outfit_box(x,y,304,96,40,78))
        return red ? outfit_black(l+4) : outfit_dye(l+4,9,10,19);
    if (outfit_box(x,y,0,182,64,30) || outfit_box(x,y,346,148,47,48) ||
        outfit_box(x,y,208,222,48,23)) return red ? outfit_black(l+4) : outfit_dye(l+5,15,12,21);
    if (outfit_box(x,y,0,212,70,34) || outfit_box(x,y,48,0,32,116) ||
        outfit_box(x,y,176,148,24,28) || outfit_box(x,y,96,230,48,18) ||
        outfit_box(x,y,480,146,24,16)) {
        if (red) return l < 4 ? v : outfit_dye(l+5,27,3,2);
        return l < 3 ? v : l > 16 ? outfit_gold(l+2) : outfit_steel(l+7);
    }
    return v;
}

/* QC_E and QC_G share the segmented gorget. The gold suit has the
 * orange eyes and a leather cuirass. The ivory one keeps the dark eye
 * paint, cold blue sides and a long silver breastplate. */
static uint16_t outfit_quan(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), gold = suit == QC_GOLD;
    if (outfit_box(x,y,48,0,96,135)) {
        int u = abs(x-96), d = abs(u-19);
        if (gold && d < 10 && abs(y-62) <= 3) {
            if (d < 7 && abs(y-62) < 2) return outfit_rgb(31,31,20);
            return outfit_dye(31-d, 31,7,1);
        }
        /* The two red-black scalp lines are not on the April head. */
        if (y < 46 && (u >= 16 && u <= 30) && l < 13)
            return outfit_rgb(21-y/13,21-y/13,23-y/13);
        return v;
    }
    if (outfit_box(x,y,180,0,96,106) || outfit_box(x,y,180,106,64,70)) {
        int d = abs(x - (y < 106 ? 228 : 212)), h = y < 106 ? y : (y-106)*3/2;
        int t = 9 + l/3 + outfit_glint(x,h) - d/14;
        if (h >= 84) {
            if (gold) return v;
            return outfit_steel(t + (h%8 == 1 ? 5 : 0));
        }
        if (h < 22 && d < 14) {
            if (h%5 == 3) return outfit_black(l);
            return gold ? outfit_steel(t-4) : outfit_dye(t+3,7,14,20);
        }
        if (gold) {
            uint16_t pin = outfit_stud(d,h-36,10,0);
            if (!pin) pin = outfit_stud(d-28,h-34,9,0);
            if (pin) return pin;
            int rim = (h-49)*2 + abs(d-20);
            if (rim < -5) return outfit_steel(t + (d>14 ? 3 : 0));
            if (rim < 2) return outfit_steel(rim > -2 ? 3 : 17+outfit_glint(x,y));
            if (h < 55 && d < 11) return outfit_steel(t);
            int belt = abs(h-62 + d/5);
            if (belt <= 2) return outfit_black(t+1);
            return outfit_dye(t+(h>66 ? -2 : 2),20,12,7);
        }
        /* Close-fitting steel gorget. Carry the ribs and highlights
         * across the front and back, leaving the side cloth blue. */
        if (h < 42 - d/3) {
            int bar = (h + d*d/100)%8;
            if (bar < 2) return outfit_black(l);
            return outfit_steel(t + 10 - bar);
        }
        int edge = d - 20 + (h-42)/5;
        if (edge <= 0) {
            int bar = (h - 42 + d*d/42 + 11)%11;
            if (bar < 3 || !edge) return outfit_black(t+4);
            return outfit_steel(t + 14 - bar*2 + l/5);
        }
        if (edge < 4) return outfit_steel(t-3);
        return outfit_dye(t + (h%6)/2,3,14,20);
    }
    if (outfit_box(x,y,0,194,64,28) || outfit_box(x,y,288,220,64,24) ||
        outfit_box(x,y,0,150,32,40) || outfit_box(x,y,193,176,29,36) ||
        outfit_box(x,y,476,0,32,56) || outfit_box(x,y,308,100,32,52) ||
        outfit_box(x,y,144,0,36,120)) {
        if (x >= 144 && x < 180 && (y<31 || y>96)) return outfit_black(l+6);
        return gold ? outfit_gold(9 + l) : outfit_dye(15+l*3/4,24,23,23);
    }
    if (outfit_box(x,y,96,136,64,48)) return outfit_steel(l+4);
    if (outfit_box(x,y,160,176,32,38)) return gold ? outfit_dye(l+2,18,12,6) : v;
    if (outfit_box(x,y,0,0,48,147) && y < 26) return outfit_steel(10+l);
    return v;
}

/* NS_G carries the crest on the back. Its two circular studs and
 * banded belt also appear on the black and orange NS_E suit. */
static uint16_t outfit_reiko(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), fire = suit == NS_EMBER;
    int b = v&31, r = (v>>10)&31;
    if (outfit_box(x,y,0,0,96,116)) {
        if (fire && b > r + 4 && y >= 35 && y < 65) return outfit_rgb(30,2,0);
        return v;
    }
    if (outfit_box(x,y,96,112,64,50)) {
        int d = abs(x-128), h = y-112;
        int t = 10 + l/2 + outfit_glint(x,h) - d/9;
        int neck = h - 9 + d*d/19;
        int strap = 2*abs(d - 16) + (h > 12 ? h-12 : 0);
        if (neck < 0) return outfit_black(l);
        if (neck < 2) return outfit_gold(14 + t/3);
        if (fire) {
            /* Plain dark harness with a single brass clasp. */
            uint16_t stud = outfit_stud(d, h-26, 5, 1);
            if (stud) return stud;
            int arc = 2*h - 38 + (d-17)*(d-17)/6;
            if (abs(arc) < 4) return outfit_gold(17 + arc);
            if (arc < 0 || h > 30 + d/4) return outfit_black(3+t);
            return outfit_dye(t+2,22,9,3);
        }
        uint16_t stud = outfit_stud(d-16,h-12,6,1);
        if (stud) return stud;
        if (strap < 16) {
            if (strap > 12) return strap < 15 ? outfit_steel(t+8) : outfit_black(t);
            return outfit_dye(t+5,22,5,8);
        }
        int rim = h + d*2 - 49;
        if (rim > 3 || h < 20) return outfit_dye(t+4,23,5,9);
        if (rim > -1 || h <= 21) return outfit_gold(9 + t/2);
        if (rim > -5 || h <= 24) return outfit_black(t+2);
        /* Small chased shield, lighter along the hammered edges. */
        int arch = (h-32)*(h-32) + d*d;
        if (arch < 23 || (h > 31 && d < 3 && h < 39)) {
            if ((d == 2 && h == 32) || (d < 2 && h >= 36)) return outfit_black(9);
            return outfit_steel(t+8-arch/9);
        }
        return outfit_steel(t + 2 - d/2);
    }
    if (outfit_box(x,y,416,0,96,74)) {
        int d = abs(x-464);
        if (r > 12 && b < 10) return fire ? outfit_gold(l+3) : v;
        if (abs(d-23) < 10 && y < 32) {
            uint16_t stud = outfit_stud(d-23,y-14,7,1);
            if (stud) return stud;
            if (abs(d-23) > 7) return outfit_steel(l+6);
        }
        return fire ? outfit_dye(l+2,19,7,2) : v;
    }
    if (outfit_box(x,y,256,0,96,102)) {
        int d = x-256;
        if (d < 21 || y < 19) return outfit_steel(6+l);
        return fire ? outfit_black(l+3) : outfit_dye(l+1,18,5,9);
    }
    if (outfit_box(x,y,288,170,64,28)) {
        if (x < 304) return outfit_steel(l+3);
        return fire ? outfit_black(l+2) : v;
    }
    if (outfit_box(x,y,384,224,48,14) || outfit_box(x,y,352,152,64,36) ||
        outfit_box(x,y,48,200,64,22)) {
        int h = y >= 224 ? y - 224 : y%16;
        if (h < 2 || h == 13) return outfit_gold(17);
        return outfit_steel(l+3);
    }
    if (outfit_box(x,y,400,200,56,22) || outfit_box(x,y,176,202,56,22) ||
        outfit_box(x,y,192,0,32,108) || outfit_box(x,y,0,168,28,30)) {
        if (fire) return outfit_dye(l+3,23,9,2);
        return v;
    }
    return v;
}

static uint16_t outfit_jarek(unsigned suit, int x, int y, uint16_t v) {
    int l = outfit_light(v), red = suit == JA_RED;
    if (outfit_box(x,y,0,0,96,169) || outfit_box(x,y,272,106,96,75)) {
        int back = x >= 272;
        int u = back ? x-272 : x, d = abs(u-48);
        int h = back ? 28 + (y-106)*3/2 : y;
        if (h < 40 - d*d/78) return v;
        int neck = h - 49 + d*d/72;
        int shine = outfit_glint(u,h), t = 6 + l/2 + shine;
        if (neck < 0 && d < 28)
            return red ? outfit_dye(l+1,23,1,3) : outfit_dye(l,3,12,3);
        if (neck < 3) return outfit_steel(neck == 1 ? 21+shine : 6);
        if (h >= 124 && h < 145) {
            int k = (h-124)%10;
            return outfit_steel((k < 2 ? 3 : k == 2 ? 17 : 10-k/2) + shine);
        }
        if (red) {
            int arc = (h-69)*2 + d*d/24;
            int drop = (h-98)*2 + d*d/15;
            if (drop > 4) return outfit_dye(4 + l/2 + shine/2,21,2,3);
            if (drop >= 0 || arc < -13) return outfit_steel(t-6);
            if (abs(arc+9) <= 2) return outfit_steel(20+shine);
            if (arc < 4) return outfit_steel(t - d/8);
            int ring = d*d + (h-69)*(h-69);
            if (ring < 160) {
                uint16_t pin = outfit_stud(d,h-69,6,0);
                if (pin) return pin;
                if (ring > 94) return outfit_steel(t+5 - (h-69)/2);
                return outfit_black(l);
            }
            if (arc > 29 && d < 18 - (h-87)/2) return outfit_dye(t,19,1,3);
            return outfit_steel(t/2 + (d%8 == 0 ? 3 : 0));
        }
        /* Two buckled leather straps. At the crossing one passes over
         * the other. Align their edges at the shoulder and belt seams. */
        int a = (u-48)*3 + (h-85)*2, b = (u-48)*3 - (h-85)*2;
        int strap = abs(a) < 17 ? abs(a) : abs(b);
        if (strap <= 18) {
            if (strap > 14) return outfit_black(6);
            if (strap > 10) return outfit_dye(11+shine,23,16,11);
            if (abs(h-66) < 10 || abs(h-106) < 10) {
                int e = abs(h < 85 ? h-66 : h-106);
                if (e > 6 || strap > 7) return outfit_steel((e > 7 ? 7 : 19)+shine);
                if (strap <= 2) return outfit_steel(11+shine);
            }
            return outfit_dye(8 + l/6 + shine/2,19,10,6);
        }
        return outfit_dye(t + (h>122 ? -4 : 0),19,10,5);
    }
    if (outfit_box(x,y,160,0,48,110)) {
        if (y < 49) {
            int d = abs(x-184), ring = d*d+(y-22)*(y-22);
            int t = 6 + l/3 + outfit_glint(x,y);
            if (ring < 250) {
                if (ring > 181) return outfit_steel(t + (y-19)/2);
                if (abs(d + (y-23)/2 - 7) < 2 || (d < 3 && y < 23))
                    return outfit_steel(t+10);
                return outfit_steel(t/2);
            }
            uint16_t pin = outfit_stud(d-18,y-8,3,0);
            if (pin) return pin;
            return outfit_steel(y == 45 || y == 46 ? t+5 : t/2);
        }
        return red ? outfit_dye(l+1,23,3,3) : v;
    }
    if (outfit_box(x,y,450,197,62,27) || outfit_box(x,y,352,188,96,40) ||
        outfit_box(x,y,448,226,64,24)) {
        if (x >= 450 && x < 469 && y <= 224) return outfit_steel(3 + l/2);
        return red ? outfit_dye(l+2,23,3,3) : v;
    }
    if (outfit_box(x,y,0,170,64,56) || outfit_box(x,y,288,182,64,44) ||
        outfit_box(x,y,400,100,32,88) || outfit_box(x,y,464,0,32,98))
        return red ? outfit_dye(l+4,24,2,2) : v;
    if (outfit_box(x,y,208,0,32,106) || outfit_box(x,y,400,0,32,100)) {
        if (!red) return v;
        if (y < 34) return outfit_steel(l+5);
        return y%24 < 4 ? outfit_steel(19) : outfit_dye(l+1,23,14,7);
    }
    if (outfit_box(x,y,160,138,48,24) || outfit_box(x,y,160,112,48,24))
        return outfit_steel(1+l/2);
    return v;
}

#endif
