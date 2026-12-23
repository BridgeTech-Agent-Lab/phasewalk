/* SPDX-License-Identifier: MPL-2.0 */
#include "persistence.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

enum {
    TEST_MAGIC = 0x53455431u,
    TEST_CURRENT_VERSION = 2u,
    TEST_OLD_VERSION = 1u
};

static int migrate_v1(uint16_t from_version, const uint8_t *old_payload,
                      uint16_t old_bytes, uint8_t *current_payload,
                      uint16_t current_bytes, void *context)
{
    (void)context;
    if (from_version != TEST_OLD_VERSION || old_bytes != 2u
        || current_bytes != 4u)
        return 0;
    current_payload[0] = old_payload[0];
    current_payload[1] = old_payload[1];
    current_payload[2] = 7u;
    current_payload[3] = 0u;
    return 1;
}

int main(void)
{
    FmPersistenceDeferred state;
    FmPersistenceHeader header;
    FmPersistenceSchema schema;
    uint8_t old_record[sizeof(FmPersistenceHeader) + 2u] = {0};
    uint8_t current_record[sizeof(FmPersistenceHeader) + 4u] = {0};
    uint8_t expected_record[sizeof(FmPersistenceHeader) + 4u] = {0};

    fm_persistence_init(&state);
    CHECK(!fm_persistence_pending(&state));
    CHECK(!fm_persistence_tick(&state));

    fm_persistence_request(&state, 3u);
    CHECK(fm_persistence_pending(&state));
    CHECK(!fm_persistence_tick(&state));
    CHECK(!fm_persistence_tick(&state));
    CHECK(!fm_persistence_tick(&state));
    CHECK(fm_persistence_tick(&state));
    CHECK(!fm_persistence_pending(&state));
    CHECK(!fm_persistence_tick(&state));

    fm_persistence_request(&state, 2u);
    CHECK(!fm_persistence_tick(&state));
    fm_persistence_request(&state, 2u);
    CHECK(!fm_persistence_tick(&state));
    CHECK(!fm_persistence_tick(&state));
    CHECK(fm_persistence_tick(&state));

    fm_persistence_header_init(&header, 0x53455431u, 2u, 24u);
    CHECK(fm_persistence_header_valid(&header, 0x53455431u, 2u, 24u));
    CHECK(!fm_persistence_header_valid(&header, 0x53455431u, 1u, 24u));
    CHECK(!fm_persistence_header_valid(&header, 0x53455431u, 2u, 20u));
    CHECK(!fm_persistence_header_valid(&header, 0x53455432u, 2u, 24u));

    CHECK(fm_persistence_schema_init(
        &schema, TEST_MAGIC, TEST_CURRENT_VERSION, sizeof(current_record),
        TEST_OLD_VERSION, migrate_v1, 0));
    CHECK(fm_persistence_schema_record_init(&schema, current_record));
    ((FmPersistenceHeader *)old_record)->magic = TEST_MAGIC;
    ((FmPersistenceHeader *)old_record)->version = TEST_OLD_VERSION;
    ((FmPersistenceHeader *)old_record)->bytes = sizeof(old_record);
    old_record[sizeof(FmPersistenceHeader)] = 0x34u;
    old_record[sizeof(FmPersistenceHeader) + 1u] = 0x12u;
    CHECK(fm_persistence_schema_load(
        &schema, old_record, sizeof(old_record), current_record,
        sizeof(current_record)) == FM_PERSISTENCE_MIGRATED);
    CHECK(((FmPersistenceHeader *)current_record)->version
          == TEST_CURRENT_VERSION);
    CHECK(current_record[sizeof(FmPersistenceHeader)] == 0x34u);
    CHECK(current_record[sizeof(FmPersistenceHeader) + 1u] == 0x12u);
    CHECK(current_record[sizeof(FmPersistenceHeader) + 2u] == 7u);

    fm_persistence_schema_record_init(&schema, expected_record);
    expected_record[sizeof(FmPersistenceHeader)] = 0xAAu;
    expected_record[sizeof(FmPersistenceHeader) + 1u] = 0x55u;
    expected_record[sizeof(FmPersistenceHeader) + 2u] = 0x11u;
    expected_record[sizeof(FmPersistenceHeader) + 3u] = 0x22u;
    CHECK(fm_persistence_schema_load(
        &schema, expected_record, sizeof(expected_record), current_record,
        sizeof(current_record)) == FM_PERSISTENCE_CURRENT);
    for (uint16_t index = 0u; index < sizeof(current_record); ++index)
        CHECK(current_record[index] == expected_record[index]);

    ((FmPersistenceHeader *)old_record)->magic = 0u;
    CHECK(fm_persistence_schema_load(
        &schema, old_record, sizeof(old_record), current_record,
        sizeof(current_record)) == FM_PERSISTENCE_REJECTED);
    ((FmPersistenceHeader *)old_record)->magic = TEST_MAGIC;
    ((FmPersistenceHeader *)old_record)->version = 3u;
    CHECK(fm_persistence_schema_load(
        &schema, old_record, sizeof(old_record), current_record,
        sizeof(current_record)) == FM_PERSISTENCE_REJECTED);
    return 0;
}
