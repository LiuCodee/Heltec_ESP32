// SPDX-License-Identifier: MIT
#pragma once

#include "host_idf.h"

#define OLED "oled_ssd1306"
#define BUS "i2c_oled"
#define POWER "vext_power"

extern dev_custom_oled_ssd1306_config_t oled_config;
int bus_init(void *cfg, int size, void **out);
int i2c_del_master_bus(void *bus);
int set_power(void *handle, const char *name, bool on);
int power_refs(void);
void check_device_state(bool failed);

#ifdef REAL_BMGR
#include "esp_board_manager.h"
#include "esp_board_periph.h"
#else
#define ESP_BOARD_ERR_MANAGER_DEVICE_NOT_FOUND (0x80000 - 3)
#define ESP_BOARD_ERR_MANAGER_INVALID_ARG (0x80000 - 4)
#define CUSTOM_DEVICE_IMPLEMENT(name, init, deinit) \
    int (*driver_init)(void *, int, void **) = init; \
    int (*driver_deinit)(void *) = deinit
extern int (*driver_init)(void *, int, void **);
extern int (*driver_deinit)(void *);
int esp_board_device_init(const char *name);
int esp_board_device_deinit(const char *name);
int esp_board_device_power_ctrl(const char *name, bool on);
int esp_board_manager_get_device_handle(const char *name, void **out);
int esp_board_periph_ref_handle(const char *name, void **out);
int esp_board_periph_unref_handle(const char *name);
#endif
