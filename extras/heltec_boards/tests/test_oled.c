// SPDX-License-Identifier: MIT
#include "fixture.h"

dev_custom_oled_ssd1306_config_t oled_config = {
    .name = OLED, .type = "custom", .chip = "ssd1306", .height = 64,
    .i2c_addr = 60, .scl_speed_hz = 100000, .peripheral_count = 1, .peripheral_name = BUS,
};

static int bus_token;
static bool sensor_attached, fail_init, powered, fail_power_off;
static int panel_error, io_error;
static int panels_freed, ios_freed, bus_deletes, power_off_calls, refs_at_init;

int bus_init(void *cfg, int size, void **out)
{
    (void)cfg;
    (void)size;
    assert(!VEXT || powered);
    *out = &bus_token;
    return ESP_OK;
}

int i2c_del_master_bus(void *bus)
{
    assert(bus == &bus_token && ios_freed == bus_deletes + 1);
    bus_deletes++;
    // An app-owned I2C device prevents deletion without holding a BMGR reference.
    return sensor_attached ? ESP_ERR_INVALID_STATE : ESP_OK;
}

int set_power(void *handle, const char *name, bool on)
{
    assert(VEXT && handle && !strcmp(name, OLED));
    if (!on) {
        assert(bus_deletes > power_off_calls);
        power_off_calls++;
        if (fail_power_off) {
            return ESP_FAIL;
        }
    }
    powered = on;
    return ESP_OK;
}

int esp_lcd_new_panel_io_i2c(i2c_master_bus_handle_t bus, const esp_lcd_panel_io_i2c_config_t *cfg,
                             esp_lcd_panel_io_handle_t *out)
{
    assert(bus == &bus_token && cfg->dev_addr == 60);
    *out = malloc(sizeof(**out));
    assert(*out);
    (*out)->live = 1;
    return ESP_OK;
}

int esp_lcd_new_panel_ssd1306(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *cfg,
                              esp_lcd_panel_handle_t *out)
{
    assert(io->live && cfg->bits_per_pixel == 1);
    *out = malloc(sizeof(**out));
    assert(*out);
    (*out)->live = 1;
    return ESP_OK;
}

int esp_lcd_panel_init(esp_lcd_panel_handle_t panel)
{
    assert(panel->live);
    refs_at_init = power_refs();
    return fail_init ? ESP_FAIL : ESP_OK;
}

// A delete callback can consume the object even when it reports an error.
int esp_lcd_panel_del(esp_lcd_panel_handle_t panel)
{
    assert(panel->live && panels_freed == ios_freed);
    free(panel);
    panels_freed++;
    return panel_error;
}

int esp_lcd_panel_io_del(esp_lcd_panel_io_handle_t io)
{
    assert(io->live && panels_freed == ios_freed + 1);
    free(io);
    ios_freed++;
    return io_error;
}

static void check_released(int count, bool failed)
{
    void *out = &bus_token;
    assert(esp_board_manager_get_device_handle(OLED, &out) != ESP_OK);
    assert(out == NULL);
    check_device_state(failed);
    assert(panels_freed == count && ios_freed == count && bus_deletes == count);
}

static void init_and_get(void)
{
    assert(esp_board_device_init(OLED) == ESP_OK);
    void *out = NULL;
    assert(esp_board_manager_get_device_handle(OLED, &out) == ESP_OK);
    assert(out && ((esp_lcd_panel_t *)out)->live);
    assert(refs_at_init == VEXT && powered == VEXT);
}

static void rollback(void)
{
    bool shared = VEXT && !sensor_attached;
    if (shared) {
        assert(esp_board_device_init(POWER) == ESP_OK);
        assert(power_refs() == 1);
    }
    fail_init = true;
    assert(esp_board_device_init(OLED) == ESP_FAIL);
    assert(refs_at_init == VEXT + shared && power_refs() == shared);
    check_released(1, false);
    bool cleanup_failed = sensor_attached || panel_error || io_error;
    assert(power_off_calls == (VEXT && !cleanup_failed));
    assert(powered == (VEXT && cleanup_failed));
    if (shared) {
        assert(esp_board_device_deinit(POWER) == ESP_OK);
    }
    if (!sensor_attached) {
        // A second init runs release again. Stale panel/IO pointers would be freed twice.
        panel_error = io_error = ESP_OK;
        fail_init = false;
        init_and_get();
        assert(esp_board_device_deinit(OLED) == ESP_OK);
        check_released(2, false);
        assert(!powered && power_refs() == 0);
    }
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    const char *scenario = argv[1];
    sensor_attached = !strcmp(scenario, "sensor") || !strcmp(scenario, "rollback-sensor");
    if (!strcmp(scenario, "rollback-delete")) {
        panel_error = ESP_ERR_INVALID_ARG;
        io_error = ESP_ERR_INVALID_SIZE;
        rollback();
        return 0;
    }
    if (!strcmp(scenario, "rollback") || !strcmp(scenario, "rollback-sensor")) {
        rollback();
        return 0;
    }
    if (!strcmp(scenario, "normal")) {
        for (int i = 1; i <= 2; i++) {
            init_and_get();
            assert(esp_board_device_deinit(OLED) == ESP_OK);
            check_released(i, false);
            assert(!powered && power_off_calls == i * VEXT && power_refs() == 0);
        }
        return 0;
    }

    init_and_get();
    int expected = ESP_ERR_INVALID_STATE;
    if (!strcmp(scenario, "panel")) {
        expected = panel_error = ESP_FAIL;
    } else if (!strcmp(scenario, "io")) {
        expected = io_error = ESP_ERR_INVALID_ARG;
    } else if (!strcmp(scenario, "multiple")) {
        expected = panel_error = ESP_FAIL;
        io_error = ESP_ERR_INVALID_ARG;
        sensor_attached = true;
    } else if (VEXT && !strcmp(scenario, "power")) {
        fail_power_off = true;
        expected = ESP_BOARD_ERR_MANAGER_INVALID_ARG;
    } else {
        assert(sensor_attached);
    }
    assert(esp_board_device_deinit(OLED) == expected);
    check_released(1, true);
    assert(power_off_calls == fail_power_off && powered == VEXT);
    assert(esp_board_device_init(OLED) == ESP_ERR_INVALID_STATE);
    check_released(1, true);
    return 0;
}
