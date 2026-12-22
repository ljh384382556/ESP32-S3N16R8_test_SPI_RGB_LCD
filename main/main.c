#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_io_additions.h"
#include "esp_lcd_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "led_strip.h"

#include "lcd_pins.h"
#include "lcd_draw.h"
#include "st7701_init_cmds.h"
#include "pic.h"

static const char *TAG = "rgb_st7701";

static bool rgb_vsync_callback(esp_lcd_panel_handle_t panel,
                               const esp_lcd_rgb_panel_event_data_t *edata,
                               void *user_ctx)
{
    (void)panel;
    (void)edata;
    (void)user_ctx;
    return false;
}

//ESP-IDF 约定 data_gpio_nums[0..4]=B0..B4、[5..10]=G0..G5、[11..15]=R0..R4
static const int rgb_data_gpios[] = {
    // GPIO_NUM_40, GPIO_NUM_41, GPIO_NUM_42, GPIO_NUM_2, GPIO_NUM_1,
    // GPIO_NUM_21, GPIO_NUM_47, GPIO_NUM_19, GPIO_NUM_6, GPIO_NUM_38, GPIO_NUM_39,
    // GPIO_NUM_10, GPIO_NUM_11, GPIO_NUM_12, GPIO_NUM_13, GPIO_NUM_14,
    GPIO_NUM_14, GPIO_NUM_13, GPIO_NUM_12, GPIO_NUM_11, GPIO_NUM_10,               // B0..B4
    GPIO_NUM_39, GPIO_NUM_38, GPIO_NUM_6,  GPIO_NUM_19, GPIO_NUM_47, GPIO_NUM_21, // G0..G5
    GPIO_NUM_1,  GPIO_NUM_2,  GPIO_NUM_42, GPIO_NUM_41, GPIO_NUM_40,              // R0..R4
};

static void reset_st7701(void)
{
    gpio_reset_pin(LCD_RST_GPIO);
    gpio_set_direction(LCD_RST_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LCD_RST_GPIO, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(LCD_RST_GPIO, 1);
    vTaskDelay(pdMS_TO_TICKS(120));
}

static void send_st7701_init(esp_lcd_panel_io_handle_t io)
{
    for (size_t i = 0; i < lcd_init_cmds_size; i++) {
        ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(
            io, lcd_init_cmds[i].cmd,
            lcd_init_cmds[i].data_bytes ? lcd_init_cmds[i].data : NULL,
            lcd_init_cmds[i].data_bytes));
        if (lcd_init_cmds[i].delay_ms) {
            vTaskDelay(pdMS_TO_TICKS(lcd_init_cmds[i].delay_ms));
        }
    }
}

static led_strip_handle_t create_ws2812(void)
{
    led_strip_handle_t strip = NULL;
    led_strip_config_t strip_config = {
        .strip_gpio_num = GPIO_NUM_48,
        .max_leds = 1,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000,
        .mem_block_symbols = 64,
        .flags.with_dma = false,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &strip));
    ESP_ERROR_CHECK(led_strip_clear(strip));
    return strip;
}

