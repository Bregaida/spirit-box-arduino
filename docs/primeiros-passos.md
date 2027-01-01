# Primeiros passos — spirit box em Arduino

As peças vêm de vendedores diferentes e vão chegar em dias diferentes, ao longo de
6 a 12 dias úteis. Não espere o pacote completo: cada etapa abaixo acrescenta uma
coisa só, de modo que, quando algo não funcionar, só existe um culpado possível.

---

## Hoje, antes de qualquer peça chegar

Isso é tudo software, é de graça e leva uns vinte minutos. Fazer agora evita
descobrir um problema de driver no dia em que você estiver ansioso para montar.

### 1. Arduino IDE

Baixe em `arduino.cc/en/software`. Instale a versão 2.x para Windows.

### 2. Driver CH340

O Nano clone não usa o chip USB original. O Windows 11 às vezes reconhece sozinho,
às vezes não aparece porta nenhuma. Procure por "CH340 driver windows", baixe do
site do fabricante (wch.cn) e instale.

Se depois de plugar o Nano o Gerenciador de Dispositivos mostrar um item com
ponto de exclamação chamado "USB-SERIAL CH340", é o driver faltando.

### 3. Bibliotecas

No IDE: **Ferramentas > Gerenciar Bibliotecas**. Instale as três, pelo nome exato:

| biblioteca | autor |
|---|---|
| U8g2 | oliver |
| OneWire | Paul Stoffregen |
| DallasTemperature | Miles Burton |

### 4. Configuração da placa

Em **Ferramentas**:

- Placa: Arduino AVR Boards > **Arduino Nano**
- Processador: **ATmega328P**
- Porta: a COM que aparecer quando você plugar

Guarde este detalhe para depois: se a gravação falhar com uma enxurrada de
`avrdude: stk500_recv(): programmer is not responding`, volte em Processador e
escolha **ATmega328P (Old Bootloader)**. A maioria dos clones baratos precisa dessa
opção, e esse é de longe o erro mais comum de quem está começando.

---

## Quando o Nano chegar (sozinho já serve)

Plugue no PC com o cabo que veio junto. Abra **Arquivo > Exemplos > 01.Basics > Blink**
e grave.

Se o LED da placa piscar a cada segundo, está tudo certo: placa boa, cabo bom,
driver instalado, bootloader respondendo. Esse teste de dois minutos elimina de
uma vez as quatro coisas que mais dão problema depois.

Enquanto as outras peças não chegam, não há mais nada a fazer. Pode guardar.

---

## Quando chegarem a protoboard, os jumpers e o AMS1117

Monte só a alimentação, sem nenhum componente caro ligado ainda.

1. Nano espetado na protoboard, atravessando o canal central.
2. Fio do pino **5V** do Nano para a trilha vermelha de cima.
3. Fio do **GND** do Nano para a trilha azul de cima.
4. AMS1117 espetado na protoboard. **Leia a serigrafia da plaquinha**: os três
   pinos são IN, GND e OUT. Ligue IN na trilha de 5 V, GND na trilha azul, e OUT
   numa trilha vermelha de baixo, que passa a ser o seu barramento de 3,3 V.
5. Ligue a trilha azul de baixo na azul de cima, para o terra ser comum.

A partir daqui existem dois barramentos: **5 V em cima, 3,3 V embaixo**. O DS18B20
vai nos 5 V. O rádio, o display e os dois pull-ups do I2C vão nos 3,3 V. Nunca o
contrário.

Se você tiver ou puder pegar emprestado um multímetro, é a hora de medir a saída
do AMS1117 e confirmar que dá entre 3,2 e 3,4 V. Não é obrigatório, mas é o único
jeito de ter certeza antes de ligar o rádio. Sem multímetro, confira a serigrafia
duas vezes: IN e OUT trocados mandam 5 V para o rádio e queimam o módulo.

---

## Quando o rádio chegar

Ligue o RDA5807M: VCC nos **3,3 V**, GND no terra, SDA em A4, SCL em A5. Coloque
os dois resistores de 4,7 k, um de A4 para os 3,3 V e outro de A5 para os 3,3 V.
**A antena é o cabo P2.** Essa placa tem só quatro pinos — SDA, SCL, VCC e GND —
e nenhum pino de antena. Nos módulos RDA5807M com jack, a entrada de rádio fica
ligada na linha de saída de áudio, e o cabo que sai do jack é que funciona como
antena. Quanto mais comprido, melhor: um quarto de onda em 100 MHz é 75 cm, então
um cabo de 1 metro está na faixa certa e um de 30 cm vai pegar só as emissoras
mais fortes.

Se a sua placa tiver um ponto de solda marcado **ANT** — algumas variantes têm, no
canto —, um fio de 75 cm ali melhora bastante. Mas não conte com isso: confira
antes nas fotos do anúncio.

