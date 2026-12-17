# KM16 Badge RGB

[中文](README.md) · [Download v0.2.0](https://github.com/ooizumi/km16-badge-rgb/releases/tag/v0.2.0) · [Backup, installation and recovery](FLASHING.md)

> [!WARNING]
> **Unofficial test firmware. Use at your own risk.**
>
> You assume all risks and consequences of downloading, building, modifying, flashing and using this software. Possible outcomes include an unbootable device, loss of input or USB connectivity, lost settings or data, hardware damage and changes to warranty coverage. Verify the hardware revision, back up your own firmware and confirm access to recovery mode before flashing. Do not proceed if you cannot accept these risks.
>
> This project is provided as is, without any express or implied warranty. To the fullest extent permitted by applicable law, the authors, maintainers and contributors disclaim liability for any resulting loss or damage.

This firmware enables full 8-bit RGB control of the KM16 MMD badge over USB and includes a standalone color test. It uses three hardware PWM channels with 256 brightness settings per channel. One STM32F103CB unit showed a smooth blue-to-red transition across the entire badge in standalone mode. The new USB controls have passed ARM emulation and report tests. The rainbow cycles through colors over time. The badge displays a single mixed color at a time.

## Start the test

Hold the **bottom-right key (16)** while connecting USB. Release it when the badge turns red. The test runs locally with no host software. The macropad stays off the USB HID bus during the test.

Each 30-second cycle starts with red, green and blue for two seconds each. Watch the six-second blue-to-red fade, the six-second color wheel and the four-second red fade-out. The badge then goes dark during the underglow check. Six positions light up together before the two extra data positions are probed.

| In test mode | Action |
| --- | --- |
| Turn the small left knob | Pause the animation and adjust red |
| Turn the small right knob | Pause the animation and adjust green |
| Turn the large knob | Pause the animation and adjust blue |
| Click a knob | Set that channel to zero |
| Press key 16 | Restart the animation |
| Press keys 1–8 individually | Turn off the badge and select one underglow position in white. Only six positions were visible on the tested unit |

The knobs change brightness in steps of four, clamped to 0–255. TIM4 runs at 2 kHz. PB6, PB7 and PB8 drive green, blue and red respectively, all active low. PB9 remains the underglow data pin.

## Return to normal operation

Release all keys and reconnect USB. Normal boot uses the [rawMacroPad v0.2](https://github.com/toptensoftware/rawMacroPad/tree/v0.2) Raw HID protocol. A compatible host is required for normal use. The original red watchdog flash can occur until a client connects. Both modes use the same 2 kHz PWM driver.

## Raw HID commands

Send 64-byte reports to `1209:88BF`, padding with zeros. The examples show hexadecimal bytes as received by the firmware. Some HID libraries require a separate zero report ID. Set the watchdog policy first (for example, `01 00 00` to disable it) and switch on LED power with `02 01`.

- `04 02 40 00 BF` sets red to 64, green to 0 and blue to 191.
- `05 02 40 00 BF` uses the first RGB triplet from the color array.
- `06 02 00 40 00 BF` addresses the only badge pixel at index 0.

All three commands retain all eight bits per channel. Send a new value when the desired color changes. Single-pixel commands ignore out-of-range indices and no longer fall through to the device reset command.

Flashing replaces stock VIA operation. To return to the previous firmware, restore your own backup. The **top-left key (1)** selects the DFU bootloader on connection.

## Build and test

See the [commands in the main README](README.md#编译与测试). The release was built using Arduino CLI 1.6.0, STM32duino 3.0.0 and xPack Arm GNU GCC 14.2.1-1.1. Use a short build path. Long paths can cause Arduino CLI to group object files into archives and change the linked image. The native C++ test covers every millisecond of the animation, all 256 steps of the blue-to-red fade, underglow selection, knob handling and clock rollover. The second test covers all RGB report types, channel levels and index bounds.

The badge changes are available under the [MIT license](LICENSE). See [third-party notices](THIRD_PARTY.md) for the upstream firmware, ST USB components and runtime licenses.
