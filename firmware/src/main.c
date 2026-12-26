// Monitor de Ruído para Ambientes de Estudo - BitDogLab (Raspberry Pi Pico W)
//
// Mede o nível sonoro pelo microfone, mostra o resultado na matriz de LEDs,
// no display OLED e no LED RGB, aciona um alarme quando o ruído fica alto
// por tempo contínuo e envia os dados pela USB para o painel no computador.
//
// Botão A: recalibra o silêncio de referência.
// Botão B: liga ou desliga o alarme sonoro.

#include <stdio.h>

#include "buzzer.h"
#include "config.h"
#include "display_oled.h"
#include "matriz_led.h"
#include "microfone.h"
#include "nivel_sonoro.h"
#include "pico/stdlib.h"

#define AMOSTRAS_POR_JANELA (TAXA_AMOSTRAGEM_HZ * JANELA_MS / 1000)

static uint16_t amostras[AMOSTRAS_POR_JANELA];
static monitor_t monitor;
static float historico[5] = {0};

static volatile bool pedido_calibracao = false;
static volatile bool alarme_mudo = false;
static volatile uint32_t ultimo_clique_ms = 0;

// ---------- Botões ----------
static void ao_pressionar_botao(uint gpio, uint32_t eventos) {
    (void)eventos;
    uint32_t agora = to_ms_since_boot(get_absolute_time());
    if (agora - ultimo_clique_ms < 250) return;  // Filtro de repique (debounce)
    ultimo_clique_ms = agora;

    if (gpio == PINO_BOTAO_A) pedido_calibracao = true;
    if (gpio == PINO_BOTAO_B) alarme_mudo = !alarme_mudo;
}

static void iniciar_botao(uint pino) {
    gpio_init(pino);
    gpio_set_dir(pino, GPIO_IN);
    gpio_pull_up(pino);
}

// ---------- LED RGB ----------
static void iniciar_led_rgb(void) {
    const uint pinos[3] = {PINO_LED_VERMELHO, PINO_LED_VERDE, PINO_LED_AZUL};
    for (int i = 0; i < 3; i++) {
        gpio_init(pinos[i]);
        gpio_set_dir(pinos[i], GPIO_OUT);
        gpio_put(pinos[i], 0);
    }
}

static void led_rgb(bool r, bool g, bool b) {
    gpio_put(PINO_LED_VERMELHO, r);
    gpio_put(PINO_LED_VERDE, g);
    gpio_put(PINO_LED_AZUL, b);
}

static void led_por_estado(estado_ruido_t estado) {
    if (estado == ESTADO_ALTO) led_rgb(1, 0, 0);
    else if (estado == ESTADO_ATENCAO) led_rgb(1, 1, 0);
    else led_rgb(0, 1, 0);
}

// ---------- Medição ----------
static float medir_janela(void) {
    microfone_ler(amostras, AMOSTRAS_POR_JANELA);
    return calcular_rms(amostras, AMOSTRAS_POR_JANELA);
}

static void calibrar(void) {
    buzzer_ligar(false);
    led_rgb(0, 0, 1);
    matriz_preencher(0, 0, 255);
    matriz_enviar();

    oled_limpar();
    oled_texto(0, 0, "CALIBRANDO", 2);
    oled_texto(0, 28, "Fique em silencio", 1);
    oled_texto(0, 40, "por 3 segundos...", 1);
    oled_texto(0, 56, "Firmware v1.1", 1);
    oled_atualizar();

    const int janelas = TEMPO_CALIBRACAO_MS / JANELA_MS;
    float soma = 0.0f;
    for (int i = 0; i < janelas; i++) soma += medir_janela();
    float referencia = soma / janelas;

    monitor_definir_referencia(&monitor, referencia);
    for (int i = 0; i < 5; i++) historico[i] = 0.0f;
    printf("EVENTO;CALIBRACAO;%.2f\n", referencia);
}

// ---------- Exibição ----------
static void atualizar_display(void) {
    char linha[24];
    oled_limpar();
    oled_texto(0, 0, "MONITOR DE RUIDO", 1);

    snprintf(linha, sizeof(linha), "+%.0f dB", monitor.nivel_db);
    oled_texto(0, 12, linha, 2);
    oled_barra(0, 30, 128, 8, monitor.nivel_db / ESCALA_MAXIMA_DB);

    snprintf(linha, sizeof(linha), "Estado: %s", nome_estado(monitor.estado));
    oled_texto(0, 42, linha, 1);
    snprintf(linha, sizeof(linha), "Alertas:%lu Som:%s",
             (unsigned long)monitor.total_alertas, alarme_mudo ? "OFF" : "ON");
    oled_texto(0, 54, linha, 1);
    oled_atualizar();
}

int main(void) {
    stdio_init_all();
    sleep_ms(1500);

    iniciar_led_rgb();
    iniciar_botao(PINO_BOTAO_A);
    iniciar_botao(PINO_BOTAO_B);
    gpio_set_irq_enabled_with_callback(PINO_BOTAO_A, GPIO_IRQ_EDGE_FALL, true, &ao_pressionar_botao);
    gpio_set_irq_enabled(PINO_BOTAO_B, GPIO_IRQ_EDGE_FALL, true);

    microfone_iniciar(TAXA_AMOSTRAGEM_HZ);
    matriz_iniciar();
    oled_iniciar();
    buzzer_iniciar(2000);

    monitor_iniciar(&monitor, LIMITE_ATENCAO_DB, LIMITE_ALTO_DB, SUAVIZACAO, TEMPO_PARA_ALERTA_MS);

    printf("# Monitor de Ruido BitDogLab v1.1\n");
    printf("# DADOS;tempo_ms;nivel_db;pico_db;estado;alerta;alarme_mudo;total_alertas\n");
    calibrar();

    uint32_t proximo_envio = to_ms_since_boot(get_absolute_time()) + INTERVALO_ENVIO_MS;
    bool fase_alarme = false;

    while (true) {
        if (pedido_calibracao) {
            pedido_calibracao = false;
            calibrar();
        }

        float rms = medir_janela();
        if (monitor_atualizar(&monitor, rms, JANELA_MS)) {
            printf("EVENTO;ALERTA;%lu\n", (unsigned long)monitor.total_alertas);
        }

        // Alarme intermitente: liga e desliga a cada janela de 100 ms.
        if (monitor.alerta) {
            fase_alarme = !fase_alarme;
            buzzer_ligar(fase_alarme && !alarme_mudo);
            if (fase_alarme) led_rgb(1, 0, 0);
            else led_rgb(0, 0, 0);
        } else {
            buzzer_ligar(false);
            led_por_estado(monitor.estado);
        }

        uint32_t agora = to_ms_since_boot(get_absolute_time());
        if ((int32_t)(agora - proximo_envio) >= 0) {
            proximo_envio += INTERVALO_ENVIO_MS;

            for (int i = 0; i < 4; i++) historico[i] = historico[i + 1];
            historico[4] = monitor.nivel_db;
            matriz_grafico(historico, ESCALA_MAXIMA_DB, LIMITE_ATENCAO_DB, LIMITE_ALTO_DB);
            matriz_enviar();
            atualizar_display();

            printf("DADOS;%lu;%.1f;%.1f;%s;%d;%d;%lu\n",
                   (unsigned long)agora, monitor.nivel_db, monitor.pico_db,
                   nome_estado(monitor.estado), monitor.alerta ? 1 : 0,
                   alarme_mudo ? 1 : 0, (unsigned long)monitor.total_alertas);
            monitor_reiniciar_pico(&monitor);
        }
    }
}