**O VCC vai nos 3,3 V, nunca nos 5 V.** Esse é o erro que queima o módulo, e é o
único passo da montagem inteira que é irreversível. Confira antes de energizar.

Grave o **analisador-fm.ino** e abra o monitor serial em **115200**.

Ele varre a faixa inteira e imprime uma linha por canal, com a intensidade de
sinal. Se as rádios que você conhece aparecerem com RSSI alto e FM_TRUE igual a 1,
o rádio está funcionando e o I2C está correto. Esse é o marco mais importante do
projeto.

Se não aparecer nada, o problema está em um destes quatro: os pull-ups foram para
5 V em vez de 3,3 V; SDA e SCL estão trocados; o AMS1117 não está entregando
3,3 V; ou faltou a antena.

Depois disso, grave o **spirit-box.ino**, ligue o cabo P2 do jack do módulo na
caixinha de som e ouça. Já é uma spirit box funcionando, sem display e sem
sensores.

---

## Quando o display chegar

OLED no mesmo I2C: VCC nos 3,3 V, GND no terra, SDA em A4, SCL em A5, em paralelo
com o rádio. Não precisa de mais pull-up, os dois que já estão lá servem para o
barramento inteiro.

Os endereços não conflitam: o rádio responde em 0x10 e 0x11, o display em 0x3C.

---

## Quando o DS18B20 chegar

A sonda vai no borne verde do adaptador. O adaptador vai com VCC nos **5 V**,
GND no terra e DAT em D6.

A plaquinha adaptadora quase sempre já traz o resistor de pull-up embutido. Se a
temperatura não aparecer, acrescente um 4,7 k de D6 para os 5 V.

Deixe a sonda pendurada para fora, longe do Nano e do AMS1117, que esquentam. É
justamente por isso que vale o modelo com cabo de 1 m: a leitura passa a ser da
sala, não da protoboard.

---

## As antenas, que não dependem de entrega

Os dois resistores que você comprou cobrem isso.

**EMF:** um fio em A0, e três resistores de 1 M enfileirados em série de A0 até o
terra. Afaste esse fio do cabo USB, que é uma fonte de ruído.

**REM:** um resistor de 1 M entre D4 e D5, e um fio espetado no D5. Esse resistor
não é acessório, é o sensor: é ele que define quanto tempo a antena leva para
carregar, e é essa demora que muda quando sua mão chega perto.

Grave o **spirit-box-b.ino**, que é o firmware completo, com display e os quatro
sensores. Ele detecta sozinho o que está ligado, então funciona mesmo que falte
alguma coisa.

Aproxime a mão devagar da antena do REM. O número deve começar a subir uns 30 cm
antes de você encostar.

---

## O teste que vale mais que todos os outros

Quando tudo estiver funcionando, faça o teste de controle: ponha o aparelho inteiro
dentro de uma panela de metal com tampa, ou embrulhe em papel-alumínio, e ligue.

Dentro de uma gaiola de Faraday, o rádio perde as emissoras, o EMF cai a zero e o
REM para de responder. Se os números continuarem dançando, eles não vinham do
ambiente — vinham de ruído do próprio circuito. É assim que se separa medição de
imaginação, e é por isso que a caixa do projeto tem que ser de plástico, nunca de
metal.

---

## Erros comuns, em ordem de frequência

| sintoma | causa quase certa |
|---|---|
| Nenhuma porta COM aparece | driver CH340 não instalado |
| `stk500_recv(): not responding` | trocar o processador para "Old Bootloader" |
| Display pisca, rádio reseta sozinho | algo de 3,3 V foi ligado nos 5 V, ou o AMS1117 está sem contato |
| I2C não responde | pull-ups ligados nos 5 V, ou SDA e SCL trocados |
| Rádio só pega chiado | o cabo P2 não está plugado: sem ele não há antena |
| Temperatura não aparece | falta o pull-up de 4,7 k em D6 |
| Tudo funciona e depois para | contato frouxo na protoboard. Reespete os jumpers |

---

Durante a montagem, alimente pelo cabo USB do PC, não pela powerbank. Você precisa
do monitor serial, e o PC entrega corrente de sobra. A powerbank entra só no fim,
quando o aparelho já funciona e você quiser sair andando com ele.

Se, ao trocar para a powerbank, ela ligar e se apagar sozinha depois de uns segundos,
não é defeito: muitas powerbanks se desligam quando o consumo fica abaixo de 50 a
100 mA, dependendo do modelo, e o circuito sozinho puxa uns 60 mA. É para isso que
existem os dois resistores de 330 ohms no desenho, nas colunas 45 e 48, cada um
entre os 5 V e o terra. Em paralelo eles valem 165 ohms, puxam 30 mA a mais e
levam o total para uns 95 mA, que mantém a powerbank acordada.

