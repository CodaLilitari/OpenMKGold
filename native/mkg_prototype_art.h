/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_ART_H
#define MKG_PROTOTYPE_ART_H

#include "mkg_wardrobe.h"
#include "mkg_versus_palette.h"

/* Pose the same high-detail model and IMG that will enter
 * the fight. These are joint offsets in model space, rounded from the
 * neck, shoulder and elbow in the corresponding retail part trees. */
struct outfit_pose { float neck, back, shoulder, drop, depth, elbow, wrist; };
static const struct outfit_pose outfit_poses[] = {
    [SUIT_CY]    = {.547f,.087f,.248f,.320f,.095f,.314f,.253f},
    [SUIT_TA]    = {.540f,.020f,.163f,.350f,.078f,.282f,.258f},
    [SUIT_SC]    = {.539f,.086f,.248f,.320f,.095f,.316f,.253f},
    [SUIT_RA]    = {.575f,.074f,.239f,.300f,.079f,.341f,.278f},
    [SUIT_SB]    = {.538f,.053f,.168f,.360f,.092f,.329f,.261f},
    [SUIT_SZ]    = {.540f,.087f,.248f,.320f,.095f,.314f,.253f},
    [SUIT_WG]    = {.585f,.083f,.246f,.341f,.090f,.303f,.291f},
    [SUIT_SH]    = {.585f,.083f,.235f,.345f,.083f,.315f,.290f},
    [SUIT_NS]    = {.540f,.087f,.248f,.320f,.095f,.314f,.253f},
    [SUIT_QC]    = {.548f,.074f,.244f,.288f,.099f,.355f,.307f},
    [SUIT_RE]    = {.585f,.083f,.235f,.330f,.078f,.320f,.310f},
    [SUIT_ME]    = {.585f,.079f,.221f,.339f,.079f,.316f,.306f},
    [SUIT_JA]    = {.585f,.113f,.225f,.315f,.113f,.325f,.290f},
    [SUIT_JX]    = {.556f,.120f,.230f,.321f,.115f,.332f,.296f},
    [SUIT_JC]    = {.540f,.113f,.225f,.315f,.113f,.325f,.290f},
    [SUIT_NOOB]  = {.540f,.087f,.248f,.320f,.095f,.314f,.253f},
    [SUIT_SKULL] = {.540f,.087f,.248f,.320f,.095f,.314f,.253f},
    [SUIT_HOOD]  = {.540f,.087f,.248f,.320f,.095f,.314f,.253f},
    [SUIT_LK]    = {.585f,.079f,.221f,.339f,.079f,.316f,.306f},
    [CARD_GO]    = {.727f,.105f,.267f,.466f,.129f,.374f,.334f},
    [CARD_KI]    = {.543f,.034f,.171f,.367f,.095f,.297f,.270f},
    [CARD_MI]    = {.543f,.034f,.171f,.367f,.095f,.297f,.270f},
    [CARD_BA]    = {.579f,.025f,.225f,.345f,.078f,.330f,.325f},
    [CARD_KL]    = {.585f,.079f,.221f,.339f,.079f,.316f,.306f},
    [CARD_SE]    = {.547f,.087f,.248f,.320f,.095f,.314f,.253f}
};

/* The turntable and ladder show a close-up. The wider shot has to
 * leave room for the hands, with the head facing the other fighter. */
