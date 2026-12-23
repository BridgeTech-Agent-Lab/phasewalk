/* SPDX-License-Identifier: MPL-2.0 */
#include "control.h"
#include "encoder.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmEncoderAcceleration acceleration = {0};
    FmControlDescriptor control = {
        7u, "TEST", "value", 0, 100, 50, FM_CONTROL_EDITABLE
    };
    FmControlPickup pickup = {0};
    int32_t value = 0;

    CHECK(fm_encoder_accelerated_delta(&acceleration, 1) == 1);
    CHECK(fm_encoder_accelerated_delta(&acceleration, 1) == 2);
    CHECK(fm_encoder_accelerated_delta(&acceleration, 1) == 4);
    CHECK(fm_encoder_accelerated_delta(&acceleration, 1) == 8);
    CHECK(fm_encoder_accelerated_delta(&acceleration, 0) == 0);
    CHECK(fm_encoder_accelerated_delta(&acceleration, 1) == 1);
    CHECK(fm_encoder_accelerated_delta(&acceleration, -1) == -1);
    CHECK(fm_encoder_accelerated_delta(&acceleration, 8) == 8);

    CHECK(!fm_control_pickup_sample(&pickup, &control, 0u, 50, &value));
    CHECK(!fm_control_pickup_sample(&pickup, &control, 20000u, 50, &value));
    CHECK(fm_control_pickup_sample(&pickup, &control, 40000u, 50, &value));
    CHECK(value == 50);
    CHECK(fm_control_pickup_sample(&pickup, &control, 50000u, 50, &value));
    CHECK(value == 65);
    CHECK(!fm_control_pickup_sample(&pickup, &control, 50000u, 65, &value));
    CHECK(!fm_control_pickup_sample(&pickup, &control, 50000u, 80, &value));
    return 0;
}
