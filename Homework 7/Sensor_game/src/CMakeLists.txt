# This file was automatically generated for projects
# without default 'CMakeLists.txt' file.

FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)

idf_component_register(
    SRCS
        "main.cpp"
        "hardware.cpp"
        "sprites.cpp"
        "display.cpp"
        "gamelogic.cpp"
        "eatinggame.cpp"
        "buzzer.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        esp_driver_gpio
        esp_driver_i2c
        esp_driver_ledc
        esp_adc
        esp_timer
        esp_rom
        freertos
        log
        nvs_flash
)