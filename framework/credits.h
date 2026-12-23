/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_CREDITS_H
#define FM1_FRAMEWORK_CREDITS_H

#include <stdint.h>

/* Product-owned text for the standard Credits-page contract. The renderer is
 * intentionally left to the product so it can match its own typography and
 * raster layout without coupling this model to platform drawing primitives. */
typedef struct {
    const char *product_name;
    const char *version_label;
    const char *package_identity;
    const char *author;
    const char *platform;
    const char *license;
    const char *footer;
    uint8_t exit_button;
} FmCreditsDescriptor;

static inline int fm_credits_descriptor_valid(
    const FmCreditsDescriptor *credits)
{
    return credits && credits->product_name && credits->version_label &&
           credits->package_identity && credits->author && credits->platform &&
           credits->license && credits->footer;
}

#endif
