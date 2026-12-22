# ESP32-S3 RGB LCD + WS2812B

Native ESP-IDF C project for HT286B5-C30-02 / ST7701S/ST7701SN (376×960) and one WS2812B on GPIO48.

## Confirmed configuration

- ESP32-S3 N16R8, 16 MB flash, 8 MB Octal PSRAM
- ESP-IDF 6.1.1
- 40 MHz external crystal, 240 MHz CPU
- PCLK 16 MHz
- H: pulse 2, back porch 27, front porch 8
- V: pulse 2, back porch 9, front porch 9
- DE mode
- RGB565 PSRAM frame buffer
- 3-wire SPI initialization clock 10 MHz

The supplied ST7701 sequence and all pins are in `main/st7701_init_cmds.c` and `main/lcd_pins.h`.

## 16-bit RGB data line mapping (2026-12-21 实测确认)

底板把 ESP32-S3 的 16 根数据线按模组 FPC 10~25 脚顺序（R4..R0、G5..G0、B4..B0，均为降序）接入，与 ESP-IDF 约定正好**整串反序**。表现在：R/B 两组互换 + 每组内部高低位反接，所以纯红绿蓝白黑正常，灰阶/混合色全错。软件用 `main.c` 的 `rgb_data_gpios[]` 直接纠正（GPIO 矩阵可任意映射，无需改板）：

- `data_gpio_nums[0..4]` = B0..B4 = GPIO14,13,12,11,10
- `data_gpio_nums[5..10]` = G0..G5 = GPIO39,38,6,19,47,21
- `data_gpio_nums[11..15]` = R0..R4 = GPIO1,2,42,41,40

同时 ST7701 的 `0x36`（MADCTL）必须保持 `0x00`（BGR=0 → RGB）。**不要用 `0x36=0x08` 去补偿 R/B 互换**：那只能遮住组间对调，组内反序仍在，混合色依旧错误。

## Timing/polarity adjustments

The macros in `main/lcd_pins.h` start with:

- `LCD_HSYNC_IDLE_LOW false`
- `LCD_VSYNC_IDLE_LOW false`
- `LCD_DE_IDLE_HIGH false`
- `LCD_PCLK_ACTIVE_NEG true`

If the image is shifted or abnormal, adjust these polarity macros together with the panel supplier's timing specification. ESP-IDF RGB timing interprets `hsync_idle_low`/`vsync_idle_low` as the idle level, `de_idle_high` as DE idle level, and `pclk_active_neg` as clock polarity. 当前极性与 ST7701 RGBCTRL(0xC3h)=0x00 一致：DE 高有效、VS/HS 低有效、DOTCLK 上升沿采样。

In ESP-IDF 6.1 the RGB panel configuration does not contain `rgb_ele_order`; the ST7701 0x36 initialization command in the supplied sequence controls RGB scan/element order and is kept as `0x00`.

## Initialization order / notes

- 初始化表开头先发 `0x11`(SLPOUT)+120 ms，再写厂商寄存器（与厂商参考一致）。
- `0xC3`(RGBCTRL) 属于 BK0，已移到 `0xFF ... 0x00` 之后；BK1 段内不再写未定义寄存器。
- 先完成 3-wire SPI 初始化并 `esp_lcd_panel_io_del()`，再 `esp_lcd_panel_init()` 启动 RGB 扫描。
- `main/pic.h` 中 `gImage_4` 实为 100×100（20000 字节），声明已同步。

## WS2812B (GPIO48)

GPIO48 仅接 WS2812B DIN，LCD 16 根数据线不占用 GPIO48。led_strip(RMT) 在 RGB 面板创建之后初始化即可。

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
