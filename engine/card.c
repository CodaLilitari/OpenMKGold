/* Memory card service for the standalone player. See docs/saves.md.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"

#include "kr/kr_backup.h"
#include "kr/kr_maple.h"

#include <string.h>

enum {
    DRIVES = 8, DATE = 0x8C1A4ACCu, RECORDS = 0x8C1A4AD4u,
    FILE_NAME = 0x8C17A3F4u, FILE_BUFFER = 0x8C594D04u,
    BLOCKS = 5, FILE_BYTES = BLOCKS * 512, WORK_BYTES = 4096,
    ICON = 0x8C21F744u, PALETTE = 0x8C21F724u,
    SHORT_NAME = 0x8C17A3D8u, LONG_NAME = 0x8C17A3E0u
};

struct card {
    uint16_t present, formatted;
    uint32_t result, step, steps, operation;
    struct {
        uint8_t label_and_size[38];
        uint16_t available;
        uint8_t layout_and_stamp[16];
    } info;
};
_Static_assert(sizeof(struct card) == 76, "eight drive records of 76 bytes");
_Static_assert(offsetof(struct card, info.available) == 58, "free block count in disk info");

static uint32_t record(unsigned drive) {
    return RECORDS + drive * sizeof(struct card);
}

static struct card *drive_record(unsigned drive) {
    return port_edit(record(drive), sizeof(struct card));
}

GAME(8c05d8c0, mkg_card_record) {
    c->r[0] = c->r[4] < DRIVES ? record(c->r[4]) : 0;
}

GAME(8c05dee0, mkg_card_progress) {
    if (c->r[4] < DRIVES) {
        struct card *card = drive_record(c->r[4]);
        card->step = c->r[6];
        card->steps = c->r[7];
        card->operation = c->r[5];
    }
    c->r[0] = 0;
}

GAME(8c05de20, mkg_card_complete) {
    unsigned drive = c->r[4], operation = c->r[5];
    uint32_t result = c->r[6];
    if (drive < DRIVES) {
        struct card *card = drive_record(drive);
        if (operation == KR_BACKUP_PULLED_OUT) {
            card->present = card->formatted = 0;
            card->step = card->steps = 0;
            memset(&card->info, 0, sizeof card->info);
        } else if (operation != KR_BACKUP_MOUNT || !result) {
            card->result = result;
            c->r[5] = record(drive) + offsetof(struct card, info);
            kr_backup_info(c);
            if (operation == KR_BACKUP_MOUNT) {
                card->present = 1;
                card->formatted = !c->r[0];
            }
        }
        card->operation = 0;
    }
    c->r[0] = 0;
}

GAME(8c05dde0, mkg_card_callbacks) {
    c->r[4] = 0x8C05DE20u;
    kr_backup_on_complete(c);
    c->r[4] = 0x8C05DEE0u;
    kr_backup_on_progress(c);
}

GAME(8c05d860, mkg_card_start) {
    /* Asking the kit about port A for the first time attaches the images under
     * KR_MAPLE_MEMORY. No directory specified means no memory card by default. */
    (void)kr_maple_connected(0);
    memset(port_edit(RECORDS, DRIVES * sizeof(struct card)), 0, DRIVES * sizeof(struct card));
    kr_backup_start((1u << DRIVES) - 1u, 1);
    mkg_card_callbacks(c);
    c->r[0] = 0;
}

void mkg_card_frame(kr_ctx *c) {
    /* Completion runs outside the frame's game calls. It can change drive records
     * but must leave the arguments and results of those calls alone. */
    kr_ctx callbacks = *c;
    kr_backup_serve(&callbacks);
}

GAME(8c05d8a0, mkg_card_stop) {
    while (kr_backup_busy()) mkg_card_frame(c);
    kr_backup_finish();
    c->r[0] = 0;
}

GAME(8c05d8e0, mkg_card_load) {
    c->r[7] = BLOCKS;                 /* cap the read even if a directory entry claims more */
    kr_backup_load(c);
}

GAME(8c05d900, mkg_card_save) {
    /* The kit takes the timestamp pointer and verify flag after its four register arguments. */
    c->r[15] -= 8;
    REGISTER(c->r[15]) = DATE;
    REGISTER(c->r[15] + 4) = 0x80000000u;
    kr_backup_save(c);
    c->r[15] += 8;
}

GAME(8c05d940, mkg_card_erase) {
    kr_backup_delete(c);
}

GAME(8c05eb60, mkg_card_exists) {
    c->r[4] = 0;
    c->r[5] = FILE_NAME;
    kr_backup_exists(c);
}

