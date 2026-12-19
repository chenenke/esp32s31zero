cmake_minimum_required(VERSION 3.16)

# ESP32-S31-Zero + 1.69" ST7789V3 240x280 SPI TFT
# 需要 ESP-IDF v6.1.x（esp32s31 为 preview 目标）
# 构建: idf.py --preview set-target esp32s31 && idf.py build

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32s31zero_st7789)