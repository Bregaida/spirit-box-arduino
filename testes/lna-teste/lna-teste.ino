/*
  Teste do LNA_PORT_SEL - RDA5807M
  ---------------------------------------------------------------------
  A PERGUNTA QUE ESTE SKETCH RESPONDE

  O registrador 0x05 tem, nos bits 7:6, o campo LNA_PORT_SEL, que escolhe
  por qual porta de entrada o chip ouve o radio:

      0xC0 = 11 = as duas portas     <- o que o aparelho usa hoje
      0x80 = 10 = so a porta LNAP
      0x40 = 01 = so a porta LNAN

  A sugestao que recebi foi trocar 0xC0 por 0x80, com a justificativa de "direcionar
  todo o ganho para o pino de antena do jack P2". O problema e que este
  modulo NAO TEM pino de antena: sao quatro pinos, SDA, SCL, VCC e GND.
  A antena e o proprio cabo de audio do P2. Em qual das duas portas esse
  cabo esta ligado nesta placa, eu nao sei, e nao da para descobrir no
  papel. Se for na porta errada, 0x80 desliga a antena.

  Entao este programa mede, em vez de discutir.

  O QUE ELE FAZ

  Fica parado em quatro canais conhecidos, medidos na varredura de hoje:

      96.1 MHz  deu RSSI 43
      97.1 MHz  deu RSSI 27, marcada como emissora estereo
     101.1 MHz  deu RSSI 28, marcada como emissora estereo
      96.5 MHz  deu RSSI 22

  Para cada canal ele mede a forca do sinal com os tres valores de LNA,
  oito leituras cada, e tira a media. Repete a tabela inteira tres vezes,
  para voce ver se o resultado se mantem ou se esta pulando.

  No fim imprime o veredito: qual valor somou mais sinal.

  COMO USAR O RESULTADO

  Pegue o vencedor e ponha na linha 218 do spirit-box-b.ino:

      #define RADIO_LNA 0xC0

  Se 0xC0 ganhar, nao mude nada: o aparelho ja esta no melhor ajuste.

  O cabo P2 PRECISA estar plugado no radio durante o teste, porque ele e
  a antena. Sem ele os tres valores vao dar quase zero e o teste nao
  significa nada.

  Hardware: so o radio. SDA = A4, SCL = A5, VCC = 3,3 V, GND, e os dois
  resistores de 4,7 k para os 3,3 V. Monitor serial a 115200.
*/

#include <Wire.h>

#define RDA_SEQ_ADDR ((uint8_t)0x10)
#define RDA_IDX_ADDR ((uint8_t)0x11)

const uint8_t VOLUME = 15;

// R02 igual ao do firmware hoje: 0xC005 com o bit 13 ligado, que e o
// MONO. Testar com o mesmo registrador que o aparelho usa de verdade,
// senao o numero medido aqui nao vale para la.
const uint16_t R02 = 0xE005;

const uint8_t  LNA[3]    = { 0xC0, 0x80, 0x40 };
const uint16_t CANAL[4]  = { 91, 101, 141, 95 };   // 96.1 97.1 101.1 96.5
const uint8_t  N_LNA     = 3;
const uint8_t  N_CANAL   = 4;
const uint8_t  N_LEITURA = 8;
const uint8_t  N_PASSADA = 3;

bool     radioOk = false;
uint16_t soma[3] = { 0, 0, 0 };

uint8_t rdaWrite(uint16_t r02, uint16_t r03, uint16_t r04, uint16_t r05) {
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(r02 >> 8); Wire.write(r02 & 0xFF);
  Wire.write(r03 >> 8); Wire.write(r03 & 0xFF);
  Wire.write(r04 >> 8); Wire.write(r04 & 0xFF);
  Wire.write(r05 >> 8); Wire.write(r05 & 0xFF);
  return Wire.endTransmission();
}

bool rdaRead(uint16_t &r0A, uint16_t &r0B) {
  if (Wire.requestFrom(RDA_SEQ_ADDR, (uint8_t)4) != (uint8_t)4) return false;
  r0A  = ((uint16_t)(uint8_t)Wire.read()) << 8; r0A |= (uint8_t)Wire.read();
  r0B  = ((uint16_t)(uint8_t)Wire.read()) << 8; r0B |= (uint8_t)Wire.read();
  return true;
}

bool leId(uint16_t &id) {
  Wire.beginTransmission(RDA_IDX_ADDR);
  Wire.write((uint8_t)0x00);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(RDA_IDX_ADDR, (uint8_t)2) != (uint8_t)2) return false;
  id  = ((uint16_t)(uint8_t)Wire.read()) << 8;
  id |= (uint8_t)Wire.read();
  return true;
}

void sintoniza(uint16_t c, uint8_t lna) {
  radioOk = (rdaWrite(R02, (c << 6) | 0x0010,
                      0x0000, 0x8800 | lna | (VOLUME & 0x0F)) == 0);
}

