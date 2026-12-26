#include "buzzer.h"

#include "config.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"

static uint fatia;
static uint16_t topo;

void buzzer_iniciar(uint32_t frequencia_hz) {
    gpio_set_function(PINO_BUZZER, GPIO_FUNC_PWM);
    fatia = pwm_gpio_to_slice_num(PINO_BUZZER);

    // Com divisor 64: 125 MHz / 64 / frequência = contagem de um período.
    float divisor = 64.0f;
    topo = (uint16_t)(clock_get_hz(clk_sys) / divisor / frequencia_hz) - 1;

    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv(&cfg, divisor);
    pwm_config_set_wrap(&cfg, topo);
    pwm_init(fatia, &cfg, true);
    pwm_set_gpio_level(PINO_BUZZER, 0);
}

void buzzer_ligar(bool ligado) {
    pwm_set_gpio_level(PINO_BUZZER, ligado ? topo / 2 : 0);
}
