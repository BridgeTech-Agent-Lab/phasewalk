/* SPDX-License-Identifier: MPL-2.0 */
#include "credits.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    const FmCreditsDescriptor credits = {
        "TEST", "DEV g12345678", "FM-1_831400", "AUTHOR", "FM1-BASE",
        "MPL-2.0", "INDEPENDENT", 7u
    };
    CHECK(fm_credits_descriptor_valid(&credits));
    CHECK(credits.exit_button == 7u);
    return 0;
}