struct outfit_guard { float chest, lean, head, tilt; };
static struct outfit_guard prototype_guard(unsigned suit, int vs) {
    if (suit == SC_RIBS || suit == SC_SILVER || (vs && portrait_rig(suit) == SUIT_SC))
        return (struct outfit_guard){ .19f,.42f,.76f,-.055f };
    if (vs && portrait_rig(suit) == SUIT_QC)
        return (struct outfit_guard){ .425f,.37f,.826f,-.045f };
    if (suit >= PROTO_COUNT) {
        const struct outfit_source *src = portrait_source(suit);
        if (src->fighter == 15)
            return (struct outfit_guard){ src->suit ? .20f : .36f,.098f,
                                          src->suit ? .76f : .64f,-.053f };
        if (vs) return (struct outfit_guard){ .31f,.16f,src->suit == 1 ? .72f : .62f,-.044f };
        if (src->suit == 1) return (struct outfit_guard){ .22f,.10f,.55f,.024f };
        return (struct outfit_guard){ .59f,.15f,.91f,-.086f };
    }
    if (vs) {
        switch (suit) {
        case SH_RED: case TA_LEOPARD: case SZ_FROST: case NS_EMBER:
        case ME_INK: case RE_SCALES: case SB_CRIMSON: case NOOB_RED:
            return (struct outfit_guard){ .34f,.18f,.76f,-.03f };
        default:
            return (struct outfit_guard){ .29f,.156f,.688f,-.049f };
        }
    }
    switch (suit) {
    case TA_LEOPARD: case NS_LEGION: case JA_RED: case SZ_FROST: case WG_BRONZE:
        return (struct outfit_guard){ .23f,.10f,.63f,.05f };
    case JC_GI: case RE_SCALES: case NOOB_RED: case SB_CAMO:
        return (struct outfit_guard){ .79f,.26f,.95f,-.08f };
    case SH_SILVER: case ME_INK: case JX_STEEL: case RA_RED:
        return (struct outfit_guard){ .08f,.12f,.70f,.02f };
    case KI_MK4: case RA_BLUE: case QC_GOLD: case RE_HOOD:
        return (struct outfit_guard){ .56f,.06f,.76f,.005f };
    case SH_RED: case SZ_STEEL: case JA_LEATHER: case NS_EMBER:
        return (struct outfit_guard){ .34f,.19f,.59f,-.14f };
    case SB_CRIMSON: case LK_BLACK: case NOOB_VIOLET: case WG_BLACK:
        return (struct outfit_guard){ .51f,.28f,.93f,.03f };
    default:
        return (struct outfit_guard){ .47f,.16f,.81f,-.05f };
    }
}

/* Gold's paired hand meshes point down local -Y, thumbs on -Z.
 * With Y down and Z toward the viewer, +X is the palm of the
 * screen-right arm and the back of the other hand. Roll the whole
 * forearm about its long axis, then reflect Z as we do for the torso.
 * The grip follows the wrist, including the handedness of each thumb. */
static meat_pose prototype_grip(meat_pose forearm, float roll) {
    meat_vec x = forearm.x, z = forearm.z;
    float c = cosf(roll), s = sinf(roll);
    forearm.x = meat_add(meat_scale(x, c), meat_scale(z, s));
    forearm.z = meat_add(meat_scale(x, s), meat_scale(z, -c));
    return forearm;
}

