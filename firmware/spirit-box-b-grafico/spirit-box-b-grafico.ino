/*
  Spirit box - configuracao B com display        VERSAO 2, pos-auditoria
  ------------------------------------------------------------------------
  Arduino Nano V3 + RDA5807M com jack P2 + caixa de som ativa + OLED
  SSD1306 0.96" I2C + DS18B20 + antena de EMF + antena capacitiva (REM).

  O radio varre a banda de FM sem parar e o audio sai pelo jack P2 do
  proprio modulo, direto para a caixa de som. Os sensores aparecem no
  display, cada um com o nome do que realmente mede.

  NENHUM SENSOR AQUI DETECTA ESPIRITO. O que cada linha mostra:
    S    - RSSI do canal, escala de 0 a 127 do proprio chip. "RF?" quer
           dizer que o radio nao respondeu no barramento I2C.
    EMF  - variacao pico a pico do campo eletrico captado por um fio.
           Fiacao da parede, fonte chaveada, celular, o seu proprio corpo.
    REM  - capacitancia da antena. Sobe quando um corpo se aproxima dela.
    TEMP - temperatura do ar no DS18B20.
    MOV  - infravermelho passivo, so se o PIR estiver habilitado abaixo.
  A frase do canto inferior direito e uma etiqueta sobre um limiar
  numerico, nada mais. Aproxime a propria mao da antena de REM e veja o
  numero subir: e a demonstracao mais barata de por que ela nao prova nada.

  BIBLIOTECAS (Gerenciador de Bibliotecas da IDE)
    U8g2                 - olikraus
    OneWire              - Paul Stoffregen
    DallasTemperature    - Miles Burton

  LIGACOES
    O RDA5807M e o OLED trabalham em 3.3 V. O DS18B20 vai nos 5 V. Sao
    dois barramentos: 5 V vindo do Nano e 3.3 V saindo do AMS1117, com os
    terras unidos num ponto so.

    I2C (radio + display)  SDA = A4, SCL = A5
                           pull-up de 4.7k de cada linha para 3.3 V
    Antena de FM           o proprio cabo P2; a placa nao tem pino de
                           antena. Sem o cabo plugado o radio parece morto.
    Audio                  cabo P2 do jack do modulo para a caixa de som
    Antena de EMF          fio de 15 cm em A0, com um resistor de 10k a
                           100k em serie entre o fio e o pino (protecao),
                           e tres resistores de 1 M em serie de A0 ao GND
    Antena capacitiva      resistor de 1 M entre D4 e D5, fio de 10 cm
                           espetado no lado do D5
    DS18B20                dado em D6, com 4.7k do dado ao 5 V. A placa
                           adaptadora de borne verde ja costuma trazer
                           esse resistor: confira antes de por outro.
    PIR HC-SR501           opcional, saida em D7, alimentado com 5 V

  As tres antenas interferem entre si e no proprio Arduino. Separe-as o
  maximo que a caixa permitir. REM disparando sozinho quase sempre e
  layout, nao evento.
*/

// ----------------------------------------------------------- configuracao

// PIR: deixe a linha comentada se voce nao tem o sensor. Comentada, o
// compilador remove todo o codigo do PIR e nao custa um byte de flash.
// A versao anterior tentava detectar o sensor sozinha lendo D7, o que nao
// funciona: pino sem nada ligado e PIR parado produzem o mesmo nivel.
//#define TEM_PIR

