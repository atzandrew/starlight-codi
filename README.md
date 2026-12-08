# starlight-codi

Replacement firmware for the cover display ("CoDi") of the Planet Computers
Cosmo Communicator, aimed at use as a Linux laptop.

Status: early bring-up. Nothing here is ready to flash yet.

## Goals

- Status strip: clock, battery, notifications.
- Touchpad for the host (relative pointer).
- Media controls.
- Smooth drawing (LVGL with DMA2D), instead of the 4-6 fps of the stock UI.
- Keep every non-display duty of the stock firmware (USB host switching,
  keys, lid/cover status), so nothing on the host side regresses.

## Hardware

- MCU: STM32L4R9AII6 (Cortex-M4F, 120 MHz, 640 KB SRAM, 2 MB flash).
- Display: 240 x 536 AMOLED, MIPI DSI command mode with TE.
- Touch: FocalTech controller on I2C.
- External 64 MB octal NOR flash (OCTOSPI).
- Host link: UART at 230400 baud.

## Flash layout and recovery

The stock bootloader (ST's STM32L4xx IAP example) lives below 0x08080000 and
is never touched. The application starts at 0x08080000.

The bootloader enters its download menu when the host holds GPIO80 high while
pulsing the STM32 reset (GPIO77). It does not need anything from the running
application, so a broken application can always be replaced. To go back to
stock, flash Planet's original image the same way.

## License

GPL-2.0 (see LICENSE). Third-party code (ST HAL, CMSIS, LVGL) keeps its own
license.
