#ifndef NIVEL_SONORO_H
#define NIVEL_SONORO_H

// Lógica de medição independente do hardware (testável no computador).

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ESTADO_OK = 0,
    ESTADO_ATENCAO = 1,
    ESTADO_ALTO = 2
} estado_ruido_t;

typedef struct {
    float referencia_rms;     // RMS do silêncio de referência (contagens do ADC)
    float nivel_db;           // Nível suavizado, em dB acima da referência
    float pico_db;            // Maior nível desde o último envio
    float limite_atencao_db;
    float limite_alto_db;
    float suavizacao;
    uint32_t tempo_alto_ms;   // Há quanto tempo o ruído está alto sem interrupção
    uint32_t tempo_para_alerta_ms;
    bool alerta;              // Ruído alto contínuo por tempo suficiente
    uint32_t total_alertas;
    estado_ruido_t estado;
} monitor_t;

// Valor eficaz (RMS) das amostras, removendo o nível contínuo do microfone.
float calcular_rms(const uint16_t *amostras, uint32_t quantidade);

// Diferença em dB entre um RMS medido e o RMS de referência (nunca negativa).
float rms_para_db(float rms, float referencia_rms);

estado_ruido_t classificar(float nivel_db, float limite_atencao_db, float limite_alto_db);

void monitor_iniciar(monitor_t *m, float limite_atencao_db, float limite_alto_db,
                     float suavizacao, uint32_t tempo_para_alerta_ms);

void monitor_definir_referencia(monitor_t *m, float referencia_rms);

// Processa uma janela de medição. Retorna true se um novo alerta começou.
bool monitor_atualizar(monitor_t *m, float rms, uint32_t duracao_janela_ms);

// Zera o pico após cada envio de dados.
void monitor_reiniciar_pico(monitor_t *m);

const char *nome_estado(estado_ruido_t estado);

#endif