static int prototype_pose(meat_canvas *c, const uint8_t *geo, unsigned suit, int vs) {
    const struct outfit_source *src = portrait_source(suit);
    if (!src) return 0;
    unsigned model = portrait_rig(suit);
    const struct outfit_pose *pose = &outfit_poses[model];
    struct outfit_guard guard = prototype_guard(suit, vs);
    int hat = model == SUIT_RA || model == CARD_KL;
    int tall = model == SUIT_SH || model == SUIT_WG;
    int goro = model == CARD_GO, qc = model == SUIT_QC;
    int frost_tile = !vs && suit >= PROTO_COUNT && model == SUIT_SZ && src->suit == 2;
    int crimson_tile = !vs && suit >= PROTO_COUNT && qc;
    int guard_up = model == SUIT_JA || model == SUIT_NS || model == CARD_BA;
    int wide = suit >= PROTO_COUNT && (model == SUIT_JX || model == SUIT_RE || model == SUIT_WG);
    int punch = vs && (model == SUIT_SC || model == SUIT_SKULL);
    int low = model == SUIT_ME || model == SUIT_RE || model == SUIT_HOOD ||
              model == SUIT_SZ || model == SUIT_NOOB;
    float w = 1.025f, h = .796f, aim = .544f, neck = .22f;
    if (!vs) {
        w = hat || tall ? .429f : .378f;
        h = hat || tall ? .365f : .329f;
        aim = .464f;
        neck = .188f;
        if (suit >= PROTO_COUNT) {
            /* Show enough of the collar to distinguish two costumes
             * with the same face in a small shared-cell preview. */
            w += .052f;
            h += .062f;
            if (src->suit != 1) aim = .424f;
            /* Keep the green inlays and the ice glove in the 58px crop. */
            if (crimson_tile || frost_tile) {
                w = .557f; h = .552f; aim = frost_tile ? .450f : .495f; neck = .192f;
            }
            if (model == CARD_KL) neck += .016f;
            if (model == CARD_MI || model == CARD_KI || model == SUIT_WG ||
                model == SUIT_SB || model == SUIT_LK || model == SUIT_SH) {
                neck += .021f;
                h += .018f;
            }
        }
        if (goro) { w = .51f; h = .53f; neck = .287f; aim = .412f; }
    } else if (goro) {
        w = 1.404f; h = 1.179f; aim = .55f; neck = .346f;
    } else if (punch) {
        w = 1.07f; h = .828f; aim = .595f; neck = .232f;
    } else if (low) {
        w = 1.01f; h = .739f; aim = .516f; neck = .217f;
    } else if (model == SUIT_SB) {
        w = .862f; h = .717f; aim = .529f; neck = .236f;
    } else if (model == SUIT_TA || model == CARD_MI || model == CARD_KI) {
        w = .83f; h = .702f;
    } else if (qc) {
        w = 1.055f; h = .813f; aim = .620f; neck = .202f;
    }
    if (vs && suit >= PROTO_COUNT && !goro) {
        w *= 1.03f;
        aim += .025f;
        if (model == CARD_MI || model == CARD_KI || model == CARD_KL) neck += .032f;
        if (punch) aim -= .023f;
        if (wide) {
            /* The trousers, not the face, change color in these suits. */
            h += .115f;
            w += .056f;
        }
    }
    meat_vec pivot = { w * aim, neck + (tall ? .044f : 0), 0 };
    float yaw = vs ? guard.head : guard.head*.56f;
    meat_pose head = meat_turn(pivot, yaw, vs ? guard.lean*(punch ? .13f : .59f) : .036f, guard.tilt);
    head.z = meat_scale(head.z, -1);
    meat_pose chest = meat_turn(pivot, guard.chest, guard.lean, .036f);
    chest.z = meat_scale(chest.z, -1);
    chest.origin = meat_add(pivot, meat_rotate(chest, 0, pose->neck, -pose->back));
    if (!meat_part(c, geo, 1, chest, w, h) || !meat_part(c, geo, src->head, head, w, h))
        return 0;

    /* The hair, hat and shades are separate parts. Use one pose of
     * each animated hair mesh. Never stack its animation frames. */
    if (model == SUIT_RA) head.origin = meat_add(pivot, meat_rotate(head, 0, -.125f, -.01f));
    if (model == SUIT_SB) head.origin = meat_add(pivot, meat_rotate(head, 0, -.06f, .10f));
    int accessory = model == SUIT_SB || model == SUIT_WG ||
                    src->head + 2u == src->arm || src->head + 2u == src->far_arm;
    if (accessory && !meat_part(c, geo, src->head + 1, head, w, h)) return 0;
    if (model == SUIT_SH && !meat_part(c, geo, 9, chest, w, h)) return 0;
    if (model == SUIT_LK && src->suit == 0 && !meat_part(c, geo, 10, chest, w, h)) return 0;
    if (!vs && !frost_tile && !crimson_tile) return 1;
    if (punch || goro || wide) {
        /* Include the waistband on the wider shots. */
        meat_pose hips = chest;
        hips.origin = meat_add(chest.origin, meat_rotate(chest,0,-.055f,-.02f));
        if (!meat_part(c, geo, 0, hips, w, h)) return 0;
        if (wide || goro) {
            unsigned thigh = src->far_arm + (goro ? 9u : 3u);
            for (int i = 0; i < 2; ++i) {
                float sign = i ? -1 : 1;
                meat_pose leg = meat_turn(hips.origin, guard.chest, -sign * .19f, -3.027f);
                leg.z = meat_scale(leg.z, -1);
                leg.origin = meat_add(hips.origin, meat_rotate(hips, sign * .102f, .142f, .028f));
                if (!meat_part(c, geo, thigh + 3*i, leg, w, h)) return 0;
            }
        }
    }
    for (int limb = 0; limb < (goro ? 4 : 2); ++limb) {
        int i = limb & 1, lower = limb >= 2;
        float sign = i ? -1.0f : 1.0f;
        meat_vec joint = meat_add(chest.origin,
            meat_rotate(chest, sign * pose->shoulder, -pose->drop, pose->depth));
        /* Goro has a second shoulder pair at offsets 272 and 320. */
        if (lower) joint = meat_add(chest.origin,
            meat_rotate(chest, sign * .219f, -.288f, .080f));
        /* Attach in joint order so the different arm lengths still
         * meet at the elbow and the wrist. */
        meat_pose upper;
        if (goro) {
            float side = (src->suit ^ i) ? 2.05f : 1.48f;
            upper = meat_turn(joint, 0, sign * (lower ? 2.74f : side), lower ? -.85f : -.76f);
        } else if (qc) {
            upper = meat_turn(joint, i ? 0 : -.2f, i ? -2.17f : 2.62f, i ? -.76f : -.88f);
        } else if (punch && i) {
            upper = meat_turn(joint, 0, -1.10f, -.62f);
            meat_vec save = upper.x;
            upper.x = meat_scale(upper.z, -1);
            upper.z = save;
        } else if (punch) {
            upper = meat_turn(joint, -.24f, 3.015f, -.66f);
        } else if (hat) {
            upper = meat_turn(joint, 0, i ? -2.80f : 2.70f, i ? -.65f : -.887f);
        } else if (guard_up) {
            upper = meat_turn(joint, 0, i ? -2.61f : 2.83f, i ? -.94f : -.73f);
        } else if (low) {
            upper = meat_turn(joint, 0, i ? -2.21f : 2.64f, i ? -.825f : -.902f);
        } else {
            upper = meat_turn(joint, 0, i ? -2.415f : 2.632f, i ? -.752f : -.833f);
        }
        upper.z = meat_scale(upper.z, -1);
        meat_vec elbow = meat_add(joint, meat_rotate(upper, 0, -pose->elbow, 0));
        meat_pose forearm;
        float roll;
        if (goro) {
            float bend = lower ? (i ? .70f : -.92f) : (i ? .72f : -.42f);
            forearm = meat_turn(elbow, 0, bend, lower ? -1.08f : -.927f);
            roll = i ? 1.99f : 3.72f;
        } else if (qc) {
            forearm = meat_turn(elbow, 0, i ? 1.379f : .028f, i ? -.429f : -.937f);
            roll = i ? 1.91f : 2.223f;
        } else if (frost_tile && !i) {
            forearm = meat_turn(elbow, 0, -.187f, -.556f);
            roll = 1.76f;
        } else if (punch) {
            forearm = i ? meat_turn(elbow, .01f, 1.30f, -.314f) : meat_turn(elbow, .10f, .206f, -.93f);
            roll = i ? 1.995f : 2.175f;
        } else if (hat) {
            forearm = i ? meat_turn(elbow, 0, 1.764f, -.91f) : meat_turn(elbow, 0, .167f, -.855f);
            roll = i ? .969f : 2.496f;
        } else if (guard_up) {
            forearm = meat_turn(elbow, 0, i ? 1.21f : .025f, i ? -.424f : -.699f);
            roll = i ? 1.64f : 2.011f;
        } else if (low) {
            forearm = meat_turn(elbow, 0, i ? 1.526f : .222f, i ? -.68f : -1.056f);
            roll = i ? 1.65f : 1.76f;
            if (model == SUIT_RE) roll = i ? .055f : 1.97f;
        } else {
            forearm = meat_turn(elbow, .08f, i ? 1.12f : .087f, i ? -.517f : -.916f);
            roll = i ? 1.895f : 2.445f;
        }
        forearm = prototype_grip(forearm, roll);
        meat_pose hand = forearm;
        hand.origin = meat_add(elbow, meat_rotate(forearm, 0, -pose->wrist, 0));
        unsigned arm = (i ? src->far_arm : src->arm) + (lower ? 6 : 0);
        unsigned glove = arm + 2;
        if (model == SUIT_RE) {
            /* The Scales model has one open claw. In VS_RE the open
             * claw is on the near arm. Mirror each grip across its own
             * palm so the thumb stays on the radial side. */
            glove = (i ? src->arm : src->far_arm) + 2;
            hand.x = meat_scale(hand.x, -1);
        }
        if (!meat_part(c, geo, arm, upper, w, h) || !meat_part(c, geo, arm + 1, forearm, w, h) ||
            !meat_part(c, geo, glove, hand, w, h)) return 0;
    }
    return 1;
}