// Espera o bit STC, que e o aviso de sintonia concluida. Numero lido no
// meio da troca de canal nao vale nada.
void esperaSintonia() {
  const uint32_t limite = millis() + 400;
  uint16_t a, b;
  while (millis() < limite) {
    if (rdaRead(a, b) && (a & 0x4000)) return;
    delay(5);
  }
}

// Media de oito leituras, descartando as que pegaram o chip no meio da
// sintonia. Devolve 255 se o radio sumiu do barramento.
uint8_t mede(uint16_t c, uint8_t lna) {
  sintoniza(c, lna);
  if (!radioOk) return 255;
  esperaSintonia();
  delay(120);

  uint16_t acumulado = 0;
  uint8_t  validas   = 0;
  uint16_t a, b;
  for (uint8_t i = 0; i < N_LEITURA; i++) {
    if (rdaRead(a, b) && (a & 0x4000)) {
      acumulado += (b >> 9) & 0x7F;
      validas++;
    }
    delay(40);
  }
  if (validas == 0) return 255;
  return (uint8_t)(acumulado / validas);
}

void imprimeMhz(uint16_t c) {
  const uint16_t d = 870 + c;
  if (d < 1000) Serial.print(' ');
  Serial.print(d / 10); Serial.print('.'); Serial.print(d % 10);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== TESTE DO LNA_PORT_SEL ==="));
  Serial.println(F("# o cabo P2 precisa estar plugado: ele e a antena"));

  // Solta o barramento, caso o reinicio tenha pego o chip no meio de um
  // byte e deixado o SDA preso em nivel baixo.
  pinMode(A5, OUTPUT);
  for (uint8_t i = 0; i < 9; i++) {
    digitalWrite(A5, HIGH); delayMicroseconds(6);
    digitalWrite(A5, LOW);  delayMicroseconds(6);
  }
  pinMode(A5, INPUT);

  Wire.begin();
  Wire.setWireTimeout(25000, true);
  Wire.clearWireTimeoutFlag();
  Wire.setClock(50000);
  // Pull-ups internos sao de 5 V e o barramento e de 3,3 V.
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);

  Wire.beginTransmission(RDA_SEQ_ADDR);     // soft reset
  Wire.write(0x00); Wire.write(0x02);
  Wire.endTransmission();
  delay(50);

  uint16_t id = 0;
  Serial.print(F("# ID do chip: "));
  if (leId(id)) { Serial.print(F("0x")); Serial.println(id, HEX); }
  else          Serial.println(F("NAO RESPONDEU"));
  Serial.println();
}

void loop() {
  for (uint8_t p = 0; p < N_PASSADA; p++) {
    Serial.print(F("--- passada "));
    Serial.print(p + 1);
    Serial.print(F(" de "));
    Serial.print(N_PASSADA);
    Serial.println(F(" ---"));
    Serial.println(F("LNA        96.1  97.1 101.1  96.5   soma"));

    for (uint8_t l = 0; l < N_LNA; l++) {
      Serial.print(F("0x"));
      Serial.print(LNA[l], HEX);
      Serial.print(LNA[l] == 0xC0 ? F(" ambas ") :
                  (LNA[l] == 0x80 ? F(" LNAP  ") : F(" LNAN  ")));

      uint16_t total = 0;
      for (uint8_t c = 0; c < N_CANAL; c++) {
        const uint8_t v = mede(CANAL[c], LNA[l]);
        if (v == 255) {
          Serial.print(F("   --"));
        } else {
          if (v <  10) Serial.print(' ');
          if (v < 100) Serial.print(' ');
          Serial.print(F("  "));
          Serial.print(v);
          total += v;
        }
      }
      soma[l] += total;
      Serial.print(F("   "));
      Serial.println(total);
    }
    Serial.println();
  }

  // -------- veredito --------
  Serial.println(F("=== RESULTADO ==="));
  uint8_t vencedor = 0;
  for (uint8_t l = 1; l < N_LNA; l++) if (soma[l] > soma[vencedor]) vencedor = l;

  for (uint8_t l = 0; l < N_LNA; l++) {
    Serial.print(F("0x"));
    Serial.print(LNA[l], HEX);
    Serial.print(F(" somou "));
    Serial.print(soma[l]);
    if (l == vencedor) Serial.print(F("   <= MAIOR"));
    Serial.println();
  }

  Serial.println();
  Serial.print(F("Ponha na linha 218 do spirit-box-b.ino:  #define RADIO_LNA 0x"));
  Serial.println(LNA[vencedor], HEX);
  if (vencedor == 0)
    Serial.println(F("Ou seja: nao mude nada, o aparelho ja esta no melhor."));
  Serial.println();
  Serial.println(F("# fim. Para repetir, aperte o reset da Nano."));

  while (true) { delay(1000); }
}
