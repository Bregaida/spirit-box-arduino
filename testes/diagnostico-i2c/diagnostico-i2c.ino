// Diagnostico I2C - versao 8, teste com testemunha conhecida.
//
// O rastreamento chegou num ponto em que o unico suspeito restante e a
// propria plaquinha do radio. Para condenar uma peca e preciso provar
// que o resto funciona, e para isso serve uma testemunha: um segundo
// dispositivo I2C, de modelo conhecido, no mesmo barramento.
//
// O display SSD1306 serve bem. Ele atende em 0x3C, as vezes 0x3D, e
// responde a leitura. Se ele aparecer e entregar bytes, entao o Nano,
// os resistores, os fios e as colunas estao todos bons, e sobra so o
// radio. Se ele tambem falhar, o defeito e do barramento e a plaquinha
// do radio esta inocente.

#include <Wire.h>

void libera() {
  TWCR = 0;
  pinMode(A4, INPUT);
  for (uint8_t i = 0; i < 9; i++) {
    pinMode(A5, OUTPUT);
    digitalWrite(A5, LOW);
    delayMicroseconds(6);
    pinMode(A5, INPUT);
    delayMicroseconds(6);
  }
  pinMode(A4, OUTPUT);
  digitalWrite(A4, LOW);
  delayMicroseconds(6);
  pinMode(A5, INPUT);
  delayMicroseconds(6);
  pinMode(A4, INPUT);
  delayMicroseconds(6);

  Wire.begin();
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);
  Wire.setClock(50000);
  Wire.setWireTimeout(3000, true);
  Wire.clearWireTimeoutFlag();
}

void quemEsta(uint8_t a) {
  if (a == 0x10 || a == 0x11 || a == 0x60) Serial.print(F("  <== endereco de radio"));
  if (a == 0x3C || a == 0x3D) Serial.print(F("  <== o display"));
}

void varre() {
  libera();
  Serial.println(F("--- quem atende o chamado ---"));
  uint8_t achou = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("  0x"));
      if (a < 16) Serial.print('0');
      Serial.print(a, HEX);
      quemEsta(a);
      Serial.println();
      achou++;
      if (achou > 6) { Serial.println(F("  (demais: isso e ruido)")); break; }
    }
  }
  if (achou == 0) Serial.println(F("  ninguem"));
}

void le(uint8_t end) {
  libera();
  Serial.print(F("  leitura em 0x"));
  Serial.print(end, HEX);
  Serial.print(F(": "));
  const uint8_t n = Wire.requestFrom(end, (uint8_t)4);
  if (n == 0) { Serial.println(F("nada")); return; }
  for (uint8_t i = 0; i < n; i++) {
    const uint8_t b = Wire.read();
    if (b < 16) Serial.print('0');
    Serial.print(b, HEX);
    Serial.print(' ');
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(600);
  Serial.println();
  Serial.println(F("=== TESTE COM TESTEMUNHA v8 ==="));
  varre();
  Serial.println(F("--- leituras ---"));
  le(0x10);
  le(0x11);
  le(0x21);
  le(0x3C);
  le(0x3D);
  Serial.println(F("=== FIM ==="));
}

void loop() {}