/* Contact shading of the dressed model at portrait scale. Short
 * depth differences mark the gaps between fingers, armor, and torso.
 * A far-off arm crossing another surface must not darken it. */
static void portrait_contacts(meat_canvas *c) {
    const int w = MEAT_SS;
    const int off[] = { -5,5,-5*w,5*w,-3*w-3,-3*w+3,3*w-3,3*w+3 };
    for (int y = 5; y < w-5; ++y) {
        for (int x = 5; x < w-5; ++x) {
            int k = y*w+x;
            float z = c->depth[k];
            if (!z) continue;
            float occlusion = 0;
            for (int i = 0; i < 8; ++i) {
                float jump = c->depth[k+off[i]]-z;
                occlusion += meat_sat(85*(jump-.003f))*meat_sat(1.6f-13*jump);
            }
            float dark = 1 - .076f*occlusion;
            for (int i = 0; i < 3; ++i) c->rgb[k][i] = (uint8_t)(c->rgb[k][i]*dark);
        }
    }
}

static int prototype_render(uint8_t *out, unsigned suit, int vs) {
    const struct outfit_source *src = portrait_source(suit);
    if (!src) return 0;
    unsigned sectors = (src->bytes + 2047) / 2048;
    unsigned count = sectors + (0x40040 + 2047) / 2048;
    uint8_t *geo = malloc(count * 2048u);
    if (!geo) return 0;
    uint8_t *img = geo + sectors * 2048u;
    int ok = 0;
    if (kr_disc_read(src->lba, count, geo) == count &&
        meat_word(geo) == 0x76312e30 && meat_word(geo + 4) == src->bytes &&
        meat_word(geo + 8) > src->far_arm + 2u && meat_word(img) == 0x76312e30 &&
        meat_word(img + 4) == 0x40040 && meat_word(img + 32) == 0x01000200) {
        meat_canvas *canvas = calloc(1, sizeof *canvas);
        if (canvas) {
            if (suit < PROTO_COUNT) {
                outfit_fit(geo, suit);
                prototype_paint(img + 64, suit);
            }
            canvas->img = img + 64;
            canvas->img_height = 256;
            canvas->geo_bytes = src->bytes;
            ok = prototype_pose(canvas, geo, suit, vs);
            if (ok && vs) portrait_contacts(canvas);
            if (ok) portrait_resolve(out, canvas);
            free(canvas);
        }
    }
    free(geo);
    return ok;
}