// Cartao microSD: mesma ideia. Comentada, a SdFat inteira fica de fora do
// binario e nao custa um byte. O modulo e o HW-125, ligado em D10 a D13.
//
// ATENCAO, MEDIDO EM 22/12/2026, NAO ESTIMADO: habilitar esta linha NAO
// cabe neste Nano junto com o display.
//   so TEM_PIR .................. 22.686 bytes (73%) flash, 1.041 RAM (50%)
//   com TEM_SD .................. 31.902 bytes (103%) flash  -> nao compila
//   com TEM_SD e a SdFat enxuta . 30.292 bytes (98%) flash, 1.719 RAM (84%)
// A versao enxuta exige editar SdFatConfig.h da biblioteca
// (USE_LONG_FILE_NAMES 0 e ENABLE_DEDICATED_SPI 0), o que se perde em cada
// atualizacao, e deixa so 329 bytes para pilha e variaveis locais. Isso nao
// e margem segura: estouro de pilha num AVR corrompe variavel global em
// silencio, sem travar. O gargalo e o buffer de setor de 512 bytes que a
// SdFat precisa manter, e nao ha como reduzi-lo.
//
// O codigo abaixo fica no arquivo, pronto, para o dia em que a gravacao
// rodar numa placa com mais memoria. No analisador-fm.ino, que e pequeno,
// a mesma biblioteca cabe folgada: 17.360 bytes (56%) e 1.100 de RAM.
//#define TEM_SD

#include <Wire.h>
#include <U8g2lib.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#ifdef TEM_SD
#include <SdFat.h>
#endif

// Grade brasileira: emissoras nos decimos impares, 87.9 a 107.9.
// CHAN = (MHz - 87.0) * 10. Ver a explicacao longa em spirit-box-b.ino.
const uint16_t CHAN_MIN  = 9;    //  87.9 MHz
const uint16_t CHAN_MAX  = 209;  // 107.9 MHz
const uint8_t  CHAN_STEP = 2;    // 200 kHz
const uint16_t DWELL_MS  = 120;  // tempo em cada canal

const uint8_t VOLUME = 15;       // 0 a 15

// Acima destes desvios a frase na tela vira "ha espirito". Nao e veredito
// de nada: e o aviso de que um dos dois sensores saiu da propria linha de
// base. A banda morta da deriva e 6 no EMF e 10 no REM, entao estes ficam
// no dobro.
//
// O valor do REM AINDA PRECISA SER MEDIDO. A conta diz que a faixa util
// deve ficar perto de 60 contagens com a leitura nova, mas isso depende do
// comprimento do fio e da propria protoboard. Na primeira vez que ligar,
// olhe as linhas que comecam com # no monitor serial: elas trazem a base
// medida e as instrucoes para ajustar este numero com dado real.
const int16_t LIMIAR_EMF = 12;
const int16_t LIMIAR_REM = 15;

// ----------------------------------------------------------------- pinos

const uint8_t PIN_EMF     = A0;
const uint8_t PIN_REM_OUT = 4;   // PD4
const uint8_t PIN_REM_IN  = 5;   // PD5
const uint8_t PIN_DS18B20 = 6;
#ifdef TEM_PIR
const uint8_t PIN_PIR     = 7;
#endif

// Mascara da porta para a leitura rapida do REM. Se mudar PIN_REM_IN de
// pino, mude isto junto: PD0 a PD7 valem para D0 a D7.
#define REM_IN_BIT _BV(PD5)

// Modo pagina: usa cerca de 128 bytes de RAM em vez dos 1024 do buffer
// cheio. No Nano, com as outras bibliotecas, o buffer cheio nao cabe.
U8G2_SSD1306_128X64_NONAME_1_HW_I2C tela(U8G2_R0, U8X8_PIN_NONE);

OneWire barramento(PIN_DS18B20);
DallasTemperature termometro(&barramento);

#define RDA_SEQ_ADDR ((uint8_t)0x10)  // escrita em 0x02; leitura em 0x0A

// ----------------------------------------------------------------- estado

uint16_t canal = CHAN_MIN;
bool     radioOk = false;      // o radio respondeu na ultima escrita?
int16_t  rssi = -1;            // -1 = sem leitura valida

float baseEmf = 0, baseRem = 0;
bool  temTermometro = false;

float    tempC = 0;
uint16_t emf = 0, rem = 0;
int16_t  dEmf = 0, dRem = 0;
#ifdef TEM_PIR
bool movimento = false;
#endif

