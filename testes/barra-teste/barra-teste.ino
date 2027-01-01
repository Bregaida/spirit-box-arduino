// TESTE DA BARRA DE LEDS, SEM SENSOR NENHUM.
//
// Acende os cinco juntos, depois um de cada vez, e diz pela serial qual
// deveria estar aceso. Serve para separar tres coisas que o firmware
// completo mistura: se o LED presta, se a ligacao presta, e se o pino do
// Nano presta. Aqui nao ha limiar, nao ha EMF, nao ha REM: o pino vai
// para nivel alto e pronto.
//
// Os mesmos pinos do firmware, na mesma ordem.
// Seis pinos, nao cinco: o D9 entra como candidato a substituto do D3.
// O D9 e o unico pino digital que o projeto inteiro nao usa.
const uint8_t PINO[6] = { A1, A2, A3, 2, 3, 9 };

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("=== TESTE DA BARRA DE LEDS ==="));
  Serial.println(F("# 1 verde    A1  coluna 6  lado A-E  ->  LED na coluna 36"));
  Serial.println(F("# 2 verde    A2  coluna 7  lado A-E  ->  LED na coluna 38"));
  Serial.println(F("# 3 amarelo  A3  coluna 8  lado A-E  ->  LED na coluna 40"));
  Serial.println(F("# 4 vermelho D2  coluna 12 lado F-J  ->  LED na coluna 42"));
  Serial.println(F("# 5 vermelho D3  coluna 11 lado F-J  ->  LED na coluna 44"));
  Serial.println(F("# 6 reserva   D9  coluna 5  lado F-J  ->  so se voce mudar o jumper"));
  Serial.println();
  for (uint8_t i = 0; i < 6; i++) {
    pinMode(PINO[i], OUTPUT);
    digitalWrite(PINO[i], LOW);
  }
}

void todos(uint8_t nivel) {
  for (uint8_t i = 0; i < 6; i++) digitalWrite(PINO[i], nivel);
}

void loop() {
  Serial.println(F("TODOS OS CINCO ACESOS - conte quantos acenderam"));
  todos(HIGH);
  delay(4000);

  todos(LOW);
  delay(600);

  for (uint8_t i = 0; i < 6; i++) {
    todos(LOW);
    digitalWrite(PINO[i], HIGH);
    Serial.print(F("so o LED "));
    Serial.print(i + 1);
    Serial.println(F(" deveria estar aceso"));
    delay(2500);
  }

  todos(LOW);
  Serial.println(F("--- todos apagados, recomecando ---"));
  Serial.println();
  delay(1500);
}
