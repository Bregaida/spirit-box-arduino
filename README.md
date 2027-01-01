# Spirit Box em Arduino

Uma spirit box caseira, daquelas de caça-fantasma, construída do zero em
protoboard com um Arduino Nano. Varre a faixa de FM sem parar e joga no
alto-falante o pedaço de áudio de cada estação por onde passa. Junto com a
varredura, registra temperatura, campo eletromagnético, um sensor de
proximidade capacitivo (REM) e dois sensores de presença infravermelhos,
tudo gravado em cartão microSD em CSV e mostrado num display OLED.

Não é um brinquedo comprado pronto. É um projeto de bancada, com todos os
erros e correções documentados nos comentários do código.

![Arduino Nano](fotos/1.jpg)

## O que ela faz

- **Varredura de FM** de 87,9 a 107,9 MHz, 101 canais, 130 ms em cada um.
  Uma varredura completa leva 13,1 segundos.
- **Grade brasileira.** As emissoras daqui ficam nos décimos ímpares
  (87,9 — 88,1 — 88,3 …), então o passo é de 200 kHz e não de 100. Isso
  corta metade dos canais vazios e dobra a velocidade da varredura.
- **Medidor de EMF** numa antena de 15 cm ligada à entrada analógica A0.
- **Sensor REM** — um campo capacitivo numa antena de 10 cm que reage à
  aproximação da mão, medido por tempo de carga entre dois pinos.
- **Temperatura** com uma sonda DS18B20 à prova d'água.
- **Dois sensores de presença** HC-SR501, independentes, um em cada face
  da caixa.
- **Barra de 5 LEDs** (2 verdes, 1 amarelo, 2 vermelhos) mostrando o nível
  de EMF sem precisar olhar para o display.
- **Log em CSV no microSD**, uma linha por leitura, para abrir depois no
  computador.
- **Display OLED** com frequência, RSSI, EMF, REM, temperatura, presença e
  o nome do arquivo de log.

## Hardware

| Peça | Observação |
|---|---|
| Arduino Nano (ATmega328P, CH340) | bootloader novo |
| RDA5807M | módulo de FM, 4 pinos, I2C |
| SSD1306 128×64 | OLED I2C de 4 pinos, sem RES |
| HW-125 | leitor de microSD, SPI |
| 2× HC-SR501 | sensores de presença PIR |
| DS18B20 | sonda de temperatura à prova d'água, com adaptador |
| AMS1117 3,3 V | regulador para o rádio |
| Protoboard 830 pontos | |
| 5 LEDs + 5 resistores de 330 ohms | barra de EMF |
| 2× 4,7 kΩ | pull-up do I2C para 3,3 V |
| 4× 1 MΩ | 3 na cadeia do EMF, 1 como sensor REM |
| Capacitores cerâmicos 100 nF (104) | desacoplamento |
| 2× 330 Ω em paralelo | carga fantasma, ver abaixo |
| Powerbank, caixa plástica, velcro | |

![Módulo de rádio RDA5807M](fotos/11.jpg)

### Detalhe importante do RDA5807M

O módulo **não tem pino de antena**. São quatro pinos: SDA, SCL, VCC e GND.
**A antena é o próprio cabo de áudio do P2.** Consequência prática: um
conector P2 ruim estraga o som e a recepção ao mesmo tempo, e o cabo de
áudio precisa estar plugado para o rádio receber qualquer coisa.

### A carga fantasma do powerbank

Powerbank desliga sozinho quando o consumo fica baixo demais. O projeto
puxa pouco e o meu desligava depois de alguns minutos. A solução foram
dois resistores de 330 ohms em paralelo (165 ohms, uns 30 mA) entre o
trilho de 5 V e o terra. Desde então não desliga mais.

## Mapa de pinos

```
A0   antena de EMF
A1   LED 1        A2  LED 2        A3  LED 3
A4   SDA  (rádio RDA5807M + display OLED)
A5   SCL
D2   LED 5        D3  LED 4
D4   REM, saída de carga
D5   REM, leitura
D6   DS18B20
D7   PIR 1
D8   PIR 2
D9   livre
D10  CS do cartão
D11  MOSI   D12  MISO   D13  SCK
```

O I2C roda a 50 kHz, não a 100, e com os pull-up internos do AVR
desligados — o rádio é de 3,3 V e os resistores externos de 4,7 kΩ puxam
para 3,3 V, não para 5.

## Os arquivos

### `firmware/`

- **`spirit-box-b/`** — é este que está rodando no aparelho. Display em
  texto, cartão SD, watchdog, recuperação automática do rádio e do cartão.
  Ocupa 91% da flash do ATmega328P.
- **`spirit-box-b-grafico/`** — mesma coisa, com barra gráfica no OLED.
- **`antigos/`** — versões anteriores e uma tentativa com o TEA5767 que
  não foi adiante. Guardadas só por histórico; a pasta `variante-tea5767`
  tem mais de um `.ino` e não compila como sketch.

### `testes/`

