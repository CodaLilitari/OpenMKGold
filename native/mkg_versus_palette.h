/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_VERSUS_PALETTE_H
#define MKG_VERSUS_PALETTE_H

/* Use the stock VS pair for the 19 palette changes, two outfits that
 * already match, and the red tank top on Liu Kang. The key is
 * from the IMG descriptor and the size is the first quad in the GEO.
 * All coordinates below are source pixels, before the P1 reflection. */
struct vs_palette { unsigned key, width, height; };
static struct vs_palette wardrobe_palette(unsigned look) {
    if (look == CY_LIME) return (struct vs_palette){89,234,200};
    const struct outfit_source *src = portrait_source(look);
    if (look < PROTO_COUNT || !src) return (struct vs_palette){0};
    if (src->fighter == 4 && src->suit == 2) return (struct vs_palette){74,235,187};
    if (src->suit > 1) return (struct vs_palette){0};
    switch (src->fighter) {
    case  0: return (struct vs_palette){69,234,184}; /* Scorpion */
    case  1: return (struct vs_palette){71,234,200}; /* Raiden */
    case  2: return (struct vs_palette){72,192,189}; /* Sonya */
    case  3: return (struct vs_palette){73,232,197}; /* Liu Kang */
    case  5: return (struct vs_palette){75,215,200}; /* Fujin */
    case  6: return (struct vs_palette){76,244,199}; /* Shinnok */
    case  7: return (struct vs_palette){84,241,200}; /* Reiko */
    case  8: return (struct vs_palette){78,240,188}; /* Quan Chi */
    case  9: return (struct vs_palette){79,202,200}; /* Tanya */
    case 10: return (struct vs_palette){80,236,198}; /* Reptile */
    case 12: return (struct vs_palette){82,239,186}; /* Jarek */
    case 13: return (struct vs_palette){70,216,200}; /* Jax */
    case 14: return (struct vs_palette){83,205,193}; /* Cage */
    case 16: return (struct vs_palette){86,234,200}; /* Kitana */
    case 18: return (struct vs_palette){85,234,200}; /* Baraka */
    case 19: return (struct vs_palette){87,234,200}; /* Mileena */
    case 21: return (struct vs_palette){88,234,200}; /* Kung Lao */
    case 22: return (struct vs_palette){90,234,184}; /* Sektor */
    default: return (struct vs_palette){0};
    }
}

/* The red top is a separate chest piece (part 10 of LK_GEO).
 * Follow its neckline on the original unshirted plate. Keep the far
 * shoulder, the fist over the abdomen and the wrist wraps in front. */
static uint16_t wardrobe_liu(int x, int y, uint16_t v) {
    int r = v>>10&31, g = v>>5&31, b = v&31;
    if (b > r+2 && (outfit_box(x,y,49,10,64,37) || y >= 176))
        return outfit_rgb(b,r,r);
    if (y < 66 || y > 185 || x < 60 || x > 158 || r < g || r < b) return v;
    int left = y < 88 ? 70 : y < 112 ? 65-(y-88)/5 : y < 132 ? 60 : 60+4*(y-132)/5;
    int side = y < 93 ? 157-(y-66)*3/7 : y < 121 ? 146+(y-93)/4 : 153-(y-121)/4;
    int fist = y < 153 ? 159 : y < 162 ? 154-(y-153)*2 : 136;
    if ((y >= 178 && b >= g) || x < left || x > side || x >= fist) return v;
    int collar;
    if (x < 73) collar = 87;
    else if (x < 81) collar = 88+(x-73)*2;
    else if (x < 94) collar = 104+(x-81)*4/5;
    else if (x < 128) collar = 114-(x-94)*4/5;
    else if (x < 141) collar = 87-(x-128)*3/2;
    else collar = 67;
    if (y < collar) return v;
    int edge = y-collar;
    /* The jersey bridges the creases in the chest. Keep the folds
     * under the arms and above the belt, and soften the highlights. */
    int drape = 25 - (x-113)*(x-113)/176 - (y-112)*(y-112)/352;
    int light = (r+g+2*drape)/4;
    if (y > 131) light -= (y-131)/13;
    if (x-left < 5 || side-x < 5) light -= 2;
    int seam = (x-134)*(x-134) + (y-130)*(y-130);
    if (seam < 100) light = (light*seam + 19*(100-seam))/100;
    if (edge < 2 || x+2 >= side) light -= 3;
    if (edge == 2) light += 2;
    return outfit_rgb(light,light/6,light/5);
}

