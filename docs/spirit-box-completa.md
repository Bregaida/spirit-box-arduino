# Spirit box completa — projeto, peças e custo

Preços levantados no Mercado Livre em 16/12/2026, pegando o anúncio nacional
mais barato com avaliação razoável e frete grátis. A Shopee exige login para
buscar, então não entrou no levantamento; nos módulos genéricos ela costuma
ficar 20–40% abaixo, com entrega da China em 20 a 40 dias.

## Antes da lista: não existe sensor de presença de espírito

Vale dizer isso uma vez e seguir. Todo aparelho vendido como detector de
espírito é um sensor convencional com etiqueta nova:

| Aparelho de caça-espírito | O que o sensor realmente mede |
|---|---|
| Medidor de EMF, K-II | campo eletromagnético — fiação da parede, celular, motor, fonte chaveada |
| REM pod | capacitância de uma antena. Aproximar a mão altera, e ele apita |
| Detector de ponto frio | temperatura do ar ou de superfície — corrente de ar, seu próprio corpo |
| Spirit box, SB7 | rádio varrendo FM ou AM. Sai fragmento de emissora |
| Sensor de movimento | infravermelho passivo — calor corporal em movimento |

O projeto abaixo monta todos eles. A diferença é que aqui cada leitura aparece
na tela com o nome certo, e o REM pod caseiro é a melhor demonstração possível
de por que o original não é paranormal: você vê o número subir quando a *sua*
mão chega perto.

Como painel de instrumentos é um projeto bom e bonito. Como prova de qualquer
coisa, não é.

## Lista de peças com preço

### Núcleo — a spirit box propriamente dita

| Peça | Para quê | Preço |
|---|---|---|
| Arduino Nano V3 (clone CH340) | cérebro | R$ 25,76 |
| Módulo RDA5807M (RRD-102 V2.0) | receptor FM que faz a varredura | R$ 23,00 |
| PAM8403 | amplificador classe D, 2 × 3 W | R$ 15,15 |
| Alto-falante 8 Ω 3 W | saída de áudio | R$ 19,90 |
| Display OLED 0,96" I2C SSD1306 | frequência, sensores, barras | R$ 22,42 |
| Encoder rotativo KY-040 | velocidade da varredura e menu | R$ 20,90 |
| **Subtotal** | | **R$ 127,13** |

### Sensores

| Peça | O que mede de verdade | Preço |
|---|---|---|
| Antena de fio + resistor 3,3 MΩ no A0 | campo elétrico de 60 Hz. É o "medidor de EMF" | do kit |
| Antena de fio + resistor 1 MΩ | capacitância por aproximação. É o REM pod | do kit |
| DS18B20 | temperatura do ar, ±0,5 °C | R$ 12,21 |
| PIR HC-SR501 | movimento de corpo quente | R$ 14,69 |
| MAX9814 (microfone com AGC) | áudio de verdade, para gravar EVP | R$ 31,50 |
| LEDs, resistores, buzzer | indicação | R$ 15,00 |
| **Subtotal** | | **R$ 73,40** |

### Infraestrutura

| Peça | Preço |
|---|---|
| Kit protoboard 830 pontos + jumpers | R$ 48,32 |

### Opcional caro

| Peça | Por que considerar | Preço |
|---|---|---|
| MLX90614 (GY-906) | termômetro infravermelho sem contato. É a única forma honesta de medir "ponto frio" à distância, sem esperar o ar esquentar o sensor | R$ 90,77 |

### Total

| Configuração | Custo |
|---|---|
| Só o núcleo, usando protoboard que você já tenha | **R$ 127** |
| Núcleo + sensores | **R$ 201** |
| Núcleo + sensores + protoboard e jumpers | **R$ 249** |
| Tudo + MLX90614 | **R$ 340** |

## Versão até R$ 150

O que estourava o orçamento na lista acima eram três coisas: o kit de protoboard
com fonte de 12 V que você não precisa, o encoder, e comprar resistor em kit de
600 peças.

