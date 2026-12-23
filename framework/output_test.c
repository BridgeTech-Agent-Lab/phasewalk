/* SPDX-License-Identifier: MPL-2.0 */
#include "output.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmMainOutput output = {0};
    int32_t positive;
    int32_t negative;

    fm_main_output_init(&output);
    CHECK(output.db == FM_MAIN_OUTPUT_DB_DEFAULT);
    CHECK(output.gain_q12 == 258u);

    fm_main_output_set_db(&output, FM_MAIN_OUTPUT_DB_MIN - 1);
    CHECK(output.db == FM_MAIN_OUTPUT_DB_MIN);
    CHECK(output.gain_q12 == 258u);
    fm_main_output_set_db(&output, FM_MAIN_OUTPUT_DB_MAX + 1);
    CHECK(output.db == FM_MAIN_OUTPUT_DB_MAX);
    CHECK(output.gain_q12 == 4096u);
    CHECK(fm_main_output_apply(&output, 123456) == 123456);
    CHECK(fm_main_output_apply(&output, -123456) == -123456);

    fm_main_output_set_db(&output, -18);
    CHECK(output.gain_q12 == 516u);
    positive = fm_main_output_apply(&output, 8388607);
    negative = fm_main_output_apply(&output, -8388607);
    CHECK(positive > 0 && positive < 8388607);
    CHECK(negative < 0 && negative > -8388607);
    CHECK(positive == -negative);
    CHECK(fm_main_output_apply(&output, 0) == 0);
    return 0;
}