Por que dois e não um de 150. Um resistor de 150 ohms em 5 V dissipa 0,167 W, que
são dois terços do limite de um componente de 1/4 de watt, dentro de uma caixa
fechada sem ventilação. Funciona, mas esquenta. Dividindo em dois, cada um fica
em 0,076 W. O efeito no circuito é o mesmo e o calor cai pela metade. Se você só
tiver o de 150, ele serve: só não deixe nada encostado nele.

A powerbank fica do lado de fora da caixa, presa com velcro adesivo no fundo. Assim você
liga a bateria sem abrir nada, troca de powerbank quando quiser, e a caixa fica menor e
mais leve. Uma cartela de velcro adesivo custa uns R$ 10 em papelaria.

---

> **O esquema completo de montagem é a parte 2 de `spirit-box-completo.pdf`.**
> São doze páginas com os desenhos da protoboard: a posição de cada peça por número de coluna,
> o mapa com todos os fios, a tabela das 44 ligações para ir riscando, quatro desenhos passo a passo
> (alimentação, rádio e display, sensores, cartão), a vista de cima da caixa com os entalhes, e a
> lista de erros comuns, mais uma página sobre gravar em campo e guardar o CSV. A última é deitada e maior: o painel com as fotos reais das peças
> sobre o desenho da protoboard. Este arquivo aqui continua valendo como roteiro do que fazer enquanto as
> peças não chegam; o PDF é o que você usa com a protoboard na mão.

## Montando dentro da caixa

Só faça isso depois que tudo estiver funcionando na mesa. A caixa é o último passo,
não o primeiro.

### A caixa escolhida

Caixa organizadora transparente de **20 × 12,5 × 7 cm**. Por dentro, com paredes de uns
2 mm, sobram cerca de 196 × 121 × 66 mm.

| peça | ocupa | sobra |
|---|---|---|
| protoboard deitada | 165 × 55 mm | 31 mm no comprimento, 66 na largura |
| OLED em pé na protoboard | 38 mm de altura | 28 mm |
| jumpers arqueados por cima | até 48 mm | 18 mm |

### Fixação

**A protoboard já vem com fita dupla-face na parte de baixo**, com um papel de proteção
para descolar. Mas não use ainda. Prefira dois quadrados de velcro adesivo, o mesmo da
powerbank: nas primeiras semanas você vai querer tirar a placa inteira da caixa para
mexer, e a dupla-face original não perdoa arrependimento.

Nada mais precisa de fixação. O Nano, o rádio, o display, o AMS1117 e os resistores estão
todos espetados na protoboard, e é ela que está presa na caixa.

**Sobre o display:** espetado na protoboard ele fica em pé, com a tela virada para o lado,
não para cima. Como essa caixa é transparente nas quatro laterais, você lê pela parede
lateral sem problema nenhum. Posicione a protoboard com o display voltado para a face que
você vai olhar. Não precisa de cabo extra nem de recorte na tampa.

### Os furos, sem furar

A maneira mais fácil não é fazer buraco no meio da parede — é cortar **entalhes na borda
de cima**, onde a tampa encaixa. Um entalhe em U, de uns 4 mm de largura e 4 mm de
profundidade, feito com estilete na espessura da borda. O fio passa por ali e a tampa
fecha por cima.

Isso evita o risco principal: esse plástico transparente é duro e quebradiço, e broca no
meio de uma parede lisa agarra e abre uma trinca que atravessa o painel inteiro.

São cinco entalhes:

| o que passa | onde deixar |
|---|---|
| cabo USB da powerbank | na borda mais próxima do conector do Nano |
| cabo P2 (é também a antena) | perto do jack do rádio |
| antena do REM | na ponta oposta à de FM |
| sonda do DS18B20 | em qualquer borda livre, longe das duas antenas |
| cabo P2 do rádio | perto do jack do módulo de rádio |

Faça os entalhes fundos o suficiente para o fio ficar abaixo da linha da borda. Se o fio
sobrar para cima, a tampa não encaixa nos cliques.

**Se preferir furo redondo de verdade**, aqueça um prego grosso no fogão segurando com
alicate e encoste devagar no plástico. Ele derrete um furo limpo e redondo, sem trincar,
que é como se faz quando não se tem ferro de solda. Janela aberta: o cheiro é forte.
Nunca use furadeira nessa caixa.

### Posicionamento dentro da caixa

Três regras, todas pelo mesmo motivo — ruído elétrico:

A **antena de EMF** fica o mais longe possível do cabo USB e da powerbank. Os dois são
fontes de ruído de 60 Hz e de chaveamento, e é exatamente isso que ela mede.

O **cabo P2**, que faz as vezes de antena de FM, sai por um lado e a **antena do REM**
pelo outro. O cabo é longo e capta de tudo; a antena do REM é sensível a qualquer
coisa que chegue perto dela.

A **sonda de temperatura** fica pendurada para fora, no ar da sala. Dentro da caixa ela
mede o calor do próprio Nano.