/* Match the player's actual ladder tile. The 60x60 quads start at
 * LADDER_G.GEO+0x8d40. The middle rows are in texture order, not
 * fighter order. In particular Quan Chi is in the fire, Shinnok in
 * the purple sky. Skip the border and reuse the side strips behind
 * outfits that need a new head. */
static int prototype_backdrop(uint32_t *dst, unsigned id, unsigned suit) {
    static const uint16_t corner[23][2] = {
        {64,256},{124,256},{184,256},{64,316},{124,316},{184,316},
        {364,318},{304,318},{244,318},{60,376},{424,318},{0,320},
        {120,376},{180,376},{240,378},{300,378},{360,378},{420,378},
        {0,380},{60,436},{120,436},{180,436},{240,438}
    };
    if (id >= 23) return 0;
    int recolor = palette_head(suit);
    unsigned x0 = corner[id][0]+1, y0 = corner[id][1]+1;
    uint8_t *rows = malloc(30 * 2048);
    if (!rows) return 0;
    int ok = kr_disc_read(LBA_LADDER_IMG + y0/2, 30, rows) == 30;
    if (ok) {
        for (unsigned y = 0; y < 58; ++y) {
            const uint8_t *line = rows + 64 + 1024*((y0&1) + y) + 2*x0;
            for (unsigned x = 0; x < 58; ++x) {
                unsigned u = x < 29 ? x/3 : 57-(57-x)/3;
                if (!suit || recolor) u = x;
                unsigned v = line[u*2] | line[u*2+1]<<8;
                if (recolor) v = wardrobe_head_color(id, (int)x, (int)y, (uint16_t)v);
                dst[58*y+x] = 0xff000000u | (((v>>10)&31)*255/31) |
                              ((((v>>5)&31)*255/31)<<8) | (((v&31)*255/31)<<16);
            }
        }
    }
    free(rows);
    return ok;
}

