#ifndef DISPLAY_OLED_H
#define DISPLAY_OLED_H

#include <stdint.h>

void oled_iniciar(void);
void oled_limpar(void);

// Escreve texto ASCII na posição (x, y) em pixels; escala 1 = 6x8 pixels por caractere.
void oled_texto(int x, int y, const char *texto, int escala);

// Barra horizontal preenchida de acordo com a proporção (0 a 1).
void oled_barra(int x, int y, int largura, int altura, float proporcao);

void oled_atualizar(void);

#endif
