/*
  Analisador de ocupacao de FM com RDA5807M      VERSAO 2, pos-auditoria
  ------------------------------------------------------------------------
  Mesma montagem da spirit box. A caixa de som pode ficar ligada ou nao: o
  sketch mantem o audio em mute, porque aqui o que interessa e a medida.

  O que ele faz: varre 87.0 - 108.0 MHz de 100 em 100 kHz, e em cada canal
  le tres coisas do chip:
    RSSI     - forca do sinal, escala de 0 a 127 do proprio RDA5807M
    FM_TRUE  - o chip considera que ali existe uma emissora de verdade
    STEREO   - o canal esta sendo recebido em estereo

  A saida sai em CSV no monitor serial (115200), pronta para colar em
  planilha, mais um grafico de barras em texto e um resumo no fim.

  COMO DISPARAR UMA VARREDURA NOVA
  Encoste a ponta de um jumper entre D2 e o terra. O pino esta com pull-up
  interno, entao nao precisa de botao nem de resistor. Se voce tiver um
  botao, ligue entre D2 e GND que funciona igual.

  USO PARA O TESTE DE BLINDAGEM
  Rode uma varredura fora da blindagem, outra dentro, e compare os resumos.
  Para a comparacao valer, tres coisas precisam ser verdade:
    1. O cabo P2 e a antena. Se ele mudar de posicao ou de dobra entre as
       duas varreduras, a diferenca medida e a do cabo, nao a da blindagem.
    2. A dispersao media, que o resumo imprime, precisa ser pequena perto
       da diferenca que voce quer medir. Se a dispersao for 8 e a queda for
       10, a medida nao sustenta conclusao nenhuma.
    3. O radio precisa estar respondendo. Isso o sketch agora confere.
  A metrica mais robusta e o numero de canais com FM_TRUE, que e uma
  decisao do proprio chip, mais estavel que o RSSI cru.

  SOBRE A ESCALA
  O RSSI do RDA5807M e um numero relativo de 0 a 127, nao e dBm calibrado.
  Diferenca de RSSI nao converte em dB de atenuacao. Serve para comparar
  canais entre si e a mesma faixa antes e depois de uma blindagem. Nao
  serve como medida absoluta de potencia.
*/

#include <Wire.h>

#define RDA_SEQ_ADDR ((uint8_t)0x10)  // escrita em 0x02; leitura em 0x0A

const uint8_t PIN_START = 2;    // jumper ou botao para o terra
const uint8_t PIN_LED   = 13;   // LED da propria placa
// Atencao para o futuro: D13 tambem e o SCK do SPI. Se um dia o modulo de
// cartao SD entrar neste sketch, este LED tem que sair, senao o
// digitalWrite fica chutando a linha de clock do cartao.

const uint16_t CHAN_MIN  = 0;    //  87.0 MHz
const uint16_t CHAN_MAX  = 210;  // 108.0 MHz
const uint8_t  CHAN_STEP = 1;    // 100 kHz

// Quantas leituras de RSSI por canal. A mediana de tres e bem mais estavel
// que uma leitura so, e a diferenca entre a maior e a menor vira a medida
// de dispersao que o resumo imprime. Achado G4: o tempo de estabilizacao
// do RSSI nao e especificado no datasheet, entao a repetibilidade precisa
// ser medida, nao presumida.
const uint8_t LEITURAS_POR_CANAL = 3;

// Acima deste RSSI o canal entra no resumo como ocupado, mesmo sem
// FM_TRUE. Numero arbitrario: a escala de 0 a 127 nao tem mapeamento
// conhecido para dBm. O resumo agora imprime tambem o RSSI minimo da
// varredura, que e o piso de ruido de fato. Se o minimo vier perto ou
// acima deste valor, suba este numero. Achado G3.
const uint8_t RSSI_PISO = 25;

uint16_t varredura = 0;

// 0x8005 = DHIZ ligado, DMUTE em 0 (mudo), NEW_METHOD, ENABLE.
const uint16_t R02_MUDO = 0x8005;
const uint16_t R04_BASE = 0x0000;
const uint16_t R05_BASE = 0x88C0;   // LNA nas duas entradas, volume 0

// Devolve o codigo do Wire: 0 = sucesso, 2 = ninguem no endereco.
uint8_t rdaWrite(uint16_t r02, uint16_t r03, uint16_t r04, uint16_t r05) {
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(r02 >> 8); Wire.write(r02 & 0xFF);
  Wire.write(r03 >> 8); Wire.write(r03 & 0xFF);
  Wire.write(r04 >> 8); Wire.write(r04 & 0xFF);
  Wire.write(r05 >> 8); Wire.write(r05 & 0xFF);
  return Wire.endTransmission();
}