/* Keep only thumbnails and the current two versus poses. Nothing
 * derived from the disc goes into the save file or the distribution. */
static const uint32_t *prototype_tile(unsigned suit) {
    static uint32_t tiles[CARD_COUNT][58 * 58];
    static uint8_t ready[CARD_COUNT];
    if (!suit || suit >= CARD_COUNT) return NULL;
    if (!ready[suit]) {
        int scenery = prototype_backdrop(tiles[suit], portrait_fighter(suit), suit);
        if (!palette_head(suit) || !scenery) {
            uint8_t *rgba = malloc(MEAT_SIDE * MEAT_SIDE * 4);
            if (!rgba) return NULL;
            int ok = prototype_render(rgba, suit, 0) &&
                     portrait_tile(tiles[suit], rgba, scenery ? tiles[suit] : NULL);
            free(rgba);
            if (!ok) return NULL;
        }
        ready[suit] = 1;
    }
    return tiles[suit];
}

#include "mkg_prototype_vs.h"

/* Where the disc has no matching silhouette, pose the dressed body.
 * Both lanes use the same left-facing layout. The renderer reflects
 * the left player's quad. */
static int prototype_vs_model(uint16_t *out, unsigned suit) {
    uint8_t *render = malloc(4 * MEAT_SIDE * MEAT_SIDE);
    if (!render) return 0;
    int ok = prototype_render(render, suit, 1);
    if (ok) {
        for (unsigned y = 0; y < PORTRAIT_H; ++y) {
            for (unsigned x = 0; x < PORTRAIT_W; ++x) {
                unsigned u = 255 - x * 256 / PORTRAIT_W, v = y * 256 / PORTRAIT_H;
                const uint8_t *p = render + 4 * (v * 256 + u);
                *out++ = p[3] < 127 ? 0 : outfit_rgb(p[0]>>3,p[1]>>3,p[2]>>3);
            }
        }
    }
    free(render);
    return ok;
}

static const uint16_t *prototype_vs_art(unsigned p, unsigned suit) {
    static uint16_t art[2][PORTRAIT_W * PORTRAIT_H];
    static unsigned last[2];
    if (p > 1 || !suit || suit >= CARD_COUNT) return NULL;
    if (last[p] != suit) {
        last[p] = 0;
        if (!prototype_vs_sheet(art[p], suit) && !prototype_vs_model(art[p], suit)) return NULL;
        last[p] = suit;
    }
    return art[p];
}

#endif