GAME(8c05eb80, mkg_card_space) {
    const struct card *card = port_view(RECORDS);
    c->r[0] = !card->present ? -1 : card->info.available < BLOCKS ? -2 : 0;
}

/* Debug text is part of the player's data section. */
GAME(8c05d960, mkg_card_result_name) {
    switch ((int32_t)c->r[4]) {
    case 0:    c->r[0] = 0x8C17A04Cu; break;
    case -1:   c->r[0] = 0x8C17A050u; break;
    case -256: c->r[0] = 0x8C17A058u; break;
    case -127: c->r[0] = 0x8C17A06Cu; break;
    case -125: c->r[0] = 0x8C17A07Cu; break;
    case -255: c->r[0] = 0x8C17A08Cu; break;
    case -253: c->r[0] = 0x8C17A098u; break;
    case -252: c->r[0] = 0x8C17A0A4u; break;
    case -251: c->r[0] = 0x8C17A0B0u; break;
    case -250: c->r[0] = 0x8C17A0C0u; break;
    case -249: c->r[0] = 0x8C17A0CCu; break;
    case -248: c->r[0] = 0x8C17A0DCu; break;
    case -247: c->r[0] = 0x8C17A0ECu; break;
    case -245: c->r[0] = 0x8C17A104u; break;
    case -240: c->r[0] = 0x8C17A114u; break;
    default:   c->r[0] = 0x8C17A124u;
    }
}

GAME(8c05dca0, mkg_card_operation_name) {
    switch (c->r[4]) {
    case KR_BACKUP_MOUNT:      c->r[0] = 0x8C17A134u; break;
    case KR_BACKUP_PULLED_OUT: c->r[0] = 0x8C17A140u; break;
    case 3:                    c->r[0] = 0x8C17A150u; break;
    case KR_BACKUP_DELETE:     c->r[0] = 0x8C17A15Cu; break;
    case KR_BACKUP_LOAD:       c->r[0] = 0x8C17A168u; break;
    case KR_BACKUP_SAVE:       c->r[0] = 0x8C17A174u; break;
    default:                   c->r[0] = 0x8C17A180u;
    }
}

/* The clock starts at midnight UTC on Saturday, 1 January 2000, like the
 * deterministic clock used to create save images in the existing player. */
struct stamp { uint16_t year; uint8_t month, day, hour, minute, second, weekday; };
_Static_assert(sizeof(struct stamp) == 8, "backup library timestamp");
static int leap_year(unsigned year) {
    return !(year % 4) && ((year % 100) || !(year % 400));
}

static void timestamp(void) {
    static const uint8_t days_in_month[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    uint64_t seconds = kr_cycles / KR_CPU_HZ;
    unsigned days = (unsigned)(seconds / 86400), year = 2000, month = 1;
    unsigned weekday = (days + 6) % 7;
    while (days >= 365u + leap_year(year)) {
        days -= 365u + leap_year(year);
        year++;
    }
    for (; month < 12; month++) {
        unsigned span = days_in_month[month - 1] + (month == 2 && leap_year(year));
        if (days < span) break;
        days -= span;
    }
    GLOBAL(struct stamp, DATE) = (struct stamp){
        (uint16_t)year, (uint8_t)month, (uint8_t)(days + 1), (uint8_t)(seconds / 3600 % 24),
        (uint8_t)(seconds / 60 % 60), (uint8_t)(seconds % 60), (uint8_t)weekday
    };
}

/* One icon and no eyecatch. The descriptions, app name, palette and icon
 * all come from the data loaded from the user's disc. */
struct package {
    uint8_t title[16], description[32], app[16];
    uint16_t icons, delay, picture, crc;
    uint32_t length;
    uint8_t reserved[20], palette[32], icon[512];
};
_Static_assert(sizeof(struct package) == 640, "single-icon VMS header");
_Static_assert(offsetof(struct package, crc) == 70, "VMS CRC field");

static uint16_t vms_crc(const uint8_t *bytes, unsigned count) {
    uint32_t crc = 0;
    while (count--) {
        crc ^= (unsigned)*bytes++ << 8;
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc << 1) ^ (crc & 0x8000u ? 0x1021u : 0);
    }
    return (uint16_t)crc;
}

GAME(8c05e9e0, mkg_card_sum) {
    const int8_t *bytes = port_view(FILE_BUFFER);
    int32_t sum = 0;
    for (unsigned i = 0; i < WORK_BYTES - 4; i++) sum += bytes[i];
    c->r[0] = (uint32_t)sum;
}