// A leitura sequencial devolve 0x0A, depois 0x0B. Sao os dois que
// interessam.
//
// ESTE ERA O DEFEITO MAIS GRAVE DO PROJETO. A versao anterior nao conferia
// quantos bytes tinham chegado. Com o radio fora do barramento,
// Wire.read() devolve -1, os dois registradores viravam 0xFFFF, e dai:
// o bit STC aparecia ligado, o RSSI saia 0x7F que e 127, o maximo da
// escala, e FM_TRUE e STEREO davam positivo. Resultado: uma varredura
// inteira voltava com 211 emissoras em estereo e sinal maximo, e o resumo
// declarava sucesso. A falha apontava na direcao do sucesso, que e o pior
// tipo: um erro que trava, voce percebe. Achado G1.
bool rdaRead(uint16_t &reg0A, uint16_t &reg0B) {
  if (Wire.requestFrom(RDA_SEQ_ADDR, (uint8_t)4) != (uint8_t)4) return false;
  reg0A  = ((uint16_t)(uint8_t)Wire.read()) << 8; reg0A |= (uint8_t)Wire.read();
  reg0B  = ((uint16_t)(uint8_t)Wire.read()) << 8; reg0B |= (uint8_t)Wire.read();
  return true;
}

// Resultado da sintonia. Sao constantes e nao enum de proposito: a IDE
// gera os prototipos das funcoes no topo do arquivo, antes das suas
// declaracoes, e um tipo proprio aqui quebraria a compilacao.
const uint8_t SINT_OK = 0, SINT_TIMEOUT = 1, SINT_SEM_RADIO = 2;

// Sintoniza e espera o chip avisar que terminou (STC, bit 14 de 0x0A).
uint8_t sintoniza(uint16_t canal) {
  if (rdaWrite(R02_MUDO, (canal << 6) | 0x0010, R04_BASE, R05_BASE) != 0)
    return SINT_SEM_RADIO;

  // Subtracao em vez de soma: millis() + 120 da a volta perto do estouro
  // de 49,7 dias e o laco sairia na hora com timeout falso. Achado G2.
  const uint32_t inicio = millis();
  uint16_t r0A, r0B;
  while (millis() - inicio < 120) {
    if (!rdaRead(r0A, r0B)) return SINT_SEM_RADIO;
    if (r0A & 0x4000) {                                      // STC
      if (rdaWrite(R02_MUDO, (canal << 6), R04_BASE, R05_BASE) != 0)
        return SINT_SEM_RADIO;                               // limpa TUNE
      return SINT_OK;
    }
    delay(2);
  }
  return SINT_TIMEOUT;
}

void barra(uint8_t rssi) {
  const uint8_t n = rssi / 4;               // 0..31 colunas
  for (uint8_t i = 0; i < n; i++) Serial.write('#');
}

void imprimeFreq(uint16_t canal) {
  const uint16_t decimos = 870 + canal;     // em decimos de MHz
  Serial.print(decimos / 10); Serial.write('.'); Serial.print(decimos % 10);
}

// Confere se o radio esta vivo antes de gastar treze segundos varrendo.
bool radioPresente() {
  if (rdaWrite(R02_MUDO, 0x0000, R04_BASE, R05_BASE) != 0) return false;
  uint16_t r0A, r0B;
  return rdaRead(r0A, r0B);
}

