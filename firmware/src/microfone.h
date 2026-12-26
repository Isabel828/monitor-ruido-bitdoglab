#ifndef MICROFONE_H
#define MICROFONE_H

#include <stdint.h>

void microfone_iniciar(uint32_t taxa_amostragem_hz);

// Lê "quantidade" amostras consecutivas na taxa configurada.
void microfone_ler(uint16_t *amostras, uint32_t quantidade);

#endif