// ------------------------------------------------------------------ radio

// Devolve o codigo do Wire: 0 = sucesso, 2 = ninguem respondeu no endereco.
// A versao anterior descartava esse retorno, entao um radio desligado do
// barramento passava despercebido e a tela continuava mostrando
// frequencias como se tudo estivesse bem. Achado F1 da auditoria.
uint8_t rdaWrite(uint16_t r02, uint16_t r03, uint16_t r04, uint16_t r05) {
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(r02 >> 8); Wire.write(r02 & 0xFF);
  Wire.write(r03 >> 8); Wire.write(r03 & 0xFF);
  Wire.write(r04 >> 8); Wire.write(r04 & 0xFF);
  Wire.write(r05 >> 8); Wire.write(r05 & 0xFF);
  return Wire.endTransmission();
}

// A leitura sequencial devolve 0x0A e depois 0x0B.
// Confere quantos bytes chegaram antes de montar os valores. Sem essa
// conferencia, Wire.read() devolve -1 com o buffer vazio e os dois
// registradores viram 0xFFFF, o que o resto do codigo leria como sinal
// maximo. Achado G1 da auditoria, que valia para o analisador mas a causa
// e a mesma aqui.
bool rdaRead(uint16_t &r0A, uint16_t &r0B) {
  if (Wire.requestFrom(RDA_SEQ_ADDR, (uint8_t)4) != (uint8_t)4) return false;
  r0A  = ((uint16_t)(uint8_t)Wire.read()) << 8; r0A |= (uint8_t)Wire.read();
  r0B  = ((uint16_t)(uint8_t)Wire.read()) << 8; r0B |= (uint8_t)Wire.read();
  return true;
}

void sintoniza(uint16_t c) {
  // 0xC005 = saida ativa (DHIZ), sem mute (DMUTE), NEW_METHOD, ENABLE,
  //          CLK_MODE 000 para o cristal de 32.768 kHz do modulo.
  // r03: canal nos bits 15:6, TUNE no bit 4, BAND 00 (87-108 MHz) e
  //      SPACE 00 (100 kHz) ficam em zero de proposito.
  // r04 = 0x0000 deixa o SOFTMUTE desligado tambem de proposito: e o
  //      chiado do canal fraco que o aparelho precisa produzir.
  // r05: 0x88C0 poe LNA_PORT_SEL em 11, que e o que faz a entrada de radio
  //      usar a linha de audio como antena. E por isso que o cabo P2
  //      precisa estar plugado.
  radioOk = (rdaWrite(0xC005, (c << 6) | 0x0010,
                      0x0000, 0x88C0 | (VOLUME & 0x0F)) == 0);
}

void leRssi() {
  uint16_t r0A, r0B;
  if (radioOk && rdaRead(r0A, r0B)) rssi = (r0B >> 9) & 0x7F;
  else                              rssi = -1;
}

// --------------------------------------------------------------- sensores

// 192 leituras de ~104 us dao uma janela de ~20 ms, que cobre um ciclo
// inteiro da rede (16,7 ms em 60 Hz). A versao anterior fazia 64 leituras,
// ou seja 6,7 ms, menos da metade do ciclo: o valor dependia de onde na
// senoide a amostragem tinha comecado, e duas medidas seguidas do mesmo
// campo davam numeros muito diferentes. Achado F2.
//
// Usa pico a pico em vez de pico. Numa entrada com 3 M para o terra o
// nivel DC passeia sozinho; a diferenca entre maximo e minimo nao passeia.
const uint8_t EMF_AMOSTRAS = 192;

uint16_t leEmf() {
  uint16_t maximo = 0, minimo = 1023;
  for (uint8_t i = 0; i < EMF_AMOSTRAS; i++) {
    const uint16_t v = analogRead(PIN_EMF);
    if (v > maximo) maximo = v;
    if (v < minimo) minimo = v;
  }
  return maximo - minimo;
}

