# KM16 固件备份、刷写与恢复

> [!WARNING]
> **非官方测试固件，使用者自行承担风险和后果。** 刷写可能使设备无法启动或造成配置丢失。请先阅读[免责声明](README.md)。如果没有自己的有效备份或无法确认硬件型号，请停止刷写。
>
> **Use at your own risk.** Flashing can disable the device or erase its configuration. Read the [disclaimer](README.en.md) first. Stop if your hardware does not match or you cannot verify your own backup.

## 1. 核对设备 / Check the target

本指南适用于使用 STM32F103CB 和兼容 Maple DFU 引导程序的 KM16。安装 [dfu-util](https://dfu-util.sourceforge.net/)，只连接一台待刷写的 DFU 设备。拔线后按住**左上角第 1 键**插回，插好后松开。

This guide covers the STM32F103CB KM16 with the compatible Maple DFU bootloader. Install dfu-util and connect only one DFU target. Hold the **top-left key** while plugging in USB, then release it.

```sh
dfu-util -l -d 1eaf:0003
```

必须确认同一台设备的 `alt=2` 对应 `Flash 0x8002000`。如果地址、芯片、引导程序或容量不符，请停止。下文命令只使用应用区入口 `0x08002000`。

Check that the target reports `1eaf:0003` and `alt=2` at `0x08002000`. Stop if the address, chip, bootloader or flash size differs. Keep power connected throughout each transfer.

## 2. 备份 / Back up

在新的本地目录中执行以下命令。首次读取完成后，用第 1 键重新进入 DFU，再执行第二次读取。两个文件均应为 122,880 字节，且内容逐字节相同。备份可能含有个人配置，请离线保存。

Use a new local folder. After the first read, reconnect in DFU mode before the second read. Both files must be exactly 122,880 bytes and identical. Keep your backups private. They cover the application and settings area, excluding the bootloader.

```sh
dfu-util -d 1eaf:0003 -a 2 -U before-a.bin
# Reconnect in DFU mode before the second read.
dfu-util -d 1eaf:0003 -a 2 -U before-b.bin
wc -c before-a.bin before-b.bin
cmp before-a.bin before-b.bin
```

[上游备份说明](https://github.com/toptensoftware/rawMacroPad/tree/v0.2#saving-the-original-firmware)记录了读满后可能出现的 `LIBUSB_ERROR_PIPE`。如果文件长度或内容不符，或者出现其他错误，请先查明原因。

The [upstream guide](https://github.com/toptensoftware/rawMacroPad/tree/v0.2#saving-the-original-firmware) describes a possible end-of-read pipe error. Do not flash if the sizes or contents differ or if other errors remain unresolved.

## 3. 校验与刷写 / Verify and flash

从 [v0.2.0](https://github.com/ooizumi/km16-badge-rgb/releases/tag/v0.2.0) 下载 `km16-badge-rgb-v0.2.0.bin`。文件应为 24,356 字节。请先核对 SHA-256，再用第 1 键重新进入 DFU 并复查目标。刷写期间不要拔线。

Download the 24,356-byte release image and verify its SHA-256. Re-enter DFU and check the target again before writing. Never disconnect during the transfer.

```sh
shasum -a 256 km16-badge-rgb-v0.2.0.bin
# 6de91c7d7fef329001a62f290d75193eab36ebf62366c29f0f0d12394655fe65
```

```sh
dfu-util -l -d 1eaf:0003
dfu-util -d 1eaf:0003 -a 2 -D km16-badge-rgb-v0.2.0.bin
```

部分引导程序会在传输完成后立即重启，工具随后读取最终状态时可能报告 `LIBUSB_ERROR_PIPE`。遇到这个情况时，先确认传输已经结束，然后重新进入 DFU 读回校验。如果传输提前中断或校验不匹配，请停止使用该镜像。

The final status request may return `LIBUSB_ERROR_PIPE` if the device immediately reboots after the transfer. Wait for the transfer to finish, re-enter DFU and check the readback. A premature interruption or mismatch is a failure.

```sh
dfu-util -d 1eaf:0003 -a 2 -U after.bin
python3 -c '
from pathlib import Path
from hashlib import sha256
before = Path("before-a.bin").read_bytes()
after = Path("after.bin").read_bytes()
image = Path("km16-badge-rgb-v0.2.0.bin").read_bytes()
if sha256(image).hexdigest() != "6de91c7d7fef329001a62f290d75193eab36ebf62366c29f0f0d12394655fe65":
    raise SystemExit("unexpected firmware image")
if len(before) != 122880 or len(after) != 122880:
    raise SystemExit("incomplete readback")
if after[:len(image)] != image or after[24576:] != before[24576:]:
    raise SystemExit("readback mismatch")
print("verified")
'
```

校验通过后，按住**右下角第 16 键**重新接入，看到铭牌亮红再松开。松开所有键重新接入即可退出测试。

Hold the **bottom-right key** on reconnection and release when the badge lights red. Reconnect without holding any keys to leave the test.

## 4. 恢复 / Restore

恢复时必须使用同一台设备上验证过的备份。重新进入 DFU 模式，复查目标地址后再写回。恢复会覆盖备份之后更改的设置。

Use your own verified backup from this exact device. Re-enter DFU and confirm the target. Restoring also replaces settings changed since the backup.

```sh
dfu-util -l -d 1eaf:0003
dfu-util -d 1eaf:0003 -a 2 -D before-a.bin
```

写入结束后重新进入 DFU，读回新的文件并用 `cmp` 与备份比较。确认一致后，松开所有键重新插入 USB。

After completion, re-enter DFU, read into a new file and compare it to your backup with `cmp`. Reconnect with no keys held after verification.