Cada problema do projeto foi resolvido escrevendo um programa que mede o
que estava em dúvida, em vez de discutir no papel. Todos estão aqui:

| Sketch | Para que serve |
|---|---|
| `radio-so` | só o rádio varrendo, para ouvir sem os sensores atrapalharem |
| `radio-parado` | trava o rádio numa estação fixa e mostra o RSSI |
| `lna-teste` | mede os três valores de LNA_PORT_SEL e aponta o vencedor |
| `ruido` | procura o canal mais silencioso da faixa |
| `analisador-fm` | varre e lista as emissoras encontradas |
| `emf-teste` | verifica a cadeia de resistores da antena de EMF |
| `barra-teste` | acende os 5 LEDs em sequência |
| `cartao-so` | só o cartão, para isolar falhas de SPI |
| `cartao-bisect` | divide o firmware ao meio para achar o que derruba o cartão |
| `diagnostico-i2c` | varre o barramento e mostra quem responde |
| `teste-v8` | leitura crua dos registradores de cada dispositivo I2C |

O `lna-teste` é um bom exemplo do método. A dúvida era se o cabo de áudio
entra pela porta LNAP ou LNAN do rádio, coisa que não dá para descobrir
olhando a placa. O programa mede os três valores possíveis em quatro
canais conhecidos, oito leituras cada, três vezes seguidas. Resultado, em
três execuções independentes:

| LNA_PORT_SEL | 1ª | 2ª | 3ª |
|---|---|---|---|
| `0xC0` as duas portas | 286 | 285 | 291 |
| **`0x80` só LNAP** | **322** | **331** | **327** |
| `0x40` só LNAN | 38 | 36 | 34 |

O `0x40` praticamente zera a recepção, o que prova que a antena está na
porta LNAP. O firmware usa `0x80`.

### `docs/`

Guia de montagem passo a passo, lista de peças e os PDFs com os desenhos
da protoboard e o gabarito de furação da caixa.

## Como gravar

Precisa da Arduino IDE com as bibliotecas **U8g2**, **SdFat**,
**OneWire** e **DallasTemperature** instaladas pelo Gerenciador de
Bibliotecas.

1. Placa: *Arduino Nano*, processador *ATmega328P* (o bootloader novo, não
   o "Old Bootloader").
2. Abra `firmware/spirit-box-b/spirit-box-b.ino`.
3. Grave.

Pela linha de comando:

```
arduino-cli compile -b arduino:avr:nano:cpu=atmega328 firmware/spirit-box-b
arduino-cli upload  -b arduino:avr:nano:cpu=atmega328 -p COM5 firmware/spirit-box-b
```

### Ajustes rápidos

Tudo que costuma precisar de mexida está junto, no começo do
`spirit-box-b.ino`:

- `DWELL_MS` — tempo parado em cada canal. Abaixo de 100 ms o chip não
  termina de travar o sinal e só sai estalo; acima de 350 ms começam a
  passar frases inteiras de locutor, o que descaracteriza o método.
- `RADIO_MONO` — mono ligado tira o chiado de estéreo fraco.
- `RADIO_BASS` — reforço de graves do próprio chip.
- `RADIO_LNA` — ganho de entrada, medido com o `lna-teste`.
- `CHAN_MIN`, `CHAN_MAX`, `CHAN_STEP` — limites e passo da varredura.

## O que ainda não está resolvido

Sendo honesto sobre o estado do projeto:

- **O áudio sai baixo.** Não é defeito: a saída do RDA5807M é de nível de
  fone de ouvido, algumas centenas de milivolts, contra o ~1 V que uma
  caixa amplificada espera na entrada auxiliar. Ouvir de fone no P2
  funciona bem. Para a caixa, falta um amplificador PAM8403 com um
  alto-falante passivo de 4 a 8 ohms.
- **O cartão cai de vez em quando.** O firmware tenta reabrir o arquivo a
  cada 5 segundos, e essa recuperação ainda não foi vista funcionando num
  log real.
- **O contato do rádio é intermitente.** Está contornado por software: o
  firmware detecta que o chip parou de responder no I2C e reinicializa
  sozinho. Isso já foi visto acontecer e dar certo em campo
  (`# radio caiu, reinicializacao 1: voltou`). A causa física, provavelmente
  um dos quatro cabos macho-fêmea, continua lá.
- **Não tem relógio.** O CSV registra milissegundos desde que ligou, não
  data e hora. Um DS3231 resolveria.
- **A flash está em 91%.** Sobram 2.762 bytes. Qualquer coisa nova vai
  precisar tirar outra.

## Sobre o que ela é

Uma spirit box é um rádio que varre a faixa de FM rápido demais para
travar numa estação. O que sai é uma colagem de fragmentos de várias
emissoras. Quem usa esses aparelhos interpreta esses fragmentos como
respostas; o que o aparelho faz, tecnicamente, é sintonizar 101 canais em
13 segundos e deixar o áudio passar.

Não há espírito nenhum comprovado aqui dentro — o que há é um ATmega328P,
um RDA5807M e bastante ruído de FM. Divirta-se.