// Mede quantas voltas a entrada leva para subir atraves do resistor de
// 1 M. Um corpo perto da antena aumenta a capacitancia e o tempo sobe.
//
// A leitura do pino e feita direto na porta em vez de digitalRead(). O
// digitalRead do Arduino leva cerca de 4 us por chamada, e com o circuito
// de 1 M carregando uns 25 pF a subida inteira dura cerca de 23 us: a
// faixa util cabia em cinco contagens, e nenhum limiar fazia sentido em
// cima disso. Lendo PIND direto o laco cai para ~0,35 us por volta e a
// mesma faixa passa a valer mais de cinquenta contagens. Achado F4.
uint16_t leRem() {
  uint32_t soma = 0;
  for (uint8_t amostra = 0; amostra < 4; amostra++) {
    pinMode(PIN_REM_IN, INPUT);
    digitalWrite(PIN_REM_OUT, LOW);
    delayMicroseconds(50);

    uint16_t ciclos = 0;
    digitalWrite(PIN_REM_OUT, HIGH);
    while (!(PIND & REM_IN_BIT) && ciclos < 20000) ciclos++;
    soma += ciclos;

    digitalWrite(PIN_REM_OUT, LOW);
    pinMode(PIN_REM_IN, OUTPUT);     // descarrega a antena
    digitalWrite(PIN_REM_IN, LOW);
    delayMicroseconds(50);
  }
  return soma / 4;
}

// O DS18B20 devolve -127 quando some do barramento e 85.0 quando a
// conversao nao terminou (85 e o valor de reset do registrador). Os dois
// sao defeito, nao temperatura. A versao anterior mostrava os dois na tela
// como se fossem leitura boa. Achado F10.
bool tempValida(float t) {
  return t > -50.0 && t < 84.0;
}

// ---------------------------------------------------------- linha de base
// Numero cru de EMF e REM nao significa nada: depende do fio, da sala e da
// umidade. O que importa e o desvio em relacao ao ambiente. A base e
// medida na partida e depois acompanha a deriva lenta, mas so quando a
// leitura esta calma, para que um evento real nao seja absorvido por ela.

void atualizaBase() {
  if (abs(dEmf) < 6)  baseEmf = baseEmf * 0.99 + emf * 0.01;
  if (abs(dRem) < 10) baseRem = baseRem * 0.99 + rem * 0.01;
}

// Tres segundos, com contagem na tela. A versao anterior levava 0,44 s:
// a mensagem "fique longe da antena" sumia antes de voce conseguir reagir,
// e uma base tao curta de um detector de pico e ruidosa. Achado F8.
void calibra() {
  uint32_t somaE = 0, somaR = 0;
  const uint8_t N = 24;              // 24 x ~125 ms = ~3 s

  for (uint8_t i = 0; i < N; i++) {
    const uint8_t falta = ((N - i) * 3 + N - 1) / N;   // 3..1 segundos
    tela.firstPage();
    do {
      tela.setFont(u8g2_font_6x10_tr);
      tela.drawStr(0, 20, "calibrando...");
      tela.drawStr(0, 34, "fique longe das antenas");
      tela.setCursor(0, 50); tela.print(falta); tela.print('s');
    } while (tela.nextPage());

    somaE += leEmf();
    somaR += leRem();
  }
  baseEmf = somaE / (float)N;
  baseRem = somaR / (float)N;
}

// ---------------------------------------------------------------- display

void barra(uint8_t x, uint8_t y, int16_t valor, int16_t escala) {
  const uint8_t largura = 52;
  int16_t n = (int32_t)abs(valor) * largura / escala;
  if (n > largura) n = largura;
  tela.drawFrame(x, y, largura, 7);
  if (n > 0) tela.drawBox(x, y, n, 7);
}

