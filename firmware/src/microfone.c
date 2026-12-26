#include "microfone.h"

#include "config.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"

void microfone_iniciar(uint32_t taxa_amostragem_hz) {
    adc_init();
    adc_gpio_init(PINO_MICROFONE);
    adc_select_input(CANAL_ADC_MICROFONE);

    // FIFO do ADC: amostras de 12 bits, sem DMA, uma amostra por requisição.
    adc_fifo_setup(true, false, 1, false, false);

    // O ADC trabalha a 48 MHz; o divisor define a taxa de amostragem.
    float divisor = 48000000.0f / (float)taxa_amostragem_hz - 1.0f;
    adc_set_clkdiv(divisor);
}

void microfone_ler(uint16_t *amostras, uint32_t quantidade) {
    adc_fifo_drain();
    adc_run(true);
    for (uint32_t i = 0; i < quantidade; i++) {
        amostras[i] = adc_fifo_get_blocking();
    }
    adc_run(false);
    adc_fifo_drain();
}