Comprados separados: protoboard 830 pontos sai por **R$ 19** e 40 jumpers por
**R$ 14,77**, contra os R$ 48,32 do kit. Resistor em kit de 600 peças custa
R$ 22,97 a R$ 30,75 no Mercado Livre, mas você precisa de sete unidades — duas
de 4,7 kΩ, uma de 3,3 MΩ, uma de 1 MΩ, duas de 220 Ω e uma de 4,7 kΩ. Em loja
física de componentes isso sai por uns R$ 5. É o único item que vale não
comprar on-line.

O encoder KY-040 sai da lista: a velocidade da varredura fica fixa no código, e
você muda recompilando. Potenciômetro no Mercado Livre só vem em pacote de 10
por R$ 24,90, mais caro que o próprio encoder — se quiser ajuste ao vivo,
compre um avulso na mesma loja física dos resistores.

### Configuração A — completa, com display

| Peça | Preço |
|---|---|
| Arduino Nano V3 | R$ 25,76 |
| Módulo RDA5807M | R$ 23,00 |
| PAM8403 | R$ 15,15 |
| Alto-falante 8 Ω | R$ 18,90 |
| Protoboard 830 pontos | R$ 19,00 |
| Jumpers 40 vias | R$ 14,77 |
| Display OLED 0,96" I2C | R$ 22,42 |
| Resistores avulsos | R$ 5,00 |
| **Total** | **R$ 144,00** |

Faz a varredura de FM, mostra frequência e barras no display, e inclui o
detector de EMF e o REM pod — que custam apenas o fio e dois resistores já
contados acima. É a configuração que recomendo: o display deixa o aparelho
autônomo, sem precisar de notebook ligado.

### Configuração B — sem display, com sensores

| Peça | Preço |
|---|---|
| Arduino Nano V3 | R$ 25,76 |
| Módulo RDA5807M | R$ 23,00 |
| PAM8403 | R$ 15,15 |
| Alto-falante 8 Ω | R$ 18,90 |
| Protoboard 830 pontos | R$ 19,00 |
| Jumpers 40 vias | R$ 14,77 |
| DS18B20 | R$ 12,21 |
| PIR HC-SR501 | R$ 14,69 |
| Resistores avulsos | R$ 5,00 |
| **Total** | **R$ 148,48** |

Mesma coisa, trocando o display por temperatura e movimento. A leitura sai pelo
monitor serial, então precisa de um computador ligado junto.

### Como esticar o orçamento

**Alto-falante aproveitado**: qualquer rádio velho, caixinha de som quebrada ou
fone de ouvido descartado tem um que serve. Economiza R$ 18,90 — o suficiente
para o DS18B20 e o PIR na configuração A.

**Shopee logada**: os módulos genéricos (RDA5807M, PAM8403, OLED, PIR, DS18B20)
costumam sair 20 a 40% mais baratos, com entrega da China em 20 a 40 dias. Isso
colocaria a lista completa das seções anteriores, de R$ 249, perto de R$ 180.
Não consegui checar porque a busca da Shopee exige login.

**Por último o MAX9814.** É o item de R$ 31,50 que mais adia o projeto sem
mudar o que ele faz. Só entra quando você quiser gravar áudio de verdade.

## Por que estas peças e não as do vídeo

**MAX9814 no lugar do LM393.** O LM393 é comparador: só diz "passou do limiar"
ou "não passou", com o limiar num trimpot. O MAX9814 é pré-amplificador de
microfone com controle automático de ganho e saída analógica de verdade. Para
medir nível de som, ou para gravar qualquer coisa, só o segundo serve.

**DS18B20 no lugar do DHT11.** O DHT11 erra ±2 °C. Qualquer conversa sobre ponto
frio morre nessa incerteza, porque o erro é maior que o efeito alegado. O
DS18B20 erra ±0,5 °C e custa menos.