void desenha() {
  tela.firstPage();
  do {
    const uint16_t decimos = 870 + canal;

    tela.setFont(u8g2_font_profont17_tr);
    tela.setCursor(0, 14);
    tela.print(decimos / 10); tela.print('.'); tela.print(decimos % 10);

    tela.setFont(u8g2_font_5x7_tf);
    tela.drawStr(58, 13, "MHz");

    // Forca do sinal, ou o aviso de que o radio nao respondeu.
    tela.setCursor(88, 13);
    if (rssi >= 0) { tela.print('S'); tela.print(rssi); }
    else           tela.print(F("RF?"));

    tela.drawHLine(0, 18, 128);

    tela.drawStr(0, 29, "EMF");
    barra(22, 23, dEmf, 60);
    tela.setCursor(80, 29); tela.print(dEmf);

    tela.drawStr(0, 41, "REM");
    barra(22, 35, dRem, 120);
    tela.setCursor(80, 41); tela.print(dRem);

    if (!temTermometro) {
      tela.drawStr(0, 53, "TEMP --");
    } else if (tempValida(tempC)) {
      tela.setCursor(0, 53);
      tela.print(F("TEMP ")); tela.print(tempC, 1); tela.print(F(" C"));
    } else {
      tela.drawStr(0, 53, "TEMP erro");
    }

#ifdef TEM_PIR
    tela.drawStr(0, 63, movimento ? "MOV  SIM" : "MOV  nao");
#endif

    const bool presenca = (abs(dEmf) >= LIMIAR_EMF) || (abs(dRem) >= LIMIAR_REM);
    const char *frase = presenca ? "há espírito" : "não há espírito";
    tela.drawUTF8(128 - tela.getUTF8Width(frase), 63, frase);
  } while (tela.nextPage());
}

// --------------------------------------------------------- ciclo principal

uint32_t tRadio = 0, tSensor = 0, tTela = 0, tTemp = 0;

#ifdef TEM_SD
// SdFat32 e File32 de proposito, nao SdFat e File: as classes genericas
// arrastam o suporte a exFAT junto e nao sobra flash para isso.
const uint8_t PIN_SD_CS = 10;          // MOSI D11, MISO D12, SCK D13
SdFat32 cartao;
File32  registro;
bool    gravando = false;
uint8_t linhasDesdeSync = 0;
#endif

// Uma funcao so, recebendo Print por referencia, serve para a serial e
// para o arquivo. Escrever duas versoes dobraria o custo em flash.
void emiteCsv(Print &s, uint32_t agora) {
  const uint16_t decimos = 870 + canal;
  s.print(agora);                            // ms desde que ligou
  s.print(',');
  s.print(decimos / 10); s.print('.'); s.print(decimos % 10);
  s.print(','); s.print(rssi);               // -1 = radio nao respondeu
  s.print(','); s.print(emf);
  s.print(','); s.print(dEmf);
  s.print(','); s.print(rem);
  s.print(','); s.print(dRem);
  s.print(',');
  if (temTermometro && tempValida(tempC)) s.print(tempC, 1);
  s.print(',');
#ifdef TEM_PIR
  s.println(movimento ? 1 : 0);
#else
  s.println(-1);                             // -1 = PIR desabilitado
#endif
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_REM_OUT, OUTPUT);
#ifdef TEM_PIR
  pinMode(PIN_PIR, INPUT);
#endif

  Wire.begin();
  // Se um dos modulos travar o barramento com SDA preso em nivel baixo, a
  // biblioteca Wire fica presa para sempre e o aparelho congela. Com o
  // timeout ela desiste em 25 ms e reseta o barramento. Achado F9.
  Wire.setWireTimeout(25000, true);
  // Desliga os pull-ups internos de 5 V: o barramento e de 3.3 V e o radio
  // nao tolera mais que isso. Tem que vir depois de Wire.begin().
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);

  tela.begin();

  Wire.beginTransmission(RDA_SEQ_ADDR);     // soft reset do radio
  Wire.write(0x00); Wire.write(0x02);
  Wire.endTransmission();
  delay(50);
  sintoniza(canal);

  termometro.begin();
  temTermometro = termometro.getDeviceCount() > 0;
  if (temTermometro) {
    // 12 bits: passo de 0,0625 C, contra 0,5 C dos 9 bits da versao
    // anterior. A conversao demora 750 ms em vez de 94 ms, mas como a
    // leitura e assincrona isso nao trava nada: o loop le a conversao
    // anterior e dispara a proxima.
    termometro.setResolution(12);
    termometro.setWaitForConversion(false);
    termometro.requestTemperatures();
  }

  calibra();

  // Diagnostico da partida. As linhas com # na frente sao comentario para
  // planilha e nao atrapalham a importacao do CSV.
