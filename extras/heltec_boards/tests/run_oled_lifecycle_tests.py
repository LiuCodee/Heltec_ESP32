#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build each real OLED driver and isolate terminal BMGR failures by process."""

import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
VARIANTS = {
    False: ("wifi_kit_32_v1", "wifi_lora_32_v1"),
    True: ("wifi_lora_32_v4_r8", "wifi_kit_32_v2", "wifi_kit_32_v3",
           "wifi_lora_32_v2", "wifi_lora_32_v3", "wifi_lora_32_v4",
           "wireless_stick", "wireless_stick_v3"),
}
CASES = ("normal", "sensor", "panel", "io", "multiple", "rollback", "rollback-sensor", "rollback-delete")
IDF_HEADERS = """
    driver/i2c_master.h freertos/FreeRTOS.h freertos/task.h freertos/semphr.h
    esp_check.h esp_err.h esp_log.h esp_lcd_io_i2c.h esp_lcd_panel_dev.h
    esp_lcd_panel_io.h esp_lcd_panel_ops.h esp_lcd_panel_ssd1306.h gen_board_device_custom.h
"""


def check_sources():
    sources = {}
    for vext, names in VARIANTS.items():
        paths = [HERE.parent / f"heltec_{name}" / "setup_device.c" for name in names]
        sources[vext] = paths[0]
        for path in paths[1:]:
            if path.read_bytes() != paths[0].read_bytes():
                raise SystemExit(f"{path} differs from {paths[0]}")
    print("OLED sources match (2 non-Vext, 8 Vext)")
    return sources


def build_inputs(build, bmgr):
    # Forward the SDK includes to one small host header, never shadow real BMGR headers.
    for name in IDF_HEADERS.split():
        path = build / name
        path.parent.mkdir(exist_ok=True)
        path.write_text('#include "host_idf.h"\n')
    if not bmgr:
        for name in ("esp_board_entry.h", "esp_board_device.h", "esp_board_periph.h"):
            (build / name).write_text('#include "fixture.h"\n')
        return [HERE / "bmgr_stub.c"]

    # The beta1 release splits the runtime and its weak pre-init hook.
    return [
        "-DREAL_BMGR", "-DCONFIG_ESP_BOARD_DEV_POWER_CTRL_SUPPORT=1",
        f"-I{bmgr}/include", f"-I{bmgr}/private_inc", f"-I{bmgr}/devices/dev_custom",
        f"-I{bmgr}/devices/dev_power_ctrl", f"-Wl,-T,{HERE}/registrations.ld",
        HERE / "real_board.c", bmgr / "devices/dev_custom/dev_custom.c",
        bmgr / "src/esp_board_device.c", bmgr / "src/esp_board_periph.c",
        bmgr / "src/esp_board_manager.c", bmgr / "src/esp_board_runtime_state.c",
        bmgr / "src/esp_board_runtime_pre_init.c",
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bmgr-dir", type=Path, help="ESP Board Manager component directory")
    args = parser.parse_args()
    sources = check_sources()
    with tempfile.TemporaryDirectory(prefix="heltec_oled_test_") as tmp:
        build = Path(tmp)
        cc = [os.environ.get("CC", "cc"), "-std=gnu17", "-Wall", "-Wextra", "-Werror",
              "-g", f"-I{HERE}", f"-I{build}"]
        sanitizers = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                      "-fno-omit-frame-pointer", "-no-pie"]
        if not sys.platform.startswith("linux"):
            sanitizers.remove("-no-pie")
        probe = subprocess.run([*cc, *sanitizers, "-x", "c", "-", "-o", build / "probe"],
                               input=b"int main(void) {return 0;}", stderr=subprocess.DEVNULL)
        if probe.returncode == 0:
            cc.extend(sanitizers)
            print("ASan + UBSan enabled")
        else:
            print("Warning: compiler does not support sanitizer flags")
        inputs = build_inputs(build, args.bmgr_dir)
        for vext, source in sources.items():
            exe = build / source.parent.name
            subprocess.run([*cc, f"-DVEXT={int(vext)}", source, HERE / "test_oled.c",
                            *inputs, "-o", exe], check=True)
            cases = CASES + (("power",) if vext else ())
            for case in cases:
                result = subprocess.run([exe, case], cwd=build, stderr=subprocess.PIPE)
                if result.returncode:
                    raise SystemExit(f"{exe.name} {case} failed\n{result.stderr.decode()}")
            print(f"{exe.name}: {len(cases)}/{len(cases)} passed")


if __name__ == "__main__":
    main()
