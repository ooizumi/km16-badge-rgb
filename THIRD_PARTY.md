# Sources and third-party notices

## Firmware

This project adds USB badge PWM and a standalone test to Topten Software's [rawMacroPad v0.2](https://github.com/toptensoftware/rawMacroPad/tree/090338200303f569c13ff1334ccfc6a791d256f8/firmware/km16). The pinned commit is `090338200303f569c13ff1334ccfc6a791d256f8`. The original [MIT notice](LICENSE) is included unchanged. The badge additions are also provided under MIT. Components with separate notices retain their own licenses.

The project adds `BadgePattern.h`, `BadgeProbe.h`, `BadgePwm.h` and `LedReport.h`. It updates the PWM driver, boot selection and LED commands in `KM16.h` and `km16.ino`. The upstream encoder and USB files retain their notices. The automatic flashing script is omitted.

## ST USB components

Copyright © 2015, 2019 STMicroelectronics. All rights reserved. The ST USB components are supplied under the [Ultimate Liberty Software License Agreement, SLA0044](licenses/STM32-USB-SLA0044.md). The ST USB code may be used and executed only on or in combination with devices manufactured by or for STMicroelectronics. The project does not relicense that code under MIT.

This includes the ST code in `firmware/km16/src/usbd_conf.c`, `usbd_desc.c`, `usbd_ep_conf.c`, `usbd_ep_conf.h`, `usbd_customhid.c`, `usbd_customhid.h` and the USB device middleware included through the wrappers. Source headers and upstream modifications are preserved. This project is independent of the hardware and component vendors.

## Runtime and build inputs

The firmware uses the [STM32duino 3.0.0 board package](https://github.com/stm32duino/Arduino_Core_STM32/releases/download/3.0.0/STM32-3.0.0.tar.bz2) with SHA-256 `75a92c551873f030b95729bad0880757428b33455d3bf47cd6796f37f07387c5`. The [package license index](licenses/Arduino-Core-STM32.md) and individual source headers describe the terms for its components.

| Component | Source and license information |
| --- | --- |
| Arduino core and API | [Core sources](https://github.com/stm32duino/Arduino_Core_STM32/tree/3.0.0/cores/arduino), including code by the Arduino Team and contributors under [LGPL 2.1](licenses/LGPL-2.1.txt) or later as indicated in the individual files |
| SrcWrapper | [Sources](https://github.com/stm32duino/Arduino_Core_STM32/tree/3.0.0/libraries/SrcWrapper), including the [PJRC.COM, LLC notice](licenses/PJRC-new.cpp.txt) |
| STM32F103 pill variant | Copyright © 2018–2021 STMicroelectronics. [BSD 3-Clause terms](licenses/Arduino-Core-STM32.md#bsd-3-clause-license) |
| STM32F1 HAL and low-level drivers | [STMicroelectronics BSD 3-Clause notice](licenses/STM32F1-HAL.md) |
| CMSIS | STM32F1 device headers and [Arm CMSIS 6.3.0](https://github.com/stm32duino/ArduinoModule-CMSIS/releases/download/6.3.0/CMSIS-6.3.0.tar.bz2), including Arm Limited core headers, copyright © 2009–2024. [Apache 2.0](licenses/STM32F1-CMSIS.md) |
| GNU Arm toolchain | xPack Arm GNU GCC 14.2.1-1.1, [GCC Runtime Library Exception](licenses/COPYING.RUNTIME), [GPL 3](licenses/COPYING3) and [newlib 4.4.0 notices](licenses/COPYING.NEWLIB) |

The [v0.2.0 release](https://github.com/ooizumi/km16-badge-rgb/releases/tag/v0.2.0) includes the sketch source and a separate `STM32duino-3.0.0-core-source.tar.gz` containing the unmodified Arduino core, SrcWrapper and USBDevice library sources from the board package. Install the full board package for the remaining drivers, variant and build tools. The archive contains source code, not a firmware image.

To relink with a modified Arduino core, install the pinned board package using the [build instructions](README.md#编译与测试), replace the corresponding library sources in your local installation, then rebuild the sketch in a fresh build directory. The firmware may be modified for personal use and reverse engineered for debugging those modifications as provided by the LGPL. The licenses of individual components continue to apply.