/* Preserve the neutral part of each RGB555 shade. This keeps the
 * specular hits, black seams, face paint and individual fingers. */
static uint16_t wardrobe_tint(unsigned look, int x, int y, uint16_t v) {
    const struct outfit_source *src = portrait_source(look);
    int r = v>>10&31, g = v>>5&31, b = v&31;
    switch (src->fighter) {
    case 0: /* Gold to orange. Keep the skin beside the panels. */
        if ((x < 32 && y < 140) || (x < 69 && y < 35) ||
            (x >= 126 && x < 159 && y < 34)) break;
        if (g > b && r > b+1 && g <= r+2 &&
            (5*(g-b) >= 3*(r-b) || (y > 67 && x > 70 && x < 100+y/2 && r > g)))
            return outfit_rgb(r,b+(g-b)*2/5,b);
        break;
    case 1:
        if (b > r+1 && g > r && x >= 54 && x < 171 && y > 51 && (y < 173 || y > 188))
            return outfit_rgb(b, r, r+(b-g)/3);
        break;
    case 2: /* Gold already shows the red alternate on the VS card. */
        if (!src->suit) {
            if (r > 2*g+2 && r > 2*b+2 && y >= 67) {
                int light = y >= 158 ? (r+g)/4 : (r+g)/2;
                return outfit_rgb(light+1,light+2,light*3/4);
            }
            /* The white bands at the neck and waist are dark on the red suit. */
            int neck = x >= 65 && x <= 93 && y >= 65-(x-73)/2 && y <= 74-(x-72)/3;
            int hem = x >= 60 && x <= 124 && y >= 135-(x-60)/7 && y <= 139-(x-67)/7;
            if ((neck || hem) && r <= b+2 && g <= r+4 && b <= g+3) {
                int shade = 10+g+(g+2)/3;
                return outfit_rgb(shade,shade+1,shade+2);
            }
        }
        break;
    case 3: return src->suit ? v : wardrobe_liu(x,y,v);
    case 4: { /* Ice builds from the biceps to the hands. Keep the scar and shoulders. */
        int ice = 0;
        if (x < 80 && y >= 100)
            ice = x < 38 ? 24 : y-108-(x-55)/3;
        else if (x >= 138 && y >= 63)
            ice = y >= 110 ? 24 : x+y-256 - (x < 177 ? 2*(177-x) : 0);
        if (ice <= 0) break;
        if (ice > 24) ice = 24;
        if (r > b+2 && r >= g) {
            int a = b+(r-b)/4;
            return outfit_rgb(r+(a-r)*ice/24, g+(r-g)*ice/36, b+(r-b)*ice/24);
        }
        if (y >= 103 && b > r+3 && (x < 56 || (x >= 151 && y < 146)))
            return outfit_rgb(r+(b-r)/3,(g+2*b)/3,b+b/6);
        break;
    }
    case 5: /* Only the trousers change. The sash stays red. */
        if (y >= 180 && g > r && b > r)
            return outfit_rgb(g, r+(g-r)*2/3, r);
        break;
    case 6:
        if (r > g && r > b && g-b < (r-b)/2+1) {
            if (y >= 150 && x < 179) return outfit_gold(r);
            return outfit_rgb(b+(r-b)/6, b+(r-b)/4, b+2*(r-b)/3);
        }
        if (y > 54 && g > r+1 && b > r+1) return outfit_rgb(r,r+(g-r)/3,g);
        break;
    case 7:
        if (y > 49 && r > g+1 && b >= g && (x > 54 || y < 97 || (x < 34 && y >= 124 && y < 151)))
            return outfit_rgb(r*3/4, g, r+(r-g)/4);
        break;
    case 8: /* Keep the wrist stud, the white head and the belt. */
        if (x >= 80 && x < 119 && y >= 74 && y < 116 && r > g+3 && r > b+3)
            return outfit_rgb(b,r,g);
        if (((x >= 157 && y >= 48) || (x <= 80 && y >= 91) ||
             (x > 85 && y >= 121)) && g > r && b > r && b >= g &&
            (g-r)*2 >= b-r && (r == 0 || b >= r+4))
            return outfit_rgb(b+(b-r)/3,r,r+(b-g)/2);
        break;
    case 9:
        if (((y >= 53 && y < 80 && x > 93 && x < 128) ||
             (y >= 85 && y <= 161 && ((x <= 72 && y > 123 && (x > 23 || y > 129)) ||
              (x >= 180 && y > 111) || (x >= 70 && x < 160 &&
               x < 119+2*(y-84) && x+y >= 176))) ||
             (y > 150 && x >= 97 && x < 154)) &&
            r > b+2 && g > b && 2*g >= r+b && r >= g)
            return outfit_rgb(b+(r-b)*2/3,b,r);
        break;
    case 10:
        if (y >= 176 && b > g+2 && r > g)
            return outfit_rgb((b+r)/2,g,g+(b-g)/3);
        if (((y > 121 && x < 54) || (y > 124 && x > 159)) && b > g && b >= r)
            return outfit_rgb(r/2,g/2,b/2);
        break;
    case 12: {
        /* Two leather panels, split by bare chest and a raised arm. */
        int right = y >= 43 && y < 151 &&
                    x >= (y < 70 ? 129 : y < 101 ? 129-(y-70)/3 : 120+3*(y-101)/5) &&
                    x < (y < 80 ? 150 : y < 102 ? 150+(y-80) : y < 123 ? 174 : 174-(y-123)*4/5);
        int left = y >= 78 && y < 143 && x >= (y < 98 ? 79-(y-78) : 59+(y-98)/2) &&
                   x < (y < 108 ? 67 : 67+(y-108)*3/4);
        if ((left || right) && r > b+2 && g > b && r > g)
            return outfit_rgb(r,b,b+(g-b)/3);
        if (y >= 145 && g > r+1 && g > b+1)
            return outfit_rgb(2*g/3,(g+r)/3,b);
        break;
    }
    case 13:
        if (y >= 181 && r > g+1 && r > b+1)
            return outfit_rgb((r+b)/2,g,r);
        break;
    case 14:
        if (b > r+2 && (y > 104 || y < 56)) return outfit_rgb(b,r,(r+g)/2);
        break;
    case 16: /* Retain the blue fan and its brass ribs. */
        if (b > r+2 && g < b && (x < 111 || y < 92 ||
            (x > 190 && x+y > 331) || (x <= 130 && y <= 118 && x+y <= 231) ||
            (x < 120 && y > 160 && x > y-71) || (x > 150 && x < 162 && x+y > 324)))
            return outfit_rgb(b,g/2,r);
        break;
    case 18:
        if (y >= 171 && x >= 187 && r > g+2 && r > b+1)
            return outfit_rgb(b,g,r*2/3);
        /* Follow Baraka's collar and belt. The teeth and silver ribs
         * between them have some of the same blue-green highlights. */
        if (g > r && b > r && ((y > 42 && y < 110 && x+y >= 156 && x+y <= 238) ||
                               (x > 120 && y > 157 && x+2*y >= 512)))
            return outfit_steel(outfit_light(v)*2/3);
        break;
    case 19:
        if (r > g+1 && b > g+1 && b >= r-3)
            return outfit_rgb(g,(r+b)/2,b);
        break;
    case 20: return outfit_lime(v);
    case 21: /* Kung Lao swaps the red straps and gold trousers. */
        if (y > 60 && r > 2*g+2 && r > 2*b+2) return outfit_rgb(r,r*4/5,b);
        if (((y >= 182 && x >= 160) || (y >= 190 && x <= 112)) &&
            r >= g && 2*g >= r && g > b) return outfit_rgb(r,b+(g-b)/3,b);
        break;
    case 22:
        if (r > g+1 && r > b+1) return outfit_rgb(r,(r+2*g)/3,b);
        break;
    }
    return v;
}