#ifdef TEM_SD
  if (cartao.begin(PIN_SD_CS, SD_SCK_MHZ(8))) {
    // Procura o primeiro LOGnnn.CSV livre, para nao sobrescrever sessao
    // anterior. Nomes 8.3 porque nome longo custa flash a toa.
    char nome[] = "LOG000.CSV";
    for (uint16_t i = 0; i < 1000; i++) {
      nome[3] = '0' + (i / 100);
      nome[4] = '0' + ((i / 10) % 10);
      nome[5] = '0' + (i % 10);
      if (!cartao.exists(nome)) break;
    }
    gravando = registro.open(nome, O_WRONLY | O_CREAT | O_TRUNC);
    Serial.print(F("# cartao: "));
    Serial.println(gravando ? nome : "nao abriu o arquivo");
  } else {
    Serial.println(F("# cartao: NAO INICIALIZOU"));
  }
#endif

  Serial.println();
  Serial.print(F("# radio I2C: "));
  Serial.println(radioOk ? F("ok") : F("NAO RESPONDEU"));
  Serial.print(F("# DS18B20: "));
  Serial.println(temTermometro ? F("ok") : F("ausente"));
  Serial.print(F("# base emf="));  Serial.print(baseEmf, 1);
  Serial.print(F("  base rem=")); Serial.println(baseRem, 1);
  Serial.println(F("# AJUSTE DO LIMIAR: aproxime a mao da antena de REM e"));
  Serial.println(F("# veja ate quanto d_rem sobe. Ponha LIMIAR_REM em cerca"));
  Serial.println(F("# da metade desse pico. Mesma coisa para o EMF."));
  Serial.println(F("ms,mhz,rssi,emf,d_emf,rem,d_rem,tempC,mov"));
#ifdef TEM_SD
  if (gravando) {
    registro.println(F("ms,mhz,rssi,emf,d_emf,rem,d_rem,tempC,mov"));
    registro.sync();
  }
#endif
}

void loop() {
  const uint32_t agora = millis();

  if (agora - tRadio >= DWELL_MS) {
    tRadio = agora;
    canal += CHAN_STEP;
    if (canal > CHAN_MAX) canal = CHAN_MIN;
    sintoniza(canal);
  }

  if (agora - tSensor >= 200) {
    tSensor = agora;

    emf = leEmf();
    rem = leRem();
    dEmf = (int16_t)(emf - baseEmf);
    dRem = (int16_t)(rem - baseRem);
#ifdef TEM_PIR
    movimento = digitalRead(PIN_PIR) == HIGH;
#endif
    leRssi();
    atualizaBase();

    emiteCsv(Serial, agora);
#ifdef TEM_SD
    if (gravando) {
      emiteCsv(registro, agora);
      // sync() e o que realmente grava no cartao e atualiza a FAT. Custa
      // caro, entao so a cada 50 linhas, uns 10 segundos. Tirar o cartao
      // sem desligar perde no maximo esse tanto.
      if (++linhasDesdeSync >= 50) {
        linhasDesdeSync = 0;
        registro.sync();
      }
    }
#endif
  }

  if (temTermometro && agora - tTemp >= 1000) {
    tTemp = agora;
    tempC = termometro.getTempCByIndex(0);
    termometro.requestTemperatures();
  }

  if (agora - tTela >= 250) {
    tTela = agora;
    desenha();
  }
}
