// SPDX-License-Identifier: MIT
// Single OLED, one optional power controller and one I2C bus (BMGR 1.0.0-beta1).
#include "fixture.h"

typedef struct {
    void *handle;
    int refs;
    bool failed;
} resource_t;

static resource_t oled, bus;
static int vext_refs;

int power_refs(void)
{
    return vext_refs;
}

void check_device_state(bool failed)
{
    assert(!oled.refs && !oled.handle && oled.failed == failed);
}

int esp_board_device_power_ctrl(const char *name, bool on)
{
    assert(VEXT && !strcmp(name, OLED) && vext_refs > 0);
    return set_power(&vext_refs, name, on) == ESP_OK ? ESP_OK : ESP_BOARD_ERR_MANAGER_INVALID_ARG;
}

int esp_board_device_init(const char *name)
{
    if (VEXT && !strcmp(name, POWER)) {
        vext_refs++;
        return ESP_OK;
    }
    assert(!strcmp(name, OLED));
    if (oled.failed) {
        return ESP_ERR_INVALID_STATE;
    }
    if (oled.refs) {
        oled.refs++;
        return ESP_OK;
    }
    if (VEXT) {
        esp_board_device_init(POWER);
        assert(esp_board_device_power_ctrl(OLED, true) == ESP_OK);
    }
    int ret = driver_init(&oled_config, sizeof(oled_config), &oled.handle);
    if (ret == ESP_OK) {
        oled.refs = 1;
    } else if (oled.handle) {
        oled.failed = true;
    } else if (VEXT) {
        esp_board_device_deinit(POWER);
    }
    return ret;
}

int esp_board_device_deinit(const char *name)
{
    if (VEXT && !strcmp(name, POWER)) {
        assert(vext_refs > 0);
        vext_refs--;
        return ESP_OK;
    }
    assert(!strcmp(name, OLED) && oled.refs > 0);
    if (--oled.refs) {
        return ESP_OK;
    }
    int ret = driver_deinit(oled.handle);
    oled.handle = NULL;
    oled.failed = ret != ESP_OK;
    if (!oled.failed && VEXT) {
        esp_board_device_deinit(POWER);
    }
    return ret;
}

int esp_board_manager_get_device_handle(const char *name, void **out)
{
    assert(!strcmp(name, OLED));
    *out = oled.refs ? oled.handle : NULL;
    return *out ? ESP_OK : ESP_BOARD_ERR_MANAGER_DEVICE_NOT_FOUND;
}

int esp_board_periph_ref_handle(const char *name, void **out)
{
    assert(!strcmp(name, BUS));
    *out = NULL;
    if (bus.failed) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!bus.refs) {
        assert(bus_init(NULL, 0, &bus.handle) == ESP_OK);
    }
    bus.refs++;
    *out = bus.handle;
    return ESP_OK;
}

int esp_board_periph_unref_handle(const char *name)
{
    assert(!strcmp(name, BUS) && bus.refs > 0);
    if (--bus.refs) {
        return ESP_OK;
    }
    int ret = i2c_del_master_bus(bus.handle);
    bus.handle = NULL;
    bus.failed = ret != ESP_OK;
    return ret;
}
