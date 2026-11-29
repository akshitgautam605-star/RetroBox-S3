
idf_component_register(
    SRCS
        "main.c"
        "dashboard.c"
        "sd_manager.c"
        "snake_game.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        esp_lcd
        esp_lcd_ili9488
        esp_adc
        driver
        fatfs
        sdmmc
)