void app_main(void)
{
    ESP_LOGI(TAG, "RGB LCD configuration:");
    ESP_LOGI(TAG, "  sync mode: DE");
    ESP_LOGI(TAG, "  PCLK_HZ=%lu HSW=%u HBP=%u HFP=%u VSW=%u VBP=%u VFP=%u",
             (unsigned long)LCD_PCLK_HZ,
             LCD_HSYNC_PULSE_WIDTH, LCD_HSYNC_BACK_PORCH, LCD_HSYNC_FRONT_PORCH,
             LCD_VSYNC_PULSE_WIDTH, LCD_VSYNC_BACK_PORCH, LCD_VSYNC_FRONT_PORCH);

    esp_lcd_rgb_panel_config_t rgb_config = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = LCD_PCLK_HZ,
            .h_res = LCD_H_RES,
            .v_res = LCD_V_RES,
            .hsync_pulse_width = LCD_HSYNC_PULSE_WIDTH,
            .hsync_back_porch = LCD_HSYNC_BACK_PORCH,
            .hsync_front_porch = LCD_HSYNC_FRONT_PORCH,
            .vsync_pulse_width = LCD_VSYNC_PULSE_WIDTH,
            .vsync_back_porch = LCD_VSYNC_BACK_PORCH,
            .vsync_front_porch = LCD_VSYNC_FRONT_PORCH,
            .flags = {
                .hsync_idle_low = LCD_HSYNC_IDLE_LOW,
                .vsync_idle_low = LCD_VSYNC_IDLE_LOW,
                .de_idle_high = LCD_DE_IDLE_HIGH,
                .pclk_active_neg = LCD_PCLK_ACTIVE_NEG,
                .pclk_idle_high = LCD_PCLK_IDLE_HIGH,
            },
        },
        .data_width = 16,
        .in_color_format = LCD_COLOR_FMT_RGB565,
        .out_color_format = LCD_COLOR_FMT_RGB565,
        .dma_burst_size = 64,
        .hsync_gpio_num = LCD_HSYNC_GPIO,
        .vsync_gpio_num = LCD_VSYNC_GPIO,
        .de_gpio_num = LCD_SYNC_MODE_DE ? LCD_DE_GPIO : GPIO_NUM_NC,
        .pclk_gpio_num = LCD_PCLK_GPIO,
        .disp_gpio_num = GPIO_NUM_NC,
        // bounce buffer开启，模拟STM32 LTDC内部FIFO，隔离PSRAM冲突
        .bounce_buffer_size_px = 1880,//5行像素 376*5=1880，满足整除要求
        .flags = {
            .refresh_on_demand = 0,
            .fb_in_psram = 1, // 帧缓冲放在PSRAM，bounce只是中转缓存在内部SRAM
        },
    };
    memcpy(rgb_config.data_gpio_nums, rgb_data_gpios, sizeof(rgb_data_gpios));

    esp_lcd_panel_handle_t panel = NULL;
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&rgb_config, &panel));
    const esp_lcd_rgb_panel_event_callbacks_t rgb_callbacks = {
        .on_vsync = rgb_vsync_callback,
    };
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(panel, &rgb_callbacks, NULL));

    spi_line_config_t line_config = {
        .cs_io_type = IO_TYPE_GPIO,
        .cs_gpio_num = LCD_SPI_CS_GPIO,
        .scl_io_type = IO_TYPE_GPIO,
        .scl_gpio_num = LCD_SPI_SCL_GPIO,
        .sda_io_type = IO_TYPE_GPIO,
        .sda_gpio_num = LCD_SPI_SDA_GPIO,
        .io_expander = NULL,
    };
    esp_lcd_panel_io_3wire_spi_config_t io_config = {
        .line_config = line_config,
        .expect_clk_speed = PANEL_IO_3WIRE_SPI_CLK_MAX,
        .spi_mode = 0,
        .lcd_cmd_bytes = 1,
        .lcd_param_bytes = 1,
        .flags = {
            .use_dc_bit = 1,
            .dc_zero_on_data = 0,
            .lsb_first = 0,
            .cs_high_active = 0,
            .del_keep_cs_inactive = 0,
        },
    };
    esp_lcd_panel_io_handle_t io = NULL;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_3wire_spi(&io_config, &io));

    reset_st7701();
    send_st7701_init(io);
    esp_lcd_panel_io_del(io);

    // ST7701 已退出 Sleep 并开显示，再启动 RGB 扫描，避免冷启动花屏
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));

    /* RMT is initialized only after the RGB LCD panel has been created. */
    led_strip_handle_t strip = create_ws2812();

    gpio_reset_pin(LCD_BL_GPIO);
    gpio_set_direction(LCD_BL_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LCD_BL_GPIO, 1);

    void *fb = NULL;
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(panel, 1, &fb));
    if (fb == NULL || !esp_ptr_external_ram(fb)) {
        ESP_LOGE(TAG, "Frame buffer is not in PSRAM");
        return;
    }

    // const uint16_t colors[] = {0xF800, 0x07E0, 0x001F};
    const uint16_t colors[] = {0x0000, 0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F, 0x8410, 0x4208, 0xC618, 0xFD20, 0xFC18, 0x8A20, 0x8010, 0x0010, 0x0400, 0x8400, 0xC618, 0x0011, 0x190E, 0x0451, 0xFEC0, 0xFD2A, 0xFC4D, 0xFBE0, 0x87FF, 0xADF5, 0x47EF, 0x9B66}; // 橙色、黄绿、天蓝
    const char *names[] = {"RED", "GREEN", "BLUE"};
    const char *names1[] = {"BLACK", "WHITE", "RED", "GREEN", "BLUE", "YELLOW", "CYAN", "MAGENTA",
                            "GRAY", "DARKGRAY", "LIGHTGRAY", "ORANGE", "PINK", "BROWN", "PURPLE",
                            "Dark Blue", "Dark Green", "OLIVE", "SILVER", "Navy Blue", "Navy Blue", "Dark Cyan",
                            "Gold", "CORAL", "Tomato Red", "Orange Red", "Sky Blue", "Light Blue",
                            "Blue-Green", "Yellow-Green"};
    size_t index = 0;
    size_t index1 = 0;
    const size_t pixels = LCD_H_RES * LCD_V_RES;
    while (true) {
        uint16_t *p = fb;
        for (size_t i = 0; i < pixels; i++) {
            p[i] = colors[index1];
        }
        lcd_show_string(p, 0, 0, "Hello World!", 32, 0xFFFF);
        lcd_show_int(p, 0, 40, 12345, 5, 32, 0xFFFF);
        lcd_show_float1(p, 0, 80, 12.3f, 4, 32, 0xFFFF);
        lcd_show_string(p, 0, 464, names1[index1], 32, 0xFFFF);
        lcd_fill_rect(p, 138, 200, 100, 100, 0xFFFF);

        lcd_show_picture_rgb565(p, 68, 600, 240, 320, gImage_1);


        uint8_t r = index == 0 ? 255 : 0;
        uint8_t g = index == 1 ? 255 : 0;
        uint8_t b = index == 2 ? 255 : 0;
        ESP_ERROR_CHECK(led_strip_set_pixel(strip, 0, r, g, b));
        ESP_ERROR_CHECK(led_strip_refresh(strip));
        ESP_LOGI(TAG, "Color: %s", names[index]);
        index = (index + 1) % 3;
        index1 = (index1 + 1) % 30;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

}
