/*
  Teste do EMF - descobre se a serie de 3 M ate o terra esta fechada
  ---------------------------------------------------------------------
  Nao usa radio, nem cartao, nem display. So a entrada A0.

  COMO ELE SABE
  O ATmega tem um resistor interno de subida, de uns 20 a 50 k, que da
  para ligar por software no mesmo pino. Ligando ele, o A0 vira um
  divisor de tensao entre esse resistor e o que houver do A0 ate o terra:

     caminho ate o terra        leitura esperada
     ------------------------   ----------------
     curto no terra             abaixo de 100
     1 M   (um resistor so)     perto de 985
     2 M   (dois resistores)    perto de 1000
     3 M   (a serie inteira)    perto de 1010
     nada  (serie aberta)       1023, encostado no teto

  Os valores do meio variam com a peca, entao nao servem para contar
  resistor com precisao. O que e firme e a diferenca entre 1023 cravado,
  que quer dizer caminho nenhum, e qualquer numero abaixo de 1020, que
  quer dizer que existe caminho.

  Ele tambem mede a leitura normal, pico a pico, que e a que o firmware
  usa. Com a serie fechada e a antena no lugar, esse numero fica baixo
  em repouso e sobe quando voce encosta na antena.

  NAO ha risco para o pino: o resistor interno limita a corrente a menos
  de 250 uA mesmo que a antena esteja encostada no terra.
*/

const uint8_t PIN_EMF = A0;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== TESTE DO EMF ==="));
  Serial.println(F("terra:  caminho do A0 ate o terra"));
  Serial.println(F("pico:   leitura normal, maximo menos minimo"));
  Serial.println(F("medio:  nivel medio da entrada solta"));
  Serial.println();
}

void loop() {
  // --- leitura normal, do jeito que o firmware faz -------------------
  pinMode(PIN_EMF, INPUT);
  delay(20);
  uint16_t maximo = 0, minimo = 1023;
  uint32_t soma = 0;
  for (uint8_t i = 0; i < 192; i++) {
    const uint16_t v = analogRead(PIN_EMF);
    if (v > maximo) maximo = v;
    if (v < minimo) minimo = v;
    soma += v;
  }
  const uint16_t pico  = maximo - minimo;
  const uint16_t medio = soma / 192;

  // --- teste do caminho ate o terra ----------------------------------
  // O resistor interno de subida entra e o pino vira um divisor. Media
  // de 256 leituras porque a diferenca que interessa e de poucas
  // contagens e o ruido tem que sair da conta.
  pinMode(PIN_EMF, INPUT_PULLUP);
  delay(50);
  uint32_t somaT = 0;
  for (uint16_t i = 0; i < 256; i++) somaT += analogRead(PIN_EMF);
  const uint16_t terra = somaT / 256;
  pinMode(PIN_EMF, INPUT);          // desliga o resistor interno

  Serial.print(F("terra "));
  if (terra < 1000) Serial.print(' ');
  Serial.print(terra);
  Serial.print(F("   pico "));
  if (pico < 100) Serial.print(' ');
  if (pico < 10)  Serial.print(' ');
  Serial.print(pico);
  Serial.print(F("   medio "));
  Serial.print(medio);
  Serial.print(F("   -> "));

  if (terra < 100)       Serial.println(F("A0 EM CURTO COM O TERRA"));
  else if (terra > 1020) Serial.println(F("SERIE ABERTA: falta peca"));
  else                   Serial.println(F("caminho ate o terra existe"));

  delay(1000);
}
