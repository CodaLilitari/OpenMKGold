/* Disc recipes for US T-9701N V1.006. Names and checksums only.
 * Verify with tools/hd_recipes.py. One fingerprint for each set, the
 * SHA-256 of the concatenated binary SHA-256 values in filename order.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HD_CATALOG_H
#define MKG_HD_CATALOG_H

static const char boot_sha[] = "0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a";
static const char images_sha[] = "2d6860f53efefe4c2ee7afeb36a07839d6e5ab3df297f4b1c96823ea1db67ffc";
static const char *const images[] = {
    "ATTRACT2.IMG", "ATTRACT_.IMG", "BA_A_GEO.IMG", "BA_GEO.IMG", "BA_M_GEO.IMG", "BUYIN_GE.IMG",
    "CAVE_GEO.IMG", "CHURCH_G.IMG", "CY_A_GEO.IMG", "CY_FAT_G.IMG", "CY_GEO.IMG", "CY_M_GEO.IMG",
    "ELDER_GE.IMG", "FJ_FAT_G.IMG", "FONT3D_G.IMG", "FOREST_G.IMG", "GO_A_GEO.IMG", "GO_GEO.IMG",
    "HSTD_GEO.IMG", "ICE_PIT_.IMG", "JA_A_GEO.IMG", "JA_FAT_G.IMG", "JA_GEO.IMG", "JA_M_GEO.IMG",
    "JC_A_GEO.IMG", "JC_E_GEO.IMG", "JC_GEO.IMG", "JC_M_GEO.IMG", "JX_A_GEO.IMG", "JX_GEO.IMG",
    "JX_G_GEO.IMG", "JX_M_GEO.IMG", "KI_A_GEO.IMG", "KI_GEO.IMG", "KI_M_GEO.IMG", "KL_A_GEO.IMG",
    "KL_GEO.IMG", "KL_M_GEO.IMG", "LADDER_G.IMG", "LAIR_GEO.IMG", "LEGAL_GE.IMG", "LK_A_GEO.IMG",
    "LK_FAT_G.IMG", "LK_GEO.IMG", "LK_G_GEO.IMG", "LK_M_GEO.IMG", "ME_A_GEO.IMG", "ME_E_GEO.IMG",
    "ME_GEO.IMG", "ME_M_GEO.IMG", "MI_A_GEO.IMG", "MI_FAT_G.IMG", "MI_GEO.IMG", "MI_M_GEO.IMG",
    "MK4FONT1.IMG", "MK4FONT2.IMG", "MK4FONT3.IMG", "MK4FONTN.IMG", "MODE_SEL.IMG", "NF_FAT_G.IMG",
    "NIGHTS_G.IMG", "NNS_A_GE.IMG", "NNS_E_GE.IMG", "NNS_GEO.IMG", "NREALM_G.IMG", "NS_A_GEO.IMG",
    "NS_GEO.IMG", "NS_M_GEO.IMG", "OPT_GEO.IMG", "PED_GEO.IMG", "PRISON_G.IMG", "QC_A_GEO.IMG",
    "QC_GEO.IMG", "QC_M_GEO.IMG", "RA_A_GEO.IMG", "RA_FAT_G.IMG", "RA_GEO.IMG", "RA_G_GEO.IMG",
    "RA_M_GEO.IMG", "RE_A_GEO.IMG", "RE_GEO.IMG", "RE_G_GEO.IMG", "RE_M_GEO.IMG", "SB_A_GEO.IMG",
    "SB_E_GEO.IMG", "SB_FAT_G.IMG", "SB_GEO.IMG", "SB_M_GEO.IMG", "SC_A_GEO.IMG", "SC_FAT2_.IMG",
    "SC_FAT_G.IMG", "SC_GEO.IMG", "SC_G_GEO.IMG", "SC_M_GEO.IMG", "SELECT_G.IMG", "SE_A_GEO.IMG",
    "SE_FAT_G.IMG", "SE_GEO.IMG", "SHAOLIN_.IMG", "SHARE2_G.IMG", "SHARE3_G.IMG", "SHARED_G.IMG",
    "SHINCHI_.IMG", "SHINX_GE.IMG", "SH_A_GEO.IMG", "SH_GEO.IMG", "SH_M_GEO.IMG", "SNAKE_GE.IMG",
    "SOFDEC_G.IMG", "SZ_A_GEO.IMG", "SZ_GEO.IMG", "SZ_G_GEO.IMG", "SZ_M_GEO.IMG", "TA_A_GEO.IMG",
    "TA_E_GEO.IMG", "TA_GEO.IMG", "TA_M_GEO.IMG", "TEAM_GEO.IMG", "THEATRE_.IMG", "TOMB_GEO.IMG",
    "VS_BA_GE.IMG", "VS_CY_GE.IMG", "VS_GEO.IMG", "VS_JA_GE.IMG", "VS_JC_GE.IMG", "VS_JX_GE.IMG",
    "VS_KI_GE.IMG", "VS_KL_GE.IMG", "VS_LK_GE.IMG", "VS_ME_GE.IMG", "VS_MI_GE.IMG", "VS_NS_GE.IMG",
    "VS_QC_GE.IMG", "VS_RA_GE.IMG", "VS_RE_GE.IMG", "VS_RV_GE.IMG", "VS_SB_GE.IMG", "VS_SC_GE.IMG",
    "VS_SE_GE.IMG", "VS_SH_GE.IMG", "VS_SZ_GE.IMG", "VS_TA_GE.IMG", "VS_WG_GE.IMG", "WEAPON_G.IMG",
    "WELL_GEO.IMG", "WG_A_GEO.IMG", "WG_GEO.IMG", "WG_M_GEO.IMG", "WIND_GEO.IMG"
};

static const char banks_sha[] = "aa978fad16c7d9ed6cdaf7d93c79ced1a1e246c656aa293d5df3bcb50bd8e1e2";
static const char *const banks[] = {
    "CH_BARA.KAT", "CH_CYRAX.KAT", "CH_GORO.KAT", "CH_JAREK.KAT", "CH_JAX.KAT", "CH_JONNY.KAT",
    "CH_KAI.KAT", "CH_KIT.KAT", "CH_KUNGL.KAT", "CH_LIU.KAT", "CH_MIL.KAT", "CH_NOOB.KAT",
    "CH_QUAN.KAT", "CH_RAID.KAT", "CH_REIKO.KAT", "CH_REPT.KAT", "CH_SCORP.KAT", "CH_SEKT.KAT",
    "CH_SHINN.KAT", "CH_SONYA.KAT", "CH_SUBZ.KAT", "CH_TANYA.KAT", "CH_WIND.KAT", "FX.KAT", "MENU.KAT"
};

#endif
