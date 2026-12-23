/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_PERSISTENCE_H
#define FM1_FRAMEWORK_PERSISTENCE_H

#include <stdint.h>

/* Products place this header at the beginning of each stored settings record.
 * The magic is product-owned; version and byte count reject records that no
 * longer match the product's current schema. */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t bytes;
} FmPersistenceHeader;

typedef enum {
    FM_PERSISTENCE_REJECTED = 0,
    FM_PERSISTENCE_CURRENT = 1,
    FM_PERSISTENCE_MIGRATED = 2
} FmPersistenceLoadResult;

/* Products own the payload format. The migration callback receives only the
 * old payload bytes and writes the current payload bytes; the shared helper
 * owns envelope validation and initializes the current header. Payloads must
 * be explicit byte formats rather than compiler-layout-dependent structs. */
typedef int (*FmPersistenceMigration)(uint16_t from_version,
                                      const uint8_t *old_payload,
                                      uint16_t old_bytes,
                                      uint8_t *current_payload,
                                      uint16_t current_bytes,
                                      void *context);

typedef struct {
    uint32_t magic;
    uint16_t current_version;
    uint16_t current_bytes;
    uint16_t minimum_version;
    FmPersistenceMigration migrate;
    void *context;
} FmPersistenceSchema;

typedef struct {
    uint16_t remaining;
    uint8_t pending;
} FmPersistenceDeferred;

static inline void fm_persistence_init(FmPersistenceDeferred *state)
{
    if (state)
        *state = (FmPersistenceDeferred){0};
}

static inline void fm_persistence_request(FmPersistenceDeferred *state,
                                           uint16_t delay_frames)
{
    if (!state)
        return;
    state->pending = 1u;
    state->remaining = delay_frames;
}

/* Call once per foreground frame. Returns 1 exactly once when the deferred
 * write is due. Repeated requests replace the countdown, coalescing rapid
 * encoder turns into one physical flash write. */
static inline int fm_persistence_tick(FmPersistenceDeferred *state)
{
    if (!state || !state->pending)
        return 0;
    if (state->remaining) {
        --state->remaining;
        return 0;
    }
    state->pending = 0;
    return 1;
}

static inline int fm_persistence_pending(
    const FmPersistenceDeferred *state)
{
    return state && state->pending;
}

static inline void fm_persistence_header_init(FmPersistenceHeader *header,
                                               uint32_t magic,
                                               uint16_t version,
                                               uint16_t bytes)
{
    if (!header)
        return;
    header->magic = magic;
    header->version = version;
    header->bytes = bytes;
}

static inline int fm_persistence_header_valid(
    const FmPersistenceHeader *header, uint32_t magic, uint16_t version,
    uint16_t bytes)
{
    return header && header->magic == magic && header->version == version
        && header->bytes == bytes;
}

static inline int fm_persistence_schema_init(
    FmPersistenceSchema *schema, uint32_t magic, uint16_t current_version,
    uint16_t current_bytes, uint16_t minimum_version,
    FmPersistenceMigration migrate, void *context)
{
    if (!schema || !current_version || current_bytes < sizeof(FmPersistenceHeader)
        || !minimum_version || minimum_version > current_version)
        return 0;
    schema->magic = magic;
    schema->current_version = current_version;
    schema->current_bytes = current_bytes;
    schema->minimum_version = minimum_version;
    schema->migrate = migrate;
    schema->context = context;
    return 1;
}

static inline int fm_persistence_schema_record_init(
    const FmPersistenceSchema *schema, void *record)
{
    if (!schema || !record)
        return 0;
    fm_persistence_header_init((FmPersistenceHeader *)record, schema->magic,
                               schema->current_version, schema->current_bytes);
    return 1;
}

static inline void fm_persistence_copy_bytes(uint8_t *destination,
                                             const uint8_t *source,
                                             uint16_t bytes)
{
    uint16_t index;

    for (index = 0u; index < bytes; ++index)
        destination[index] = source[index];
}

/* Load a complete stored record into the product's current record buffer.
 * CURRENT is returned for an exact schema match. MIGRATED is returned when a
 * product callback accepted an older supported version. Newer, malformed,
 * wrong-magic, or unsupported records are rejected without touching output. */
static inline FmPersistenceLoadResult fm_persistence_schema_load(
    const FmPersistenceSchema *schema, const void *stored_record,
    uint16_t stored_bytes, void *current_record, uint16_t current_bytes)
{
    const FmPersistenceHeader *stored_header;
    FmPersistenceHeader *current_header;
    uint16_t old_payload_bytes;
    uint16_t current_payload_bytes;

    if (!schema || !stored_record || !current_record
        || current_bytes != schema->current_bytes
        || current_bytes < sizeof(FmPersistenceHeader)
        || stored_bytes < sizeof(FmPersistenceHeader))
        return FM_PERSISTENCE_REJECTED;

    stored_header = (const FmPersistenceHeader *)stored_record;
    if (stored_header->magic != schema->magic
        || stored_header->bytes != stored_bytes
        || stored_header->bytes < sizeof(FmPersistenceHeader))
        return FM_PERSISTENCE_REJECTED;

    if (stored_header->version == schema->current_version
        && stored_bytes == schema->current_bytes) {
        fm_persistence_copy_bytes((uint8_t *)current_record,
                                   (const uint8_t *)stored_record,
                                   current_bytes);
        return FM_PERSISTENCE_CURRENT;
    }

    if (stored_header->version < schema->minimum_version
        || stored_header->version >= schema->current_version
        || !schema->migrate)
        return FM_PERSISTENCE_REJECTED;

    old_payload_bytes = (uint16_t)(stored_bytes - sizeof(FmPersistenceHeader));
    current_payload_bytes =
        (uint16_t)(current_bytes - sizeof(FmPersistenceHeader));
    current_header = (FmPersistenceHeader *)current_record;
    fm_persistence_header_init(current_header, schema->magic,
                               schema->current_version, schema->current_bytes);
    if (!schema->migrate(
            stored_header->version,
            (const uint8_t *)stored_record + sizeof(FmPersistenceHeader),
            old_payload_bytes,
            (uint8_t *)current_record + sizeof(FmPersistenceHeader),
            current_payload_bytes, schema->context)) {
        return FM_PERSISTENCE_REJECTED;
    }
    return FM_PERSISTENCE_MIGRATED;
}

#endif