/* Work only on opaque pixels of the first quad. No new silhouette,
 * scaling, redrawn shadow or generated image for a palette change. */
static void wardrobe_recolor(uint8_t *img, unsigned look, struct vs_palette p) {
    for (unsigned y = 0; y < p.height; ++y) {
        uint8_t *row = img + 1024*y;
        for (unsigned x = 0; x < p.width; ++x) {
            uint16_t v = (uint16_t)(row[2*x] | row[2*x+1]<<8);
            if (!(v & 0x8000u)) continue;
            uint16_t t = wardrobe_tint(look, (int)x, (int)y, v);
            row[2*x] = (uint8_t)t;
            row[2*x+1] = (uint8_t)(t>>8);
        }
    }
}


/* Color the original ladder portrait when the changed fabric is
 * actually in frame. Use the dressed model when the stock close-up
 * hides the difference (for example Quan Chi's sleeves). */
static int palette_head(unsigned look) {
    if (!wardrobe_palette(look).key) return 0;
    switch (portrait_fighter(look)) {
    case 0: case 3: case 6: case 7: case 9: case 14: case 16: case 18:
    case 19: case 20: case 21: case 22: return 1;
    default: return 0;
    }
}

static uint16_t wardrobe_head_color(unsigned id, int x, int y, uint16_t v) {
    int r = v>>10&31, g = v>>5&31, b = v&31;
    switch (id) {
    case 0:
        if (y >= 29 && g > b+1 && r >= g-3)
            return outfit_rgb(r,b+(g-b)*2/5,b);
        break;
    case 3:
        if (y >= 5 && y < 19 && x > 11 && x < 39 && r > 2*g && r > 2*b)
            return outfit_rgb(b,g,r);
        break;
    case 6:
        if (x > 8 && x+y < 88 && r > b+1 && r > g+1)
            return outfit_rgb(b+(r-b)/6,b+(r-b)/4,b+2*(r-b)/3);
        break;
    case 7:
        if (y >= 43 && r > g+1 && b >= g)
            return outfit_rgb(r*3/4,g,r+(r-g)/4);
        break;
    case 9:
        if (y >= 50 && x < 37 && g > b+2 && r > b+2 && 2*g >= r+b)
            return outfit_rgb(b+(r-b)*2/3,b,r);
        break;
    case 14:
        if (x >= 9 && x < 44 && y > 18 && y < 38 && b > r+1 && b >= g)
            return outfit_rgb(outfit_limit(b*2),r,g);
        break;
    case 16:
        if (y > 34 && y < 47 && b > r+2 && g < b) return outfit_rgb(b,g/2,r);
        break;
    case 18:
        if (y > 39 && g > r+1 && b > r+1) return outfit_steel(outfit_light(v)*2/3);
        break;
    case 19:
        if (r > g+1 && b > g+1 && b >= r-3) return outfit_rgb(g,(r+b)/2,b);
        break;
    case 20:
        if (g*3 >= r) return outfit_lime((uint16_t)(0x8000|v));
        break;
    case 21:
        if (y > 43 && r > 2*g+2 && r > 2*b+2) return outfit_rgb(r,r*4/5,b);
        break;
    case 22:
        if (r > g+1 && r > b+1 && (y > 25 || (x > 8 && x < 43)))
            return outfit_rgb(r,(r+2*g)/3,b);
        break;
    }
    return v;
}

#endif
