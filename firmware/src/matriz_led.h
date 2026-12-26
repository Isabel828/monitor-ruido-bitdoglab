#ifndef MATRIZ_LED_H
#define MATRIZ_LED_H

#include <stdint.h>

void matriz_iniciar(void);

// Acende todos os LEDs com a mesma cor.
void matriz_preencher(uint8_t r, uint8_t g, uint8_t b);

// Gráfico de barras: cada coluna é uma medição (a mais recente à direita).
// Cada linha vale escala_maxima_db / 5 e tem a cor da faixa que representa:
// verde abaixo do limite de atenção, amarelo até o limite alto e vermelho acima.
void matriz_grafico(const float historico_db[5], float escala_maxima_db,
                    float limite_atencao_db, float limite_alto_db);

void matriz_enviar(void);

#endif
