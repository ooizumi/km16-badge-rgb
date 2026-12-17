# KM16 Badge RGB

[English](README.en.md) · [下载 v0.2.0 测试版](https://github.com/ooizumi/km16-badge-rgb/releases/tag/v0.2.0) · [备份、刷写与恢复](FLASHING.md)

> [!WARNING]
> **非官方测试固件。使用者自行承担全部风险和后果。**
>
> 下载、编译、修改、刷写或使用本固件可能导致设备无法启动、按键失效、USB 断连、配置或数据丢失、硬件损坏，也可能影响保修。请先核对硬件版本，备份自己的固件并确认能进入恢复模式。如果无法接受这些风险，请勿刷写。
>
> 本项目按现状提供，不作任何明示或暗示的担保。在适用法律允许的最大范围内，作者、维护者和贡献者不对由此产生的任何损失或损害承担责任。
>
> **Unofficial test firmware. Use at your own risk.** See the [English disclaimer](README.en.md).

在普通 USB 模式下，电脑可以用 8 位 RGB 分量调节 KM16 右侧的 MMD 铭牌。按住右下角的第 16 键上电，也可以直接用旋钮混色。

独立测试模式已在一台搭载 STM32F103CB 的 KM16 上确认整块铭牌平滑变色。新增的普通 USB 调色路径通过了 ARM 模拟运行和报文测试。三路 PWM 分别控制红、绿、蓝的亮度，每路有 256 个设定值。整块铭牌在同一时刻显示同一种混合色，彩虹效果会随时间变色。

## 启动方式

| 插入 USB 时的操作 | 启动后的状态 |
| --- | --- |
| 按住右下角第 16 键，看到铭牌亮红后松开 | 进入独立灯光测试。键盘暂时不会向电脑报告按键和旋钮事件 |
| 松开所有键，重新插入 | 进入普通 USB 模式，使用 Raw HID 协议控制按键灯、底灯和铭牌 |
| 按住左上角第 1 键，插好后松开 | 进入 DFU 刷写模式。请按[刷写指南](FLASHING.md)操作 |

普通启动使用 Raw HID 协议，需要兼容的电脑端程序。刷入后原厂 VIA 功能会被替换。直接重插不会恢复原厂固件，恢复时需要写回自己的备份。

## 普通 USB 模式

电脑向 `1209:88BF` 发送 64 字节的 Raw HID 报告。表内是设备收到的十六进制字节，未列出的尾部字节填零。部分 HID 客户端会在这 64 字节前另加一个值为零的报告 ID。

| 报告开头 | 作用 |
| --- | --- |
| `01 00 00` | 关闭看门狗闪烁。需要超时保护时也可设置非零超时并定期续期 |
| `02 01` | 打开 LED 总电源 |
| `04 02 40 00 BF` | 将铭牌设为偏蓝的紫色，红 64、绿 0、蓝 191 |
| `05 02 40 00 BF` | 用颜色数组设置同一颜色，铭牌只取第一组 RGB |
| `06 02 00 40 00 BF` | 单独设置铭牌，唯一有效的位置为 0 |

铭牌收到新颜色后会保持该配比。电脑只需在颜色或亮度改变时发送新的 RGB 值。仅支持开关的旧客户端可以继续用 0 和 255 指定各通道的状态。对于中间值，固件现在会按亮度输出。单灯指令 `06` 会忽略无效位置，处理完成后不会再误触发重启。

## 灯光测试

自动演示每 30 秒重复一次。前 6 秒依次显示红、绿、蓝，接着用 6 秒从蓝色经过紫色过渡到红色。第 12 秒开始循环彩虹，第 18 秒开始让红色逐渐熄灭。最后 8 秒用于底灯对照和熄灯，随后重新开始。

| 测试模式下的操作 | 效果 |
| --- | --- |
| 转动左小、右小或大旋钮 | 停止自动演示，分别调节红、绿、蓝通道。每格变化 4，范围为 0 到 255 |
| 按下旋钮 | 将对应通道清零 |
| 按第 16 键 | 从头播放自动演示 |
| 按第 1 至 8 键 | 暂停演示，熄灭铭牌，向对应的底灯位置单独发送白色。实测设备有 6 个可见底灯位置 |

## 工作原理与范围

[BadgeProbe.h](firmware/km16/BadgeProbe.h) 在启动 Raw HID 之前检查第 16 键。两个模式共用 [BadgePwm.h](firmware/km16/BadgePwm.h) 的 TIM4 前三个通道，以 2 kHz 驱动低电平点亮的 PB6（绿）、PB7（蓝）、PB8（红）。PB9 继续发送底灯数据。[BadgePattern.h](firmware/km16/BadgePattern.h) 负责生成渐变和处理旋钮输入。

[LedReport.h](firmware/km16/LedReport.h) 负责按灯组和位置解析三种 RGB 指令。普通模式未连接兼容客户端时，红色指示灯会按上游的看门狗逻辑闪烁。

## 编译与测试

发布版使用 Arduino CLI 1.6.0、STM32duino 3.0.0 和 xPack Arm GNU GCC 14.2.1-1.1。以下命令从仓库根目录执行，只编译，不刷写。

```sh
index=https://raw.githubusercontent.com/stm32duino/BoardManagerFiles/main/package_stmicroelectronics_index.json
arduino-cli core update-index --additional-urls "$index"
arduino-cli core install STMicroelectronics:stm32@3.0.0 --additional-urls "$index"
arduino-cli compile --jobs 5 --build-path "$PWD/build" --output-dir "$PWD/out" \
  --fqbn 'STMicroelectronics:stm32:GenF1:pnum=BLACKPILL_F103CB,upload_method=dfu2Method,xserial=generic,usb=none' \
  firmware/km16
```

输出文件为 `out/km16.ino.bin`。建议使用较短的构建路径。路径过长时，Arduino CLI 可能把一组目标文件打包后再链接，导致二进制文件的布局和校验值发生变化。

电脑上可以直接运行灯效测试。测试会逐毫秒检查一轮演示，覆盖蓝红混色、亮度范围、底灯位置、旋钮和计时器回绕。

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -Werror tests/check_pattern.cpp -o build/check_pattern
./build/check_pattern
c++ -std=c++17 -Wall -Wextra -Werror tests/check_reports.cpp -o build/check_reports
./build/check_reports
```

## 来源与许可

本项目基于 Topten Software 的 [rawMacroPad v0.2](https://github.com/toptensoftware/rawMacroPad/tree/090338200303f569c13ff1334ccfc6a791d256f8/firmware/km16)。铭牌测试代码采用 [MIT 许可](LICENSE)。USB 组件、Arduino Core 和工具链中的第三方代码各自保留原许可，详见[第三方声明](THIRD_PARTY.md)。
