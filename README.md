# ESP32-S3 RGB LCD + WS2812B

Native ESP-IDF C project for HT286B5-C30-02 / ST7701S/ST7701SN (376×960) and one WS2812B on GPIO48.

## Confirmed configuration

- ESP32-S3 N16R8, 16 MB flash, 8 MB Octal PSRAM
- ESP-IDF 6.1.1
- 40 MHz external crystal, 240 MHz CPU
- PCLK 24 MHz
- H: pulse 2, back porch 27, front porch 8
- V: pulse 2, back porch 9, front porch 9
- DE mode
- RGB565 PSRAM frame buffer
- 3-wire SPI initialization clock 10 MHz

The supplied ST7701 sequence and all pins are in `main/st7701_init_cmds.c` and `main/lcd_pins.h`.

## Timing/polarity adjustments

The macros in `main/lcd_pins.h` start with:

- `LCD_HSYNC_IDLE_LOW false`
- `LCD_VSYNC_IDLE_LOW false`
- `LCD_DE_IDLE_HIGH true`
- `LCD_PCLK_ACTIVE_NEG true`

If the image is shifted or abnormal, adjust these polarity macros together with the panel supplier's timing specification. ESP-IDF RGB timing interprets `hsync_idle_low`/`vsync_idle_low` as the idle level, `de_idle_high` as DE idle level, and `pclk_active_neg` as clock polarity.

In ESP-IDF 6.1 the RGB panel configuration does not contain `rgb_ele_order`; the ST7701 0x36 initialization command in the supplied sequence controls RGB scan/element order and is kept as `0x00`.

## GPIO48 coexistence

GPIO48 is shared by LCD G3 and WS2812B DIN. This project does not call ordinary GPIO configuration or `gpio_set_level()` for GPIO48. The RGB LCD panel is created before the led_strip RMT device; LCD_CAM and RMT route GPIO48 through their peripherals.

Confirm the board schematic and any GPIO48 isolation/buffering. RGB G3 and WS2812B timing may require appropriate board switching or isolation. If the LCD flickers, 降低 WS2812B 刷新频率、检查 GPIO48 走线或加串阻.

## Backlight

The 12.8 V backlight is rated 20 mA and is driven through an S8050 transistor circuit. GPIO7 drives the transistor base only and must not be connected directly to the 12.8 V supply. Check the 12.8 V boost supply, S8050 bias/polarity, BL wiring, and transistor ground/current path if the backlight does not light.

## Build and flash

From an ESP-IDF 6.1.1 terminal:

```text
idf.py set-target esp32s3
idf.py reconfigure
idf.py build
idf.py -p COMx flash monitor
```

In VS Code, use an ESP-IDF v6.1.1 configured terminal or the ESP-IDF build/flash commands.

## Component Manager

`idf_component.yml` declares:

- `espressif/esp_lcd_st7701`
- `espressif/esp_lcd_panel_io_additions`
- `espressif/led_strip`

If `managed_components/` is not created, enable/download project dependencies from the ESP-IDF Component Manager or run the project in a correctly activated ESP-IDF 6.1.1 environment. Do not add third-party Arduino dependencies.

ESP-IDF 6.1.1 uses `esp_lcd_rgb_panel_register_event_callbacks()` (the callback group API); user requested callback registration is implemented through this API.
