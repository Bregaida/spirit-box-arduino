# Spirit box em Arduino — lista final de compras

Atualizado em 17/12/2026. Esta lista substitui `lista-de-compra.md`,
`lista-sem-solda.md` e `lista-aliexpress.md`, que ficaram desatualizadas: elas
usavam preços de vitrine com desconto promocional que não se sustentaram no
carrinho, e traziam a protoboard e o Nano em lojas que cobravam frete caro.

As compras ficaram divididas em três lojas. Não foi escolha de estilo: cada peça
está onde ela existe pelo preço razoável.

---

## Já pago na AliExpress

Este pedido já foi fechado e está a caminho. Prazo entre três e quatro semanas.

| item | preço com imposto |
|---|---|
| Módulo AMS1117 3,3 V, 3 pinos, 5 unidades | R$ 11,09 |
| Display OLED 0,96" I2C SSD1306, amarelo e azul | R$ 8,48 |
| DS18B20 à prova d'água, cabo de 1 m, com adaptador | R$ 14,78 |
| Caixa de som ativa TD-V26, preta | R$ 44,75 |
| Caixa organizadora transparente, variante *small*, 20 x 12,5 x 7 cm | R$ 18,39 |
| Kit PUMUDDSY, 600 resistores, 30 valores | R$ 15,54 |
| Velcro adesivo, retângulos de 1,6 x 7 cm, 10 pares | R$ 8,50 |
| Cabo USB 2.0 divisor duplo | R$ 9,52 |
| **subtotal** | **R$ 131,05** |

O **AMS1117 é obrigatório**: o RDA5807M e o display SSD1306 trabalham em 3,3 V e
o Nano só entrega 5 V com corrente suficiente. O regulador cria o segundo
barramento, de onde saem o rádio, o display e os dois pull-ups do I2C.

---

## Cancelado na AliExpress

Três itens foram cancelados porque estavam fora do programa Choice e cada um
cobrava frete próprio: R$ 104,39 de frete sobre R$ 49,87 de mercadoria.

| item cancelado | valor devolvido |
|---|---|
| Kit protoboard MB102 | R$ 62,19 |
| Módulo RDA5807M | R$ 42,43 |
| Arduino Nano V3 | R$ 49,64 |
| **total estornado** | **R$ 154,26** |

O estorno volta pela mesma forma de pagamento, normalmente entre 5 e 15 dias.

---

## Comprado em 17/12/2026

| item | onde | preço | chega |
|---|---|---|---|
| Placa Nano V3 ATmega328P CH340, pinos soldados, com cabo mini-USB | Mercado Livre | R$ 34,01 | segunda-feira |
| Kit protoboard 830 pontos + jumpers macho-macho e macho-fêmea + LEDs | Mercado Livre | R$ 33,84 | terça-feira |
| Módulo RDA5807M com jack P2, 4 pinos I2C | AliExpress | R$ 47,18 | 3 a 4 semanas |
| **subtotal** | | **R$ 115,03** | |

Dos R$ 47,18 do rádio, **R$ 25,08 são frete**: esse vendedor não é Choice e cobra
frete próprio. Não existe esse módulo em Choice, então o frete era inevitável.

O preço final ficou R$ 4,75 acima da minha estimativa de R$ 42,43 porque o imposto
de importação incide sobre produto **mais** frete, e eu tinha calculado só sobre o
produto. R$ 14,37 de produto mais R$ 25,08 de frete dão R$ 39,45, e 17,5 por cento
sobre isso fecha nos R$ 47,18.

**Total do projeto: R$ 246,08.**

### A ordem em que as coisas chegam

Segunda vem o Nano e terça a protoboard com os jumpers. Com essas duas peças dá
para instalar as bibliotecas, gravar o Blink e confirmar que a porta COM aparece —
e é só isso. **A primeira luz de verdade depende do rádio**, que vem da China junto
com o display, o sensor de temperatura, a caixa e a caixinha de som. Até lá não há
o que montar.

