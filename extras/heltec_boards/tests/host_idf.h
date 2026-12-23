// SPDX-License-Identifier: MIT
#pragma once

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL (-1)
#define ESP_ERR_NO_MEM 0x101
#define ESP_ERR_INVALID_ARG 0x102
#define ESP_ERR_INVALID_STATE 0x103
#define ESP_ERR_INVALID_SIZE 0x104
#define ESP_ERR_NOT_FOUND 0x105
#define ESP_ERR_NOT_SUPPORTED 0x106
#define ESP_LOGE(tag, fmt, ...) fprintf(stderr, "%s: " fmt "\n", tag, ##__VA_ARGS__)
#define ESP_LOGW ESP_LOGE
#define ESP_LOGI(tag, ...) ((void)(tag))
#define ESP_LOGD ESP_LOGI
#define esp_err_to_name(err) ((err) == ESP_OK ? "OK" : "injected error")
#define ESP_ERROR_CHECK_WITHOUT_ABORT(expr) ((void)(expr))
#define ESP_GOTO_ON_FALSE(cond, error, label, ...) do { if (!(cond)) { ret = (error); goto label; } } while (0)
#define ESP_GOTO_ON_ERROR(expr, label, ...) do { ret = (expr); if (ret != ESP_OK) goto label; } while (0)
#define ESP_RETURN_ON_ERROR(expr, tag, ...) do { (void)(tag); int rc = (expr); if (rc != ESP_OK) return rc; } while (0)

// Single task, no scheduling or blocking on the host.
typedef void *TaskHandle_t;
typedef int StaticSemaphore_t;
typedef StaticSemaphore_t *SemaphoreHandle_t;
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(mux) ((void)(mux))
#define portEXIT_CRITICAL(mux) ((void)(mux))
#define xSemaphoreCreateMutexStatic(buf) (buf)
#define pdTRUE 1
#define xSemaphoreTake(sem, delay) ((void)(sem), pdTRUE)
#define xSemaphoreGive(sem) ((void)(sem))
#define xTaskGetCurrentTaskHandle() ((TaskHandle_t)1)
#define pdMS_TO_TICKS(ms) (ms)
#define vTaskDelay(ticks) ((void)(ticks))

typedef struct {
    const char *name, *type, *chip;
    int8_t i2c_addr;
    int32_t scl_speed_hz;
    int8_t reset_gpio_num, height, column_offset;
    uint8_t peripheral_count;
    const char *peripheral_name;
} dev_custom_oled_ssd1306_config_t;

typedef void *i2c_master_bus_handle_t;
typedef struct { int live; } esp_lcd_panel_t;
typedef struct { int live; } esp_lcd_panel_io_t;
typedef esp_lcd_panel_t *esp_lcd_panel_handle_t;
typedef esp_lcd_panel_io_t *esp_lcd_panel_io_handle_t;
typedef struct {
    int dev_addr, scl_speed_hz, control_phase_bytes, dc_bit_offset, lcd_cmd_bits, lcd_param_bits;
} esp_lcd_panel_io_i2c_config_t;
typedef struct { int height; } esp_lcd_panel_ssd1306_config_t;
typedef struct {
    int reset_gpio_num, bits_per_pixel;
    void *vendor_config;
} esp_lcd_panel_dev_config_t;

esp_err_t esp_lcd_new_panel_io_i2c(i2c_master_bus_handle_t, const esp_lcd_panel_io_i2c_config_t *,
                                   esp_lcd_panel_io_handle_t *);
esp_err_t esp_lcd_new_panel_ssd1306(esp_lcd_panel_io_handle_t, const esp_lcd_panel_dev_config_t *,
                                    esp_lcd_panel_handle_t *);
esp_err_t esp_lcd_panel_init(esp_lcd_panel_handle_t);
esp_err_t esp_lcd_panel_del(esp_lcd_panel_handle_t);
esp_err_t esp_lcd_panel_io_del(esp_lcd_panel_io_handle_t);
#define esp_lcd_panel_reset(panel) ((panel)->live ? ESP_OK : ESP_FAIL)
#define esp_lcd_panel_set_gap(panel, x, y) esp_lcd_panel_reset(panel)
