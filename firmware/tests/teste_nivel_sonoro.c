// Testes da lógica de medição, executados no computador (sem a placa).
// Compilar: gcc -Wall -I../src teste_nivel_sonoro.c ../src/nivel_sonoro.c -lm -o teste && ./teste
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "nivel_sonoro.h"

static int falhas = 0, total = 0;

#define VERIFICA(cond, desc) do { total++; if (cond) printf("ok   - %s\n", desc); \
    else { falhas++; printf("FALHA - %s\n", desc); } } while (0)

static int perto(float a, float b, float tol) { return fabsf(a - b) <= tol; }

int main(void) {
    // RMS de um sinal constante é zero (o nível contínuo do microfone é removido).
    uint16_t constante[100];
    for (int i = 0; i < 100; i++) constante[i] = 2048;
    VERIFICA(perto(calcular_rms(constante, 100), 0.0f, 0.001f), "sinal constante tem RMS zero");

    // Onda quadrada de amplitude 100 em torno de 2048 tem RMS 100.
    uint16_t quadrada[100];
    for (int i = 0; i < 100; i++) quadrada[i] = (i % 2) ? 2148 : 1948;
    VERIFICA(perto(calcular_rms(quadrada, 100), 100.0f, 0.01f), "onda quadrada de amplitude 100 tem RMS 100");

    // Senoide de amplitude A tem RMS A / raiz(2).
    uint16_t seno[800];
    for (int i = 0; i < 800; i++) seno[i] = (uint16_t)lroundf(2048.0f + 500.0f * sinf(2.0f * 3.14159265f * i / 80.0f));
    VERIFICA(perto(calcular_rms(seno, 800), 500.0f / sqrtf(2.0f), 1.0f), "senoide de amplitude 500 tem RMS de cerca de 353,6");

    VERIFICA(calcular_rms(seno, 0) == 0.0f, "janela vazia retorna zero");

    // Conversão para dB: dobrar a amplitude soma cerca de 6 dB; 10 vezes soma 20 dB.
    VERIFICA(perto(rms_para_db(20.0f, 10.0f), 6.02f, 0.01f), "dobrar o RMS soma 6 dB");
    VERIFICA(perto(rms_para_db(100.0f, 10.0f), 20.0f, 0.01f), "RMS 10 vezes maior soma 20 dB");
    VERIFICA(rms_para_db(5.0f, 10.0f) == 0.0f, "abaixo da referência não gera valor negativo");

    // Classificação.
    VERIFICA(classificar(5.0f, 10.0f, 20.0f) == ESTADO_OK, "5 dB é OK");
    VERIFICA(classificar(10.0f, 10.0f, 20.0f) == ESTADO_ATENCAO, "10 dB é ATENCAO (limite inclusivo)");
    VERIFICA(classificar(25.0f, 10.0f, 20.0f) == ESTADO_ALTO, "25 dB é ALTO");

    // Alerta só depois de 3 s contínuos de ruído alto.
    monitor_t m;
    monitor_iniciar(&m, 10.0f, 20.0f, 1.0f, 3000);  // suavização 1: sem média móvel
    monitor_definir_referencia(&m, 10.0f);
    int alertas_iniciados = 0;
    for (int i = 0; i < 29; i++) alertas_iniciados += monitor_atualizar(&m, 200.0f, 100);  // +26 dB por 2,9 s
    VERIFICA(!m.alerta && alertas_iniciados == 0, "sem alerta antes de 3 s de ruído alto");
    alertas_iniciados += monitor_atualizar(&m, 200.0f, 100);
    VERIFICA(m.alerta && alertas_iniciados == 1 && m.total_alertas == 1, "alerta dispara ao completar 3 s");
    for (int i = 0; i < 20; i++) alertas_iniciados += monitor_atualizar(&m, 200.0f, 100);
    VERIFICA(alertas_iniciados == 1, "ruído contínuo não conta o mesmo alerta duas vezes");

    // Voltar ao silêncio encerra o alerta e zera a contagem de tempo.
    monitor_atualizar(&m, 10.0f, 100);
    VERIFICA(!m.alerta && m.tempo_alto_ms == 0 && m.estado == ESTADO_OK, "silêncio encerra o alerta");

    // Ruído alto intermitente (picos curtos) não gera alerta.
    monitor_definir_referencia(&m, 10.0f);
    for (int ciclo = 0; ciclo < 10; ciclo++) {
        for (int i = 0; i < 20; i++) monitor_atualizar(&m, 200.0f, 100);  // 2 s alto
        monitor_atualizar(&m, 10.0f, 100);                                  // pausa
    }
    VERIFICA(m.total_alertas == 1, "picos curtos de ruído não disparam novos alertas");

    // Média móvel suaviza um pico isolado.
    monitor_iniciar(&m, 10.0f, 20.0f, 0.3f, 3000);
    monitor_definir_referencia(&m, 10.0f);
    monitor_atualizar(&m, 100.0f, 100);  // um único estalo de +20 dB
    VERIFICA(perto(m.nivel_db, 6.0f, 0.01f) && m.estado == ESTADO_OK, "um estalo isolado é suavizado e não muda o estado");
    VERIFICA(perto(m.pico_db, 6.0f, 0.01f), "pico registra o maior nível suavizado");

    printf("\n%d testes, %d aprovados, %d falhas\n", total, total - falhas, falhas);
    return falhas ? EXIT_FAILURE : EXIT_SUCCESS;
}
