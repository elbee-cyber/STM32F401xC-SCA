#pragma GCC optimize("O0")

#include "stm32f4xx_hal.h"

#define TRIGGER_PIN PB0

HardwareSerial Serial1(PA10, PA9);

static const char SECRET[] = "testpass";
static const size_t SECRETLEN = sizeof(SECRET) - 1;
static char buf[40];
static size_t buf_i = 0;

static void enable_hse(void) {
    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState       = RCC_HSE_ON;
    osc.PLL.PLLState   = RCC_PLL_NONE;
    HAL_RCC_OscConfig(&osc);
}

static void enable_mco1_out(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = GPIO_PIN_8;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF0_MCO;
    HAL_GPIO_Init(GPIOA, &gpio);
    HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
}

static bool check_password(const char *guess, size_t len) {
    if (len != SECRETLEN) return false;
    for (size_t j = 0; j < SECRETLEN; j++) {
        if (guess[j] != SECRET[j]) return false;
    }
    return true;
}

void setup() {
    enable_hse();
    enable_mco1_out();
    pinMode(TRIGGER_PIN, OUTPUT);
    digitalWrite(TRIGGER_PIN, LOW);
    Serial1.begin(115200);
    Serial1.println("READY");
}

void loop() {
    while (Serial1.available()) {
        char c = (char)Serial1.read();
        if (c == '\r') continue;
        if (c == '\n') {
            buf[buf_i] = '\0';

            digitalWrite(TRIGGER_PIN, HIGH);
            volatile bool ok = check_password(buf, buf_i);
            digitalWrite(TRIGGER_PIN, LOW);

            Serial1.println(ok ? "OK" : "FAIL");
            buf_i = 0;
        } else {
            if (buf_i < sizeof(buf) - 1) {
                buf[buf_i++] = c;
            }
        }
    }
}
