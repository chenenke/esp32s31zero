/**
 * ESP32-S31-Zero + 1.69" ST7789V3 (240x280) 点屏 Demo
 *
 * 接线（屏 8 针 → 开发板邮票孔）：
 *   GND → GND      VCC → 5V（模块板载 XC6206 稳压到 3.3V）
 *   SCL → GPIO4    SDA → GPIO5
 *   RES → GPIO2    DC  → GPIO3
 *   CS  → GPIO1    BLK → GPIO6（高电平点亮）
 *
 * 注意：不要占用 GPIO33/34（USB Serial/JTAG）、GPIO36（Flash 电压 strapping）。
 * GPIO0 是 boot strapping 脚：屏模块 BLK 经 SS8050 be 结钳位到 ~0.7V（低），
 * 接在 GPIO0 上会导致每次复位都进 download 模式，故背光改用 GPIO6。
 */
#include <stdio.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "esp_timer.h"

#include "st7789.h"

static const char *TAG = "demo";

#define PIN_SCL 4
#define PIN_SDA 5
#define PIN_RST 2
#define PIN_DC  3
#define PIN_CS  1
#define PIN_BL  6

static void draw_test_pattern(void)
{
    uint16_t w = st7789_width(), h = st7789_height();

    st7789_fill_screen(ST7789_BLACK);

    /* 顶部 8 色彩条 */
    const uint16_t bars[8] = {
        ST7789_WHITE, ST7789_YELLOW, ST7789_CYAN, ST7789_GREEN,
        ST7789_MAGENTA, ST7789_RED, ST7789_BLUE, ST7789_GRAY,
    };
    uint16_t bw = w / 8;
    for (int i = 0; i < 8; i++) {
        st7789_fill_rect(i * bw, 0, bw, 30, bars[i]);
    }

    /* 标题 */
    st7789_draw_string(8, 42, "ESP32-S31-Zero", ST7789_WHITE, ST7789_BLACK, 16);
    st7789_draw_string(8, 62, "ST7789V3 240x280", ST7789_GREEN, ST7789_BLACK, 16);
    st7789_draw_string(8, 84, "SPI40MHz RGB565 OK", ST7789_CYAN, ST7789_BLACK, 12);

    /* 几何图形 */
    st7789_draw_rect(8, 104, 100, 60, ST7789_YELLOW);
    st7789_draw_circle(58, 134, 24, ST7789_RED);
    st7789_draw_line(8, 104, 108, 164, ST7789_BLUE);
    st7789_draw_line(108, 104, 8, 164, ST7789_BLUE);

    /* 边框：验证 GRAM 偏移是否正确（四边都必须完整可见） */
    st7789_draw_rect(0, 0, w, h, ST7789_WHITE);
}

void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    ESP_LOGI(TAG, "chip model=%d cores=%d revision=%d", chip.model, chip.cores, chip.revision);

    st7789_config_t cfg = {
        .host = SPI2_HOST,
        .pin_sclk = PIN_SCL,
        .pin_mosi = PIN_SDA,
        .pin_cs = PIN_CS,
        .pin_dc = PIN_DC,
        .pin_rst = PIN_RST,
        .pin_bl = PIN_BL,
        .clock_hz = 40 * 1000 * 1000,   /* 接线修复后恢复全速（与 S3 参考工程同 40MHz） */
    };
    ESP_ERROR_CHECK(st7789_init(&cfg));

    /* 1) 纯色轮播：验证背光、反显、RGB 顺序 */
    const uint16_t colors[5] = {
        ST7789_WHITE, ST7789_BLACK, ST7789_RED, ST7789_GREEN, ST7789_BLUE,
    };
    for (int i = 0; i < 5; i++) {
        st7789_fill_screen(colors[i]);
        vTaskDelay(pdMS_TO_TICKS(400));
    }

    /* 2) 整屏填充测速 */
    int64_t t0 = esp_timer_get_time();
    const int N = 20;
    for (int i = 0; i < N; i++) {
        st7789_fill_screen(i & 1 ? ST7789_BLACK : ST7789_BLUE);
    }
    int64_t us = (esp_timer_get_time() - t0) / N;
    ESP_LOGI(TAG, "full fill: %" PRId64 " us/frame (~%" PRId64 " fps)", us, 1000000 / us);

    /* 3) 四个方向旋转：验证 MADCTL 与偏移 */
    for (uint8_t rot = 0; rot < 4; rot++) {
        st7789_set_rotation(rot);
        draw_test_pattern();
        char buf[24];
        snprintf(buf, sizeof(buf), "rotation %d", rot);
        st7789_draw_string(8, 180, buf, ST7789_YELLOW, ST7789_BLACK, 16);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    /* 4) 常驻画面 + 计数器 */
    st7789_set_rotation(0);
    draw_test_pattern();
    st7789_draw_string(8, 180, "counter:", ST7789_WHITE, ST7789_BLACK, 16);
    uint32_t cnt = 0;
    while (1) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%08" PRIu32, cnt++);
        st7789_draw_string(8, 200, buf, ST7789_ORANGE, ST7789_BLACK, 16);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}