**Sem módulo de fala.** O DFRobot do vídeo custa mais que metade deste projeto
inteiro e só reproduz frase escrita no código. Se quiser voz, o mesmo PAM8403
toca WAV de um cartão SD por uns R$ 20 de DFPlayer Mini.

**Sem lipo.** TP4056 mais MT3608 mais célula sem proteção é risco de incêndio
mal montado. Um powerbank comum de 5 V na USB do Nano resolve, é mais seguro e
tem muito mais capacidade.

**EMF e REM pod não têm módulo.** São um pedaço de fio e um resistor. Os
módulos vendidos como "detector de EMF" para Arduino são exatamente isto dentro
de uma plaquinha.

## Ligações

### Alimentação

Powerbank ou USB no Nano. Do Nano saem 5 V para o PAM8403, o PIR e o MAX9814, e
3,3 V para o RDA5807M e o OLED.

### I2C — compartilhado pelo rádio e pelo display

| Sinal | Nano | Vai para |
|---|---|---|
| SDA | A4 | RDA5807M SDA, OLED SDA |
| SCL | A5 | RDA5807M SCL, OLED SCL |

Um resistor de 4,7 kΩ de SDA para 3,3 V e outro de SCL para 3,3 V. Só um par
para o barramento inteiro, não um par por módulo.

O RDA5807M é de 3,3 V e o OLED aceita 3,3 V. Mantenha os pull-ups internos do
Arduino desligados — `digitalWrite(SDA, LOW)` e `digitalWrite(SCL, LOW)` logo
depois do `Wire.begin()`.

### Áudio

```
RDA5807M LOUT ──┤├ 10 µF ──→ PAM8403 L IN
RDA5807M ROUT ──┤├ 10 µF ──→ PAM8403 R IN
          GND ─────────────  PAM8403 GND
```

Saída do PAM8403 direto no alto-falante. Não aterre a saída: é em ponte.

### Sensores

| Sensor | Pino do Nano | Observação |
|---|---|---|
| Antena EMF | A0 | fio de 15 cm + resistor de 3,3 MΩ entre A0 e GND |
| Antena capacitiva (REM) | D4 envia, D5 lê | resistor de 1 MΩ entre D4 e D5; antena no D5 |
| DS18B20 | D6 | resistor de 4,7 kΩ entre o dado e o 5 V |
| PIR HC-SR501 | D7 | saída digital, 5 V |
| MAX9814 | A1 | saída analógica; GAIN solto = 60 dB |
| Encoder KY-040 | D2 (CLK), D3 (DT), D8 (SW) | D2 e D3 são as interrupções do Nano |
| LED vermelho | D9 | com resistor de 220 Ω |
| LED verde | D10 | com resistor de 220 Ω |
| Buzzer | D11 | passivo, via `tone()` |

A antena de FM do RDA5807M é um fio de 75 cm no pino ANT. Mantenha-a longe das
antenas de EMF e capacitiva, senão uma lê a outra.

### Cuidado com o layout

As três antenas brigam entre si. A de FM irradia pouco, mas a capacitiva e a de
EMF são sensíveis a tudo, inclusive ao próprio Arduino e ao cabo USB. Separe-as
o máximo que a caixa permitir e mantenha os fios curtos. Se o REM pod disparar
sozinho sem ninguém perto, é isso.

## Ordem de montagem

1. Nano + RDA5807M + PAM8403 + alto-falante. Grave `spirit-box.ino` e confirme
   que a varredura sai no alto-falante.
2. Grave `analisador-fm.ino` e confira o CSV no serial. Se o RSSI acompanha as
   emissoras que você conhece, o rádio está certo.
3. Acrescente o OLED. Os dois dividem o mesmo I2C, então é o momento de
   confirmar que os endereços não brigam (RDA em 0x10/0x11, OLED em 0x3C).
4. Encoder.
5. Um sensor por vez, testando cada um sozinho antes do próximo.

Montar tudo de uma vez e depois procurar o defeito é o caminho mais longo.
