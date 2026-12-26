#ifndef BUZZER_H
#define BUZZER_H

#include <stdbool.h>
#include <stdint.h>

void buzzer_iniciar(uint32_t frequencia_hz);
void buzzer_ligar(bool ligado);

#endif