---

## Sobre o módulo de rádio

Existem três coisas diferentes vendidas como "RDA5807" e só uma serve.

| o que é | serve? | por quê |
|---|---|---|
| **Módulo com jack P2 e 4 pinos (SDA, SCL, VCC, GND)** | **sim** | é o do projeto: I2C, sem solda, áudio pronto |
| RRD-102V2.0 nu | não | pads soldáveis de borda, sem jack e sem pino; exige solda |
| Placa pronta com botões F+, F−, V+, V− | não | tem controle próprio, não tem I2C, o firmware não consegue varrer |

A terceira é a mais traiçoeira porque leva o mesmo nome e custa mais barato. Ela
é um rádio acabado: os botões sintonizam, e não há por onde o Arduino mandar
comando. Varrer a faixa é justamente o que uma spirit box faz, então sem I2C não
há projeto.

Também existe o **TEA5767**, que custaria R$ 24,79 em Choice e dispensaria o
AMS1117, por ser de 5 V. Foi descartado por escolha: o RDA5807M reporta a
intensidade de sinal em 128 degraus contra 16 do TEA5767, e é essa resolução que
dá valor ao analisador de FM no teste da gaiola de Faraday. A diferença de
R$ 17,64 compra um instrumento de medida melhor.

A variante do firmware para TEA5767 ficou guardada na pasta `variante-tea5767`,
caso um dia você queira montar a versão de 5 V.

---

## O que você já tem em casa

- **Powerbank branca KOC PN-905**, 5000 mAh nominais, ≥ 3160 mAh reais. A uns
  95 mA com o resistor de manter acordada ligado, o aparelho roda 21 horas; sem
  ele, uns 60 mA e perto de 33 horas. Fica presa por fora da caixa com
  velcro, porque uma powerbank fechada dentro da caixa não pode ser ligada.
- **Cabo P2 a P2** para levar o áudio do rádio até a caixa de som.
- **Fio fino qualquer** para as antenas de EMF e REM. Fio de caixa de som, cabo
  velho de fone, o que tiver.

---

## Resistores: quais usar do kit de 600

Todos saem do kit PUMUDDSY, que já está comprado.

| valor | quantos | para quê |
|---|---|---|
| 1 M | 1 | o sensor REM, entre D4 e D5 |
| 1 M | 3 | em série, da antena de EMF em A0 até o terra, somando 3 M |
| 4,7 k | 2 | pull-ups do I2C, de A4 e de A5 para os 3,3 V |
| 4,7 k | 1 | pull-up do DS18B20, **só se** o adaptador não trouxer o dele |
| 150 Ω | 1 | reserva, se a powerbank se desligar sozinha por consumo baixo |

Ao separar as peças, cuidado com a notação: **4K7 é 4,7 kilo-ohms, mas 4R7 é
4,7 ohms**, mil vezes menos. E **3M3 é 3,3 mega-ohms**.

---

## O que não comprar

| item | por quê |
|---|---|
| Sensor de presença PIR | dispara com você mesmo na sala |
| Amplificador PAM8403 | a caixa TD-V26 já tem amplificador e bateria próprios |
| Módulo de alimentação MB102 | precisa de 6,5 a 12 V; a powerbank dá 5 V |
| Arduino UNO | não espeta na protoboard e gasta o dobro |
| Placa de rádio com botões | tem controle próprio, não aceita I2C |

Para a antena de FM também não compre nada, mas por outro motivo: **esse módulo
não tem pino de antena**. São quatro pinos só, SDA, SCL, VCC e GND. Quem faz o
papel de antena é o cabo P2 que leva o som até a caixinha. Use um cabo de pelo
menos 1 metro, e lembre de plugá-lo mesmo nos testes em que o áudio está mudo,
senão o rádio fica sem antena nenhuma.
