#include "matriz_led.h"

#include "config.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"

#define TOTAL_LEDS 25

static PIO pio = pio0;
static uint maquina;
static uint32_t pixels[TOTAL_LEDS];  // Cor no formato GRB

// Converte coordenada (coluna x, linha y; y = 0 no topo) para o índice do LED.
// A matriz da BitDogLab é ligada em zigue-zague a partir do canto inferior direito.
static int indice(int x, int y) {
    if (y % 2 == 0) {
        return 24 - (y * 5 + x);
    }
    return 24 - (y * 5 + (4 - x));
}

static uint32_t cor(uint8_t r, uint8_t g, uint8_t b) {
    r = (uint8_t)((r * BRILHO_MATRIZ) / 255);
    g = (uint8_t)((g * BRILHO_MATRIZ) / 255);
    b = (uint8_t)((b * BRILHO_MATRIZ) / 255);
    return ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
}

void matriz_iniciar(void) {
    uint offset = pio_add_program(pio, &ws2812_program);
    maquina = pio_claim_unused_sm(pio, true);
    ws2812_program_init(pio, maquina, offset, PINO_MATRIZ, 800000.0f);
    matriz_preencher(0, 0, 0);
    matriz_enviar();
}

void matriz_preencher(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t c = cor(r, g, b);
    for (int i = 0; i < TOTAL_LEDS; i++) pixels[i] = c;
}

void matriz_grafico(const float historico_db[5], float escala_maxima_db,
                    float limite_atencao_db, float limite_alto_db) {
    const float passo = escala_maxima_db / 5.0f;
    matriz_preencher(0, 0, 0);
    for (int x = 0; x < 5; x++) {
        float proporcao = historico_db[x] / escala_maxima_db;
        int altura = (int)(proporcao * 5.0f + 0.5f);
        if (altura > 5) altura = 5;
        if (historico_db[x] > 0.5f && altura == 0) altura = 1;

        for (int h = 0; h < altura; h++) {
            int y = 4 - h;  // Desenha de baixo para cima
            float topo_da_linha = (h + 1) * passo;
            uint32_t c;
            if (topo_da_linha > limite_alto_db) c = cor(255, 0, 0);           // Vermelho
            else if (topo_da_linha > limite_atencao_db) c = cor(255, 180, 0);  // Amarelo
            else c = cor(0, 255, 0);                                           // Verde
            pixels[indice(x, y)] = c;
        }
    }
}

void matriz_enviar(void) {
    for (int i = 0; i < TOTAL_LEDS; i++) {
        pio_sm_put_blocking(pio, maquina, pixels[i] << 8u);
    }
}
