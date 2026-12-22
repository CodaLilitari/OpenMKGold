/* How the port keeps time with the recompiled game (see PORT in mkg_port.h).
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_port.h"

#include <stdlib.h>

int mkg_port_exact;
uint64_t mkg_port_went_on;

/* MKG_PORT_EXACT=1 is for tests: a run then goes cycle for cycle as it does without the port. */
__attribute__((constructor)) static void read_options(void) {
    const char *exact = getenv("MKG_PORT_EXACT");
    mkg_port_exact = exact && *exact == '1';
}
