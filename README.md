## Monitor de Ruído para Ambientes de Estudo

**Medição do nível sonoro com BitDogLab, alertas em tempo real e painel de dados**

`C` · `Raspberry Pi Pico W (BitDogLab)` · `Pico SDK 2.1` · `Python 3.10+` · `Streamlit` · `pandas` · `23 testes automatizados aprovados`

[Instalação](#instalação-e-execução) · [Funcionamento](#funcionamento) · [Painel](#painel-de-dados) · [Protocolo](#protocolo-de-comunicação) · [Testes](#testes-automatizados)

<table>
  <tr>
    <th align="center">Alerta de ruído alto</th>
    <th align="center">Calibração</th>
    <th align="center">Ambiente adequado</th>
  </tr>
  <tr>
    <td><img src="docs/alerta.gif" alt="Placa disparando o alerta e voltando ao normal" width="260" height="260"></td>
    <td><img src="docs/foto_calibrando.jpg" alt="Matriz azul durante a calibração" width="260" height="260"></td>
    <td><img src="docs/foto_estado_ok.jpg" alt="LED verde e display com estado OK" width="260" height="260"></td>
  </tr>
</table>

*Funcionamento real na BitDogLab. Vídeos completos: [alerta](docs/video_alerta.mp4) · [teste com o painel](docs/video_teste.mp4).*

Sistema embarcado que mede continuamente o nível sonoro de uma sala com o microfone da placa BitDogLab. A placa mostra o nível na matriz de LEDs, no display OLED e no LED RGB e aciona um alarme quando o ruído permanece alto por mais de 3 segundos. As medições são enviadas pela USB para um painel em Python, que gera gráficos, o percentual de tempo em cada situação e um diagnóstico do período.

O processamento do sinal é feito na própria placa: amostragem a 8 kHz, cálculo do valor eficaz (RMS), conversão para decibéis em relação ao silêncio calibrado e média móvel para ignorar estalos isolados.

**Projeto autoral · Isabel Conceição Sousa**

### Sumário

- [Descrição do problema](#descrição-do-problema)
- [Como o projeto resolve](#como-o-projeto-resolve)
- [Objetivo do sistema](#objetivo-do-sistema)
- [Tecnologias](#tecnologias)
- [Hardware e pinagem](#hardware-e-pinagem)
- [Arquitetura](#arquitetura)
- [Estrutura de pastas](#estrutura-de-pastas)
- [Instalação e execução](#instalação-e-execução)
- [Funcionamento](#funcionamento)
- [Processamento do sinal](#processamento-do-sinal)
- [Regras de alerta](#regras-de-alerta)
- [Protocolo de comunicação](#protocolo-de-comunicação)
- [Painel de dados](#painel-de-dados)
- [Validação na placa](#validação-na-placa)
- [Configuração](#configuração)
- [Decisões de projeto](#decisões-de-projeto)
- [Testes automatizados](#testes-automatizados)
- [Limitações e próximos passos](#limitações-e-próximos-passos)
- [Privacidade](#privacidade)

### Descrição do problema

O ruído excessivo em salas de aula, bibliotecas e salas de estudo prejudica a concentração, a compreensão da fala e o aprendizado, além de aumentar o esforço vocal de professores. O problema costuma passar despercebido: quem está no ambiente se acostuma ao barulho e ninguém sabe dizer em que momentos ele passou do limite nem por quanto tempo.

### Como o projeto resolve

| Problema | Solução |
|---|---|
| Ninguém percebe quando o barulho passa do limite | A matriz de LEDs e o LED RGB mostram o nível para todos na sala, em verde, amarelo ou vermelho |
| Alarmes falsos com barulhos curtos, como uma porta batendo | Média móvel e alerta somente após 3 segundos contínuos de ruído alto |
| Cada sala tem um nível de ruído de fundo diferente | Calibração automática do silêncio de referência ao ligar e pelo botão A |
| Não há registro de quando e por quanto tempo houve barulho | Medições enviadas ao computador e gravadas em CSV |
| Falta informação para tomar decisões | Painel com gráfico, tempo em cada situação, minuto mais barulhento e total de alertas |
| Preocupação com privacidade ao usar microfone | Apenas a intensidade do som é calculada; nenhum áudio é gravado |

### Objetivo do sistema

- medir o nível sonoro do ambiente de forma contínua;
- mostrar a situação de forma visual e imediata para todos na sala (verde, amarelo ou vermelho);
- alertar quando o ruído alto é contínuo, sem disparar por barulhos curtos, como uma porta batendo;
- registrar as medições para análise posterior;
- gerar indicadores que ajudem a identificar os momentos mais barulhentos e avaliar mudanças de comportamento ou de organização do espaço.

### Tecnologias

| Camada | Tecnologia | Uso |
|---|---|---|
| Firmware | C (C11) e Raspberry Pi Pico SDK 2.1 | Programa da placa |
| Firmware | ADC com FIFO | Amostragem do microfone a 8 kHz |
| Firmware | PIO | Controle da matriz de LEDs WS2812 |
| Firmware | I2C | Display OLED SSD1306 |
| Firmware | PWM | Buzzer |
| Firmware | USB CDC (serial) | Envio das medições ao computador |
| Painel | Python 3.10+, pyserial | Coleta dos dados pela USB |
| Painel | pandas | Cálculo dos indicadores |
| Painel | Streamlit e Altair | Painel interativo e gráficos |
| Qualidade | pytest, testes em C e GitHub Actions | Testes e compilação automática a cada envio |

### Hardware e pinagem

Todos os componentes já estão na placa BitDogLab; não é necessário montar circuito.

| Componente | Pino | Função no projeto |
|---|---|---|
| Microfone | GPIO 28 (ADC 2) | Captação do som |
| Matriz 5x5 WS2812 | GPIO 7 | Gráfico de barras do nível sonoro |
| Display OLED SSD1306 | SDA 14 · SCL 15 (I2C1) | Nível, estado, alertas e alarme |
| LED RGB | R 13 · G 11 · B 12 | Cor do estado; pisca em vermelho no alerta |
| Buzzer A | GPIO 21 | Alarme sonoro intermitente |
| Botão A | GPIO 5 | Recalibrar o silêncio de referência |
| Botão B | GPIO 6 | Ligar ou desligar o alarme sonoro |

### Arquitetura

<img src="docs/arquitetura.png" alt="Arquitetura do Monitor de Ruído" width="820">

### Estrutura de pastas

```
monitor-ruido-bitdoglab/
├── firmware/
│   ├── src/
│   │   ├── main.c             # Laço principal, botões, LED RGB e envio de dados
│   │   ├── nivel_sonoro.c/.h  # RMS, decibéis, média móvel, estados e alertas
│   │   ├── microfone.c/.h     # Amostragem do microfone pelo ADC
│   │   ├── matriz_led.c/.h    # Gráfico na matriz 5x5
│   │   ├── display_oled.c/.h  # Driver do SSD1306 e fonte 5x7
│   │   ├── buzzer.c/.h        # Alarme por PWM
│   │   ├── ws2812.pio         # Programa PIO dos LEDs
│   │   └── config.h           # Pinos, limites e tempos
│   ├── tests/
│   │   └── teste_nivel_sonoro.c   # Testes da lógica, executados no computador
│   ├── bin/monitor_ruido.uf2      # Firmware compilado, pronto para gravar
│   └── CMakeLists.txt
├── painel/
│   ├── coletar.py             # Lê a placa pela USB e grava CSV
│   ├── leitura.py             # Interpretação das linhas e simulador
│   ├── analise.py             # Indicadores
│   ├── app.py                 # Painel Streamlit
│   └── tests/test_painel.py
├── dados/
│   └── exemplo_aula_simulada.csv  # 10 minutos de dados simulados
├── docs/                      # Imagens do README
├── .github/workflows/ci.yml   # Integração contínua
├── iniciar.bat                # Inicia coletor e painel no Windows
└── requirements.txt
```

### Instalação e execução

**Pré-requisitos:** placa BitDogLab, cabo USB com dados e Python 3.10 ou superior.

**1. Gravar o firmware na placa**

O arquivo compilado está em `firmware/bin/monitor_ruido.uf2`.

1. Segure o botão **BOOTSEL** da placa.
2. Conecte o cabo USB ao computador e solte o botão.
3. Copie `monitor_ruido.uf2` para a unidade **RPI-RP2** que aparecer.
4. A placa reinicia, mostra **CALIBRANDO** no display e começa a medir.

Com a placa já conectada e rodando um firmware feito com o Pico SDK, também é possível gravar sem apertar o BOOTSEL, usando o picotool:

```bash
picotool reboot -f -u
picotool load -x firmware/bin/monitor_ruido.uf2
```

Para compilar a partir do código, use a extensão **Raspberry Pi Pico** do VS Code (abrindo a pasta `firmware/`) ou:

```bash
cd firmware
cmake -B build -DPICO_SDK_PATH=/caminho/para/pico-sdk
cmake --build build
```

**2. Instalar o painel**

```bash
git clone https://github.com/Isabel828/monitor-ruido-bitdoglab.git
cd monitor-ruido-bitdoglab
python -m venv venv
```

Windows: `.\venv\Scripts\Activate.ps1` · Linux/macOS: `source venv/bin/activate`

```bash
pip install -r requirements.txt
```

**3. Coletar os dados da placa**

```bash
python painel/coletar.py
```

A placa é encontrada automaticamente pela identificação USB da Raspberry Pi. Se necessário, informe a porta: `--porta COM3` (Windows) ou `--porta /dev/ttyACM0` (Linux). As medições são gravadas em `dados/medicoes_AAAAMMDD_HHMM.csv`. Pressione `Ctrl+C` para encerrar.

Sem a placa, gere dados de demonstração:

```bash
python painel/coletar.py --simular 600
```

**4. Abrir o painel**

Em outro terminal:

```bash
python -m streamlit run painel/app.py
```

No Windows, o arquivo `iniciar.bat` abre o coletor em uma janela separada e o painel no navegador com um único comando.

Acesse http://localhost:8501, escolha a coleta e ative **Atualizar automaticamente** para acompanhar ao vivo.

### Funcionamento

1. **Calibração:** ao ligar, a placa mede o ambiente por 3 segundos, com a sala em silêncio, e guarda esse valor como referência. A matriz e o LED ficam azuis durante a calibração.
2. **Medição:** a cada 100 ms, a placa lê 800 amostras do microfone e calcula o nível em dB acima da referência.
3. **Exibição:** a cada 0,5 s, a matriz desloca o gráfico para a esquerda e acrescenta a medição mais recente na coluna da direita; o display mostra o nível, uma barra, o estado, o total de alertas e se o alarme está ligado.
4. **Estado:** o LED RGB fica verde (adequado), amarelo (atenção) ou vermelho (ruído alto).
5. **Alerta:** se o ruído alto durar 3 segundos seguidos, o buzzer apita de forma intermitente e o LED pisca em vermelho até o nível baixar.
6. **Registro:** a cada 0,5 s, uma linha de dados é enviada pela USB para o coletor no computador.

| Botão | Ação |
|---|---|
| A | Recalibra o silêncio de referência (útil ao mudar de sala) |
| B | Liga ou desliga o som do alarme; o alerta visual continua |

### Processamento do sinal

| Etapa | Cálculo |
|---|---|
| Amostragem | ADC a 8.000 amostras por segundo, janelas de 100 ms (800 amostras) |
| Remoção do nível contínuo | Subtrai a média da janela, eliminando a tensão de repouso do microfone |
| Valor eficaz | RMS = raiz da média dos quadrados dos desvios |
| Decibéis relativos | dB = 20 × log10(RMS / RMS de referência), nunca negativo |
| Suavização | Média móvel exponencial: nível = 0,4 × medição + 0,6 × nível anterior |

### Regras de alerta

| Situação | Nível acima da referência | LED RGB | Matriz |
|---|---|---|---|
| Adequado (`OK`) | abaixo de 4 dB | Verde | Barras baixas em verde |
| Atenção (`ATENCAO`) | de 4 dB a menos de 10 dB | Amarelo | Barras até o amarelo |
| Ruído alto (`ALTO`) | 10 dB ou mais | Vermelho | Barras até o vermelho |
| Alerta | ruído alto contínuo por 3 s | Pisca em vermelho | Barras até o vermelho, com buzzer |

- O mesmo período de ruído contínuo conta apenas um alerta.
- Ao sair do estado de ruído alto, a contagem de tempo recomeça do zero.
- Estalos isolados são amortecidos pela média móvel e não mudam o estado.

### Protocolo de comunicação

A placa envia texto pela USB serial, uma linha por mensagem, com campos separados por `;`.

| Tipo | Formato | Exemplo |
|---|---|---|
| Dados (a cada 0,5 s) | `DADOS;tempo_ms;nivel_db;pico_db;estado;alerta;alarme_mudo;total_alertas` | `DADOS;45500;11.3;12.0;ALTO;1;0;2` |
| Calibração | `EVENTO;CALIBRACAO;rms_referencia` | `EVENTO;CALIBRACAO;3.42` |
| Novo alerta | `EVENTO;ALERTA;total_alertas` | `EVENTO;ALERTA;2` |
| Comentário | linha iniciada por `#` | `# Monitor de Ruido BitDogLab v1.1` |

O coletor ignora linhas incompletas ou corrompidas e grava somente as linhas `DADOS` válidas.

### Painel de dados

<img src="docs/painel.png" alt="Painel de dados do Monitor de Ruído" width="820">

| Indicador | Descrição |
|---|---|
| Nível atual, médio e máximo | Em dB acima da referência |
| Tempo com ruído alto | Minutos no estado `ALTO` |
| Alertas | Quantidade de períodos de ruído alto contínuo |
| Gráfico temporal | Nível ao longo do tempo com as linhas dos limites |
| Tempo em cada situação | Percentual do período em cada estado |
| Nível médio por minuto | Identifica os momentos mais barulhentos |
| Diagnóstico | Resumo em texto do período analisado |

**Exemplo com os dados simulados** (`dados/exemplo_aula_simulada.csv`, 10 minutos imitando uma aula com explicação, atividade em grupo e saída para o intervalo):

| Indicador | Resultado |
|---|---|
| Nível médio | 5,3 dB |
| Nível máximo | 18,0 dB |
| Tempo em cada situação | 46,7% adequado · 37,9% atenção · 15,4% ruído alto |
| Tempo com ruído alto | 1,5 min |
| Alertas | 1 |
| Minuto mais barulhento | 7 (saída para o intervalo) |

### Validação na placa

O firmware foi gravado e testado em uma BitDogLab (Raspberry Pi Pico W):

| Verificação | Resultado |
|---|---|
| Calibração ao ligar | Matriz e LED azuis e mensagem CALIBRANDO no display |
| Silêncio | Nível entre 0,1 e 0,4 dB, LED verde e estado OK |
| Fala próxima à placa | Nível entre 4 e 8 dB e estado de atenção |
| Ruído alto contínuo | LED vermelho piscando, buzzer intermitente e contador de alertas incrementado |
| Retorno ao silêncio | Alerta encerrado e retorno gradual para amarelo e verde |
| Comunicação USB | Coletor recebendo uma medição a cada 0,5 s e painel exibindo as medições reais |

Os limites iniciais (10 e 20 dB) se mostraram altos para o microfone da placa: a fala normal mal passava de 5 dB. Com base nas medições reais, foram ajustados para 4 e 10 dB.

### Configuração

Os parâmetros ficam em `firmware/src/config.h`:

| Parâmetro | Padrão | Descrição |
|---|---|---|
| `LIMITE_ATENCAO_DB` | 4 | Início do estado de atenção |
| `LIMITE_ALTO_DB` | 10 | Início do estado de ruído alto |
| `TEMPO_PARA_ALERTA_MS` | 3000 | Duração mínima do ruído alto para alertar |
| `SUAVIZACAO` | 0,40 | Peso da medição nova na média móvel |
| `TEMPO_CALIBRACAO_MS` | 3000 | Duração da calibração |
| `INTERVALO_ENVIO_MS` | 500 | Intervalo de envio e de atualização da tela |
| `ESCALA_MAXIMA_DB` | 15 | Nível que acende a coluna inteira da matriz (3 dB por linha) |
| `BRILHO_MATRIZ` | 24 | Brilho da matriz (0 a 255) |

### Decisões de projeto

| Decisão | Motivo |
|---|---|
| dB relativos ao silêncio calibrado | O microfone da placa não é calibrado em dB SPL; a referência local torna a medição comparável no mesmo ambiente |
| ADC com FIFO e divisor de clock | Garante taxa de amostragem fixa de 8 kHz, sem depender de atrasos no laço |
| Média móvel exponencial | Amortece estalos e mantém o mostrador estável sem guardar histórico |
| Alerta só após 3 s contínuos | Evita alarmes falsos com barulhos curtos |
| Lógica de medição isolada em `nivel_sonoro.c` | Pode ser testada no computador, sem a placa |
| Drivers próprios de OLED e matriz | Projeto sem dependências externas além do Pico SDK |
| Dados por USB serial em texto | Simples de depurar, de ler em qualquer linguagem e de gravar em CSV |
| Coletor e painel separados | A coleta continua mesmo se o painel for fechado; o painel também analisa coletas antigas |
| Simulador no mesmo formato da placa | Permite desenvolver e testar o painel sem hardware |

### Testes automatizados

| Conjunto | Comando | Resultado |
|---|---|---|
| Lógica de medição (C, no computador) | `gcc -Ifirmware/src firmware/tests/teste_nivel_sonoro.c firmware/src/nivel_sonoro.c -lm -o teste && ./teste` | 17 testes, 17 aprovados |
| Painel (Python) | `python -m pytest painel/tests` | 6 testes, 6 aprovados |
| Compilação do firmware | `cmake --build firmware/build` | Compila sem avisos com `-Wall -Wextra` |

Os testes em C verificam o RMS de sinais conhecidos (constante, onda quadrada e senoide), a conversão para dB, a classificação nos limites, o disparo do alerta exatamente aos 3 s, a não repetição do mesmo alerta, o encerramento ao voltar ao silêncio e a suavização de estalos. Os testes em Python verificam a interpretação das linhas, a rejeição de linhas inválidas, o simulador e os indicadores. O GitHub Actions executa os testes e compila o firmware a cada envio.

### Limitações e próximos passos

**Limitações**

- Os valores são relativos ao silêncio calibrado e não equivalem a dB SPL de um decibelímetro certificado.
- A calibração assume que a sala está em silêncio nos 3 primeiros segundos.
- O envio de dados depende do cabo USB conectado ao computador.

**Próximos passos**

- Calibrar contra um decibelímetro para exibir valores aproximados em dB SPL.
- Enviar os dados por Wi-Fi (MQTT) para um painel online, sem cabo.
- Guardar um resumo diário na memória flash da placa.
- Ajustar os limites pelo painel, sem recompilar o firmware.

### Privacidade

O sistema mede apenas a intensidade do som. Nenhum áudio é gravado, armazenado ou transmitido: cada janela de 100 ms é reduzida a um único número e descartada.

### Autora

Isabel Conceição Sousa · Engenharia da Computação (UFMA) · Especialização em Ciência de Dados e IA
[LinkedIn](https://www.linkedin.com/in/isabel-sousa-49b588197) · [GitHub](https://github.com/Isabel828)

### Licença

Distribuído sob a licença MIT. Veja o arquivo [LICENSE](LICENSE).
