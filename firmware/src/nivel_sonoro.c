#include "nivel_sonoro.h"

#include <math.h>

#define RMS_MINIMO 0.5f  // Evita logaritmo de zero em silêncio absoluto

float calcular_rms(const uint16_t *amostras, uint32_t quantidade) {
    if (quantidade == 0) {
        return 0.0f;
    }
    double soma = 0.0;
    for (uint32_t i = 0; i < quantidade; i++) {
        soma += amostras[i];
    }
    double media = soma / quantidade;

    double soma_quadrados = 0.0;
    for (uint32_t i = 0; i < quantidade; i++) {
        double desvio = amostras[i] - media;
        soma_quadrados += desvio * desvio;
    }
    return (float)sqrt(soma_quadrados / quantidade);
}

float rms_para_db(float rms, float referencia_rms) {
    if (rms < RMS_MINIMO) rms = RMS_MINIMO;
    if (referencia_rms < RMS_MINIMO) referencia_rms = RMS_MINIMO;
    float db = 20.0f * log10f(rms / referencia_rms);
    return db > 0.0f ? db : 0.0f;
}

estado_ruido_t classificar(float nivel_db, float limite_atencao_db, float limite_alto_db) {
    if (nivel_db >= limite_alto_db) return ESTADO_ALTO;
    if (nivel_db >= limite_atencao_db) return ESTADO_ATENCAO;
    return ESTADO_OK;
}

void monitor_iniciar(monitor_t *m, float limite_atencao_db, float limite_alto_db,
                     float suavizacao, uint32_t tempo_para_alerta_ms) {
    m->referencia_rms = RMS_MINIMO;
    m->nivel_db = 0.0f;
    m->pico_db = 0.0f;
    m->limite_atencao_db = limite_atencao_db;
    m->limite_alto_db = limite_alto_db;
    m->suavizacao = suavizacao;
    m->tempo_alto_ms = 0;
    m->tempo_para_alerta_ms = tempo_para_alerta_ms;
    m->alerta = false;
    m->total_alertas = 0;
    m->estado = ESTADO_OK;
}

void monitor_definir_referencia(monitor_t *m, float referencia_rms) {
    m->referencia_rms = referencia_rms < RMS_MINIMO ? RMS_MINIMO : referencia_rms;
    m->nivel_db = 0.0f;
    m->pico_db = 0.0f;
    m->tempo_alto_ms = 0;
    m->alerta = false;
    m->estado = ESTADO_OK;
}

bool monitor_atualizar(monitor_t *m, float rms, uint32_t duracao_janela_ms) {
    float db = rms_para_db(rms, m->referencia_rms);
    m->nivel_db = m->suavizacao * db + (1.0f - m->suavizacao) * m->nivel_db;
    if (m->nivel_db > m->pico_db) m->pico_db = m->nivel_db;

    m->estado = classificar(m->nivel_db, m->limite_atencao_db, m->limite_alto_db);

    bool novo_alerta = false;
    if (m->estado == ESTADO_ALTO) {
        m->tempo_alto_ms += duracao_janela_ms;
        if (!m->alerta && m->tempo_alto_ms >= m->tempo_para_alerta_ms) {
            m->alerta = true;
            m->total_alertas++;
            novo_alerta = true;
        }
    } else {
        m->tempo_alto_ms = 0;
        m->alerta = false;
    }
    return novo_alerta;
}

void monitor_reiniciar_pico(monitor_t *m) {
    m->pico_db = m->nivel_db;
}

const char *nome_estado(estado_ruido_t estado) {
    switch (estado) {
        case ESTADO_ATENCAO: return "ATENCAO";
        case ESTADO_ALTO: return "ALTO";
        default: return "OK";
    }
}
