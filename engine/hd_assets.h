/* Offline recipes. No script, network or original media in the package.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HD_ASSETS_H
#define MKG_HD_ASSETS_H

#include <stdint.h>

/* The launcher can switch a pack off without removing a single local file.
 * Change the directory when the recipe or its required inputs change. */
#define MKG_HD_DIR "hd-v1"
#define MKG_HD_ART MKG_HD_DIR "/textures"
#define MKG_HD_SOUND MKG_HD_DIR "/sounds"
#define MKG_HD_STAMP "OpenMKGold US V1.006 HD 1\n164 textures\n812 sounds\n"

/* --build-hd DISC NEW_FOLDER. The caller has already opened and checked the
 * native disc data. This additionally checks the original boot file and the
 * contents of every input. A nonzero return leaves NEW_FOLDER untouched. */
int mkg_build_hd(const char *destination);

enum { HD_SOUND_COUNT = 812, HD_IMAGE_COUNT = 164 };

#ifndef MKG_LAUNCHER_ONLY
enum { HD_PATH = 4096 };

struct hd_job;
struct hd_audio;

int hd_output(struct hd_job *job, const char *folder, const char *name, char path[HD_PATH]);
int hd_images(struct hd_job *job, const char *name, const uint8_t *data, unsigned length);
struct hd_audio *hd_sound_start(void);
int hd_bank(struct hd_job *job, struct hd_audio *audio, const uint8_t *data, unsigned length);
int hd_finish_cues(struct hd_job *job, struct hd_audio *audio);
#endif
#endif