void varre() {
  varredura++;

  Serial.println();
  Serial.print(F("=== varredura ")); Serial.print(varredura);
  Serial.println(F(" ==="));

  if (!radioPresente()) {
    Serial.println(F("ERRO: o radio nao respondeu no barramento I2C."));
    Serial.println(F("Confira: VCC do radio nos 3,3 V e nao nos 5 V;"));
    Serial.println(F("SDA em A4, SCL em A5; os dois terras unidos;"));
    Serial.println(F("os pull-ups de 4,7k indo para 3,3 V."));
    Serial.println(F("Varredura cancelada. Nenhum numero abaixo seria real."));
    return;
  }

  Serial.println(F("mhz,rssi,fm_true,estereo,dispersao"));

  uint16_t emissoras = 0;
  uint16_t ocupados  = 0;
  uint16_t falhas    = 0;
  uint32_t soma      = 0;
  uint32_t somaDisp  = 0;
  uint16_t contagem  = 0;
  uint8_t  rssiMax   = 0;
  uint8_t  rssiMin   = 127;
  uint16_t canalMax  = CHAN_MIN;

  for (uint16_t canal = CHAN_MIN; canal <= CHAN_MAX; canal += CHAN_STEP) {
    digitalWrite(PIN_LED, HIGH);

    const uint8_t s = sintoniza(canal);
    if (s == SINT_SEM_RADIO) {
      Serial.println(F("ERRO: o radio parou de responder no meio da varredura."));
      Serial.println(F("Quase sempre e contato frouxo na protoboard."));
      digitalWrite(PIN_LED, LOW);
      return;
    }
    if (s == SINT_TIMEOUT) {
      imprimeFreq(canal);
      Serial.println(F(",,timeout,,"));
      falhas++;
      digitalWrite(PIN_LED, LOW);
      continue;
    }

    delay(12);                               // deixa o RSSI assentar

    // Tres leituras: mediana para o valor, maior menos menor para a
    // dispersao. Sem isso nao ha como saber se uma diferenca entre duas
    // varreduras e a blindagem ou e o proprio ruido da medida.
    uint8_t v[LEITURAS_POR_CANAL];
    bool    fmTrue = false, estereo = false;
    bool    leuTudo = true;

    for (uint8_t i = 0; i < LEITURAS_POR_CANAL; i++) {
      uint16_t r0A, r0B;
      if (!rdaRead(r0A, r0B)) { leuTudo = false; break; }
      v[i] = (r0B >> 9) & 0x7F;
      if (i == 0) {                          // flags da primeira leitura
        fmTrue  = r0B & 0x0100;
        estereo = r0A & 0x0400;
      }
      if (i + 1 < LEITURAS_POR_CANAL) delay(3);
    }
    if (!leuTudo) {
      Serial.println(F("ERRO: leitura I2C incompleta. Varredura cancelada."));
      digitalWrite(PIN_LED, LOW);
      return;
    }

    uint8_t menor = v[0], maior = v[0];
    for (uint8_t i = 1; i < LEITURAS_POR_CANAL; i++) {
      if (v[i] < menor) menor = v[i];
      if (v[i] > maior) maior = v[i];
    }
    // Mediana de tres sem ordenar: a soma menos os extremos.
    uint16_t total = 0;
    for (uint8_t i = 0; i < LEITURAS_POR_CANAL; i++) total += v[i];
    const uint8_t rssi = (LEITURAS_POR_CANAL == 3)
                       ? (uint8_t)(total - menor - maior)
                       : (uint8_t)(total / LEITURAS_POR_CANAL);
    const uint8_t disp = maior - menor;

    imprimeFreq(canal);
    Serial.print(',');  Serial.print(rssi);
    Serial.print(',');  Serial.print(fmTrue  ? 1 : 0);
    Serial.print(',');  Serial.print(estereo ? 1 : 0);
    Serial.print(',');  Serial.print(disp);
    Serial.print(F("  "));
    barra(rssi);
    Serial.println();

    if (fmTrue) emissoras++;
    if (rssi >= RSSI_PISO) ocupados++;
    if (rssi > rssiMax) { rssiMax = rssi; canalMax = canal; }
    if (rssi < rssiMin) rssiMin = rssi;
    soma     += rssi;
    somaDisp += disp;
    contagem++;

    digitalWrite(PIN_LED, LOW);
  }

  Serial.println(F("--- resumo ---"));
  Serial.print(F("emissoras (FM_TRUE): ")); Serial.println(emissoras);
  Serial.print(F("canais acima do piso ")); Serial.print(RSSI_PISO);
  Serial.print(F(": ")); Serial.println(ocupados);
  Serial.print(F("rssi medio: "));
  Serial.println(contagem ? (soma / contagem) : 0);
  Serial.print(F("rssi minimo (piso de ruido real): "));
  Serial.println(contagem ? rssiMin : 0);
  Serial.print(F("rssi maximo: ")); Serial.print(rssiMax);
  Serial.print(F(" em ")); imprimeFreq(canalMax); Serial.println(F(" MHz"));
  Serial.print(F("dispersao media entre leituras: "));
  Serial.println(contagem ? (somaDisp / (float)contagem) : 0.0, 2);
  Serial.print(F("canais com timeout: ")); Serial.println(falhas);
  Serial.println(F("Compare duas varreduras so se a dispersao media for"));
  Serial.println(F("pequena perto da diferenca que voce quer medir."));
  Serial.println(F("Encoste um jumper entre D2 e GND para repetir."));
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_START, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);

  Wire.begin();
  Wire.setWireTimeout(25000, true);   // nao trava se o barramento prender
  digitalWrite(SDA, LOW);             // sem pull-up interno de 5 V
  digitalWrite(SCL, LOW);

  Wire.beginTransmission(RDA_SEQ_ADDR);     // soft reset
  Wire.write(0x00); Wire.write(0x02);
  Wire.endTransmission();
  delay(50);

  rdaWrite(R02_MUDO, 0x0000, R04_BASE, R05_BASE);
  delay(100);

  Serial.println(F("Analisador de ocupacao de FM. 87.0 - 108.0 MHz, passo 100 kHz."));
  varre();
}

void loop() {
  if (digitalRead(PIN_START) == LOW) {
    delay(50);                               // debounce
    if (digitalRead(PIN_START) == LOW) {
      while (digitalRead(PIN_START) == LOW) delay(10);
      varre();
    }
  }
}

/*
  NOTA SOBRE A ANTENA
  Este sketch mantem o audio em mute, mas o cabo P2 precisa estar plugado
  mesmo assim. O modulo RDA5807M com jack nao tem pino de antena: a entrada
  de radio fica ligada na linha de saida de audio, e o cabo e que funciona
  como antena. Sem cabo nao ha antena, e a varredura inteira volta com RSSI
  baixo. Isso e facil de confundir com modulo defeituoso. Com a conferencia
  de I2C que esta versao faz, pelo menos da para separar as duas coisas: se
  o radio responde mas o RSSI e baixo em toda a faixa, o problema e antena.
*/
