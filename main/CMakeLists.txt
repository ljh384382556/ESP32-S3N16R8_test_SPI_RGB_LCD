idf_component_register(
    SRCS "main.c" "st7701_init_cmds.c" "lcd_draw.c" "pic.c"
    INCLUDE_DIRS "."
    REQUIRES esp_lcd esp_driver_gpio esp_driver_rmt esp_lcd_st7701 esp_lcd_panel_io_additions led_strip
)