GAME(8c05ea20, mkg_card_header) {
    uint32_t address = c->r[4], length = c->r[5];
    if (length > WORK_BYTES - sizeof(struct package) ||
        (address & 0xFFFFFFu) > 0x1000000u - length) {
        c->r[0] = KR_BACKUP_NO_AREA;
        return;
    }
    timestamp();
    unsigned size = sizeof(struct package) + length;
    unsigned padded = (size + 511u) & ~511u;
    uint8_t *buffer = port_edit(FILE_BUFFER, padded);
    struct package *p = (struct package *)buffer;
    memset(buffer, 0, padded);
    memset(p->title, ' ', sizeof p->title);
    memset(p->description, ' ', sizeof p->description);
    memcpy(p->title, port_view(SHORT_NAME), 7);
    memcpy(p->description, port_view(LONG_NAME), 18);
    memcpy(p->app, port_view(SHORT_NAME), 7);
    p->icons = p->delay = 1;
    p->length = length;
    memcpy(p->palette, port_view(PALETTE), sizeof p->palette);
    memcpy(p->icon, port_view(ICON), sizeof p->icon);
    /* Five blocks will be stored. Use zeros for the portion of the nominal
     * payload that will never reach the card, so a read can reproduce the CRC. */
    unsigned stored = length > FILE_BYTES - sizeof *p ? FILE_BYTES - sizeof *p : length;
    memcpy(buffer + sizeof *p, port_view(address), stored);
    p->crc = vms_crc(buffer, size);
    mkg_card_sum(c);
    REGISTER(FILE_BUFFER + WORK_BYTES - 4) = c->r[0];
    c->r[0] = FILE_BUFFER;
}

enum { SAVE, LOAD, ERASE, CHECK };
enum { IDLE, READY, SAVING, LOADING, ERASING, DONE };
#define state   REGISTER(0x8C21FD44u)
#define status  GLOBAL(int32_t, 0x8C21FD4Cu)
#define target  REGISTER(0x8C21FD78u)
#define payload REGISTER(0x8C319354u)

/* The game packages a 2048-byte buffer, starting with the 1756-byte record.
 * Even though the package is 2688 bytes, only five blocks are transferred.
 * The last 128 bytes of zero padding are covered by the CRC but not written. */
static int load_record(void) {
    struct package *p = port_edit(FILE_BUFFER, sizeof *p);
    if (p->icons != 1 || p->picture || p->length != 2048 || !payload ||
        payload > FILE_BYTES - sizeof *p || !target ||
        (target & 0xFFFFFFu) > 0x1000000u - payload) return 0;
    uint16_t expected = p->crc;
    p->crc = 0;
    uint16_t actual = vms_crc(port_view(FILE_BUFFER), sizeof *p + p->length);
    p->crc = expected;
    if (expected != actual) return 0;
    memcpy(port_edit(target, payload), port_view(FILE_BUFFER + sizeof *p), payload);
    return 1;
}

static void request(kr_ctx *c, unsigned command) {
    if (command == SAVE) {
        c->r[4] = target;
        c->r[5] = 2048;
        mkg_card_header(c);
    }
    c->r[4] = 0;
    c->r[5] = FILE_NAME;
    c->r[6] = FILE_BUFFER;
    switch (command) {
    case SAVE:
        c->r[7] = BLOCKS;
        mkg_card_save(c);
        state = SAVING;
        break;
    case LOAD:
        memset(port_edit(FILE_BUFFER, WORK_BYTES), 0, WORK_BYTES);
        mkg_card_load(c);
        state = LOADING;
        break;
    case ERASE:
        mkg_card_erase(c);
        state = ERASING;
        break;
    }
}

/* A check occupies two calls and leaves the service ready to accept the menu's
 * choice. Completion is reported on the call after the operation finishes. */
static int step(kr_ctx *c, unsigned command) {
    const struct card *card = port_view(RECORDS);
    status = 0;
    switch (state) {
    case IDLE:
        status = -1;
        if (!card->present) return -1;
        if (command == CHECK && !card->formatted) {
            status = -2;
            return -1;
        }
        state = READY;
        break;
    case READY:
        if (command != CHECK) request(c, command);
        if (!card->present) {
            state = IDLE;
            if (command == CHECK) status = -1;
        } else if (command == CHECK) {
            if (!card->formatted) status = -2;
            else if (card->info.available < BLOCKS) status = -3;
            else return 1;
        }
        break;
    case SAVING:
    case LOADING:
    case ERASING:
        c->r[4] = 0;
        kr_backup_stat(c);
        if (c->r[0]) break;
        if (state == LOADING && (card->result || !load_record())) {
            state = IDLE;
            status = -4;
            return 1;
        }
        state = DONE;
        break;
    case DONE:
        state = IDLE;
        return 1;
    }
    return 0;
}

GAME(8c05ebc0, mkg_card_step) {
    c->r[0] = (uint32_t)step(c, c->r[4]);
}
