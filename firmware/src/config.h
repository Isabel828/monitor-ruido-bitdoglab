#ifndef CONFIG_H
#define CONFIG_H

// ===== Pinagem da BitDogLab =====
#define PINO_MICROFONE      28   // ADC 2
#define CANAL_ADC_MICROFONE 2
#define PINO_MATRIZ         7    // Matriz 5x5 de LEDs WS2812
#define PINO_BUZZER         21   // Buzzer A
#define PINO_BOTAO_A        5    // Calibrar silêncio de referência
#define PINO_BOTAO_B        6    // Ligar/desligar o alarme sonoro
#define PINO_LED_VERMELHO   13
#define PINO_LED_VERDE      11
#define PINO_LED_AZUL       12
#define PINO_I2C_SDA        14
#define PINO_I2C_SCL        15
#define ENDERECO_OLED       0x3C

// ===== Medição =====
#define TAXA_AMOSTRAGEM_HZ  8000  // Amostras por segundo do microfone
#define JANELA_MS           100   // Duração de cada medição
#define SUAVIZACAO          0.30f // Peso da medição nova na média móvel (0 a 1)
#define TEMPO_CALIBRACAO_MS 3000  // Calibração automática ao ligar

// ===== Limites (dB acima do silêncio de referência) =====
#define LIMITE_ATENCAO_DB   10.0f // A partir daqui: atenção (amarelo)
#define LIMITE_ALTO_DB      20.0f // A partir daqui: ruído alto (vermelho)
#define ESCALA_MAXIMA_DB    30.0f // Valor que acende a coluna inteira da matriz
#define TEMPO_PARA_ALERTA_MS 3000 // Ruído alto contínuo necessário para alarmar

// ===== Saída =====
#define INTERVALO_ENVIO_MS  500   // Envio de dados pela USB e avanço do gráfico
#define BRILHO_MATRIZ       24    // 0 a 255

#endif
