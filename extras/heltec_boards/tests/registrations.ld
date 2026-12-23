/* SPDX-License-Identifier: MIT */
/* Expose the host driver's registration and power callback to BMGR lookups. */
SECTIONS {
    .heltec_registry : ALIGN(8) SUBALIGN(8) {
        _esp_board_entries_array_start = .;
        KEEP(*(.esp_board_entries_desc))
        _esp_board_entries_array_end = .;
        _esp_board_extra_func_array_start = .;
        KEEP(*(.esp_board_extra_func))
        _esp_board_extra_func_array_end = .;
    }
}
INSERT AFTER .data;
