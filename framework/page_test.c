/* SPDX-License-Identifier: MPL-2.0 */
#include "page.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    enum { BUTTON_ENV = 3u, BUTTON_FX = 4u };
    const FmPageDescriptor pages[] = {
        {1u, 1u, BUTTON_ENV, 7u, FM_PAGE_SHORT, 0x10u},
        {2u, 1u, BUTTON_ENV, 7u, FM_PAGE_SHORT, 0x10u},
        {3u, 1u, BUTTON_ENV, 7u, FM_PAGE_SHORT, 0x10u},
        {4u, 2u, BUTTON_FX, 7u, FM_PAGE_SHORT, 0u},
        {5u, 9u, BUTTON_ENV, 7u, FM_PAGE_MODAL, 0u}
    };
    FmPageRouter router;
    FmPageController controller;

    fm_page_router_init(&router);
    CHECK(FM_PAGE_MAX == 32u);
    CHECK(fm_page_router_select(&router, pages, 5u, BUTTON_ENV) == 1u);
    CHECK(fm_page_router_select(&router, pages, 5u, BUTTON_ENV) == 2u);
    CHECK(fm_page_router_select(&router, pages, 5u, BUTTON_ENV) == 3u);
    CHECK(fm_page_router_select(&router, pages, 5u, BUTTON_ENV) == 1u);
    CHECK(fm_page_router_select(&router, pages, 5u, BUTTON_FX) == 4u);
    CHECK(fm_page_router_pressed_entry(pages, 5u, 1u << BUTTON_ENV) ==
          BUTTON_ENV);
    CHECK(fm_page_router_pressed_entry(pages, 5u, 1u << BUTTON_FX) ==
          BUTTON_FX);
    CHECK(fm_page_router_pressed_entry(pages, 5u, 1u << 7u) == 0xFFu);
    CHECK(fm_page_router_entry_button(&router, pages, 5u) == BUTTON_FX);
    CHECK(fm_page_router_exit_button(&router, pages, 5u) == 7u);
    CHECK(fm_page_router_performance_buttons(&router, pages, 5u) == 0u);
    fm_page_router_exit(&router);
    CHECK(router.active_id == FM_PAGE_NONE);

    fm_page_controller_init(&controller);
    CHECK(fm_page_controller_select_pressed(
              &controller, pages, 5u, 1u << BUTTON_ENV) == 1u);
    CHECK(fm_page_controller_page_number(&controller, pages, 5u) == 1u);
    CHECK(fm_page_controller_page_count(&controller, pages, 5u) == 3u);
    CHECK(fm_page_controller_select_pressed(
              &controller, pages, 5u, 1u << BUTTON_ENV) == 2u);
    CHECK(fm_page_controller_page_number(&controller, pages, 5u) == 2u);
    CHECK(fm_page_controller_page_count(&controller, pages, 5u) == 3u);
    CHECK(fm_page_controller_performance_buttons(
              &controller, pages, 5u) == 0x10u);
    CHECK(fm_page_controller_led_buttons(
              &controller, pages, 5u, 0u) ==
          ((1u << BUTTON_ENV) | (1u << 7u)));
    CHECK(!fm_page_controller_exit_if_pressed(
              &controller, pages, 5u, 1u << BUTTON_ENV));
    CHECK(fm_page_controller_exit_if_pressed(
              &controller, pages, 5u, 1u << 7u));
    CHECK(controller.active_id == FM_PAGE_NONE);
    return 0;
}
