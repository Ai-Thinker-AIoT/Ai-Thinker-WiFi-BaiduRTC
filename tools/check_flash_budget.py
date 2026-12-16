#!/usr/bin/env python3
"""检查固件与 OTA 包是否在芯片可写槽安全上限内。

用法：
  python3 tools/check_flash_budget.py [--chip bl616cl|bl602] [--bin PATH] [--ota PATH]
默认检查 BL616CL；退出码：0 在预算内；1 超限或产物缺失。
"""
import argparse
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]

CHIPS = {
    "bl616cl": {
        "name": "BL616CL",
        "bin": ROOT / "chips" / "bl616cl" / "build" / "build" / "build_out" / "axk_bl616cl.bin",
        "ota": ROOT / "chips" / "bl616cl" / "net_ota" / "axk_bl616cl_ota.bin",
        # 备份槽上限，见 partition_cfg_4M.toml 的 FW size1
        "slot": 0x168000,
        # 平台包在 app 之外的固定开销
        "overhead": 169,
        "warn": None,
    },
    "bl602": {
        "name": "BL602",
        "bin": ROOT / "chips" / "bl602" / "build" / "build_out" / "axk.bin",
        "ota": None,
        # slot0 起点 64 KB 到 slot1 起点 1344 KB 为 1,280 KB；
        # 分区表标称 1,370 KB 与 slot1 有 90 KB 重叠，不能按标称值使用。
        "slot": 0x140000,
        "overhead": 1024,
        # 接近上限前提前告警，给后续版本留出调整时间。
        "warn": 0x13B000,
    },
}


def kb(value):
    return "%.1f" % (value / 1024.0)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--chip", choices=sorted(CHIPS), default="bl616cl")
    ap.add_argument("--bin", default=None)
    ap.add_argument("--ota", default=None)
    args = ap.parse_args()

    cfg = CHIPS[args.chip]
    bin_path = pathlib.Path(args.bin) if args.bin else cfg["bin"]
    ota_path = pathlib.Path(args.ota) if args.ota else cfg["ota"]
    slot = cfg["slot"]
    overhead = cfg["overhead"]

    if not bin_path.exists():
        print("缺少 %s app 产物：%s" % (cfg["name"], bin_path))
        return 1
    size = bin_path.stat().st_size
    package = size + overhead
    margin = slot - package
    print("%s: app=%s KB，按 OTA 开销计=%s KB，安全上限=%s KB，余量=%s KB"
          % (cfg["name"], kb(size), kb(package), kb(slot), kb(margin)))
    if margin < 0:
        print("超出 %s 安全上限 %s KB" % (cfg["name"], kb(-margin)))
        return 1
    if cfg["warn"] is not None and package > cfg["warn"]:
        print("警告：%s 已接近安全上限，仅余 %s KB"
              % (cfg["name"], kb(slot - cfg["warn"])))

    if ota_path is not None and ota_path.exists():
        ota_size = ota_path.stat().st_size
        ota_margin = slot - ota_size
        print("%s: 现有 OTA 包=%s KB，余量=%s KB"
              % (cfg["name"], kb(ota_size), kb(ota_margin)))
        if ota_margin < 0:
            print("OTA 包超出 %s 安全上限 %s KB" % (cfg["name"], kb(-ota_margin)))
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
