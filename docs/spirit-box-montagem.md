# Spirit box com Arduino — montagem

Varredor contínuo de FM. Salta de canal em canal na banda comercial sem parar, e
o que sai no alto-falante são fragmentos de locução, música e estática das
emissoras reais da sua região.

## O que ele é e o que ele não é

Os aparelhos comerciais (SB7, SB11, a caixa original do Frank) são exatamente
isto: um rádio com a sintonia varrendo rápido. Nenhum deles faz mais do que o
circuito abaixo.

A interpretação do ruído como resposta é pareidolia auditiva — o cérebro é um
casador de padrões agressivo e força palavra em cima de som ambíguo — somada a
viés de confirmação, porque quem opera sabe qual pergunta acabou de fazer.

O teste que resolve a questão é simples: rode o aparelho dentro de uma gaiola de
Faraday, ou numa faixa de frequência sem emissora. Sem sinal de rádio não sai voz
nenhuma, só chiado. Vale fazer esse teste com o aparelho pronto — é o
experimento mais interessante do projeto.

## Lista de peças

| Peça | Observação |
|---|---|
| Arduino Nano ou Uno | qualquer clone serve |
| Módulo RDA5807M (I2C) | o mais comum; o TEA5767 também funciona, com outro código |
| Amplificador PAM8403 | módulo de 2 canais, 3 W |
| Alto-falante 4 Ω ou 8 Ω, 3 W | um canal só já basta |
| Potenciômetro 10 kΩ linear | velocidade da varredura |
| Botão de pressão | inverte o sentido |
| 2 resistores de 4,7 kΩ | pull-up do I2C |
| 2 capacitores eletrolíticos 10 µF | acoplamento do áudio |
| Fio rígido de 75 cm | antena (um quarto de onda a 100 MHz) |

## Ligações

### Alimentação

- Arduino por USB ou fonte de 5 V.
- PAM8403: `VCC` no 5 V do Arduino, `GND` no terra.
- RDA5807M: `VCC` no pino **3V3** do Arduino, `GND` no terra.

O RDA5807M é de 3,3 V. Não ligue no 5 V.

### I2C

| RDA5807M | Arduino |
|---|---|
| SDA | A4 |
| SCL | A5 |

Um resistor de 4,7 kΩ de SDA para **3,3 V**, e outro de SCL para **3,3 V**.

Os pull-ups internos do Arduino puxariam as linhas para 5 V e estressariam o
módulo. O sketch já os desliga logo depois do `Wire.begin()`:

```cpp
digitalWrite(SDA, LOW);
digitalWrite(SCL, LOW);
```

Com isso a ligação direta é segura: o I2C é dreno aberto, então o Arduino só
puxa a linha para o terra, nunca para 5 V, e enxerga 3,3 V como nível alto.

### Áudio

```
RDA5807M LOUT ──┤├── 10 µF ──→ PAM8403 L IN
RDA5807M ROUT ──┤├── 10 µF ──→ PAM8403 R IN
         GND ──────────────── PAM8403 GND
```

O lado positivo do eletrolítico fica voltado para o módulo de rádio. Os
capacitores bloqueiam a componente contínua da saída.

Saída do PAM8403 (`L+`/`L-`) direto no alto-falante. Não aterre a saída do
PAM8403 — ela é em ponte.

### Antena

Fio de 75 cm no pino `ANT` do módulo. Quanto mais esticado e longe do Arduino,
melhor. Um cabo de fone de ouvido velho também serve.

### Controles

- Potenciômetro: extremos em 5 V e GND, cursor em `A0`.
- Botão: um lado em `D2`, outro no terra. O sketch usa `INPUT_PULLUP`, então não
  precisa de resistor externo.

## Gravar

Abra `spirit-box.ino` na IDE do Arduino, escolha a placa e a porta, e envie.
Nenhuma biblioteca externa é necessária — o sketch escreve direto nos
registradores do RDA5807M e usa só o `Wire.h`, que já vem instalado.

O monitor serial a 115200 mostra o sentido da varredura.

## Ajustes

| O que mudar | Onde |
|---|---|
| Velocidade da varredura | o potenciômetro, de 60 ms a 400 ms por canal |
| Faixa de frequência | `CHAN_MIN` e `CHAN_MAX`; canal = (MHz − 87,0) × 10 |
| Tamanho do salto | `CHAN_STEP`; 1 = 100 kHz, 2 = 200 kHz |
| Volume | `VOLUME`, de 0 a 15 |

O `SOFTMUTE` está desligado de propósito no registrador `0x04`. Ligado, o chip
silencia canal fraco — e é justamente o chiado do canal fraco que o aparelho
precisa produzir.

## Se não funcionar

**Silêncio total.** Confira os 3,3 V no módulo e os pull-ups. Rode um scanner
I2C: o RDA5807M deve aparecer em `0x11` (endereço de acesso aleatório) e em
`0x10` (acesso sequencial, o que o sketch usa).

**Chiado, mas nenhuma emissora.** Antena curta ou mal conectada, ou a varredura
está rápida demais para o chip estabilizar. Aumente o `dwell` mínimo de 60 para
120 ms.

**Zumbido.** Terra comum mal feito entre o módulo de rádio, o amplificador e o
Arduino, ou falta dos capacitores de acoplamento.
