// SPDX-License-Identifier: MIT
// Supply the generated board tables and hardware callbacks to the real BMGR.
#include "fixture.h"
#include "dev_custom.h"
#include "esp_board_runtime_state.h"

const esp_board_info_t g_esp_board_info = { .name = "heltec_host" };

static int power_init(void *cfg, int size, void **out)
{
    (void)cfg;
    (void)size;
    static int controller;
    *out = &controller;
    return ESP_OK;
}

static int power_deinit(void *handle)
{
    assert(handle);
    return ESP_OK;
}

DEVICE_EXTRA_FUNC_REGISTER(gpio_power_ctrl, set_power);

const esp_board_device_desc_t g_esp_board_devices[] = {
    {
        .name = OLED, .type = "custom", .cfg = &oled_config, .cfg_size = sizeof(oled_config),
        .next = VEXT ? &g_esp_board_devices[1] : NULL,
        .power_ctrl_device = VEXT ? POWER : NULL,
    },
    { .name = POWER, .type = "power_ctrl", .sub_type = "gpio", .init_skip = true },
};

esp_board_device_handle_t g_esp_board_device_handles[] = {
    {
        .name = OLED, .type = "custom", .init = dev_custom_init, .deinit = dev_custom_deinit,
        .next = VEXT ? &g_esp_board_device_handles[1] : NULL,
    },
    { .name = POWER, .type = "power_ctrl", .init = power_init, .deinit = power_deinit },
};

static const int bus_config;
const esp_board_periph_desc_t g_esp_board_peripherals[] = {
    {
        .name = BUS, .type = "i2c", .role = ESP_BOARD_PERIPH_ROLE_MASTER, .init_skip = true,
        .cfg = &bus_config, .cfg_size = sizeof(bus_config),
    },
};

esp_board_periph_entry_t g_esp_board_periph_handles[] = {
    { .type = "i2c", .role = ESP_BOARD_PERIPH_ROLE_MASTER, .init = bus_init, .deinit = i2c_del_master_bus },
};

int power_refs(void)
{
    return g_esp_board_device_handles[1].ref_count;
}

void check_device_state(bool failed)
{
    assert(g_esp_board_device_handles[0].ref_count == 0);
    assert(g_esp_board_device_handles[0].device_handle == NULL);
    assert(esp_board_runtime_get_failure(OLED) == (failed ? ESP_BOARD_DRIVER_CLEANUP_FAILED : 0));
}
