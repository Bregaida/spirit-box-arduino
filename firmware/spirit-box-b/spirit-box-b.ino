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
    MOV  - infravermelho passivo. Com dois sensores habilitados a linha
           vira A e B, um por lado, para registrar de onde veio o disparo.
  A frase do canto inferior direito e uma etiqueta sobre um limiar
  numerico, nada mais. Aproxime a propria mao da antena de REM e veja o
  numero subir: e a demonstracao mais barata de por que ela nao prova nada.

  BIBLIOTECAS (Gerenciador de Bibliotecas da IDE)
    U8g2                 - olikraus (usada no modo U8x8, so texto)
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
    Cartao microSD         modulo HW-125 nos 5 V, com regulador proprio.
                           CS em D10, MOSI em D11, MISO em D12, SCK em D13.
                           Ordem dos pinos na placa, da borda para dentro:
                           GND, VCC, MISO, MOSI, SCK, CS.
                           O cartao precisa estar em FAT32.
    PIR HC-SR501           opcional, saida em D7, alimentado com 5 V
    PIR HC-SR501 numero 2  opcional, saida em D8, alimentado com 5 V

  As tres antenas interferem entre si e no proprio Arduino. Separe-as o
  maximo que a caixa permitir. REM disparando sozinho quase sempre e
  layout, nao evento.
*/

// ----------------------------------------------------------- configuracao

// PIR: deixe a linha comentada se voce nao tem o sensor. Comentada, o
// compilador remove todo o codigo do PIR e nao custa um byte de flash.
// A versao anterior tentava detectar o sensor sozinha lendo D7, o que nao
// funciona: pino sem nada ligado e PIR parado produzem o mesmo nivel.
#define TEM_PIR

// Segundo PIR, em D8. So faz sentido junto com TEM_PIR, e so rende alguma
// coisa se os dois apontarem para lados diferentes: o ganho da dupla e
// saber de que lado veio o disparo, nao cobrir mais area no mesmo ponto.
// Nunca ligue as duas saidas no mesmo pino do Nano. A saida do HC-SR501 e
// push-pull: um em nivel alto contra o outro em nivel baixo vira disputa,
// com corrente passando por onde nao devia.
#define TEM_PIR2

// Barra de cinco LEDs, no estilo de um medidor K-II: acende de um a cinco
// conforme a leitura se afasta da linha de base. Cinco acesos quer dizer
// exatamente a mesma coisa que a frase "ha espirito" na tela, nem mais
// nem menos, porque as duas saem da mesma conta.
//
// A barra segue o MAIOR dos dois desvios, o de EMF e o de REM, e nao so o
// de EMF. Se seguisse so o EMF, o REM poderia disparar a frase com a barra
// apagada, e voce teria dois instrumentos discordando no escuro.
//
// Cada LED precisa do seu proprio resistor em serie, entre o pino e a
// perna comprida. LED ligado direto no pino passa de 100 mA e queima a
// saida do Nano, que aguenta 40 mA. Para LED branco, use 1 kilo-ohm: ele
// e muito eficiente e com 330 ohms ofusca a filmagem noturna.
#define TEM_BARRA

// Cartao microSD, modulo HW-125. Habilitado por padrao.
//
// MEDIDO EM 22/12/2026, NAO ESTIMADO. O Nano tem 30.720 bytes de programa
// e tres blocos disputam esse espaco:
//   programa base (radio, sensores, serial) .......... 10.848 bytes
//   display em modo grafico, U8g2 .................... 11.730 bytes
//   gravacao em cartao, SdFat ......................... 9.512 bytes
// Os tres somam 32.090 e nao cabem. Por isso o display aqui esta em modo
// texto, U8x8, que custa perto de 3 KB no lugar de 11.730. Resultado:
//   este arquivo, como esta ......... 25.388 bytes (82%), 1.461 RAM (71%)
//   com TEM_PIR tambem .............. 25.466 bytes (82%), 1.462 RAM (71%)
//   com TEM_PIR e TEM_PIR2 .......... 25.552 bytes (83%), 1.463 RAM (71%)
//   mais TEM_BARRA ................ 25.732 bytes (83%), 1.467 RAM (71%)
//   a versao grafica com cartao ..... 31.902 bytes (103%)  nao compila
// A versao grafica, com as barras e sem cartao, esta em
// spirit-box-b-grafico.ino, em 22.578 bytes.
//
// Para desligar a gravacao, comente a linha abaixo.
#define TEM_SD

#include <Wire.h>
#include <avr/wdt.h>
#include <U8x8lib.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#ifdef TEM_SD
#include <SdFat.h>
#endif

// A GRADE DE CANAIS DO BRASIL
// As emissoras de FM brasileiras ficam nos decimos impares: 87.9, 88.1,
// 88.3, e assim por diante ate 107.9. A versao anterior comecava em 87.0
// e andava de 200 em 200 kHz, o que da 87.0, 87.2, 87.4 - decimos pares,
// ou seja, exatamente no meio do caminho entre duas emissoras, do comeco
// ao fim da banda. Era por isso que o log tinha 311 linhas com FM_TRUE
// zerado e RSSI parado entre 28 e 33: a varredura passava onde nunca ha
// nada. Medido com o sketch radio-so.ino: na grade impar aparecem
// emissoras reais em 88.3, 96.1, 100.3 e 101.1, duas delas confirmadas
// pelo proprio chip.
//
// CHAN = (MHz - 87.0) * 10, entao 87.9 vira 9 e 107.9 vira 209.
const uint16_t CHAN_MIN  = 9;    //  87.9 MHz
const uint16_t CHAN_MAX  = 209;  // 107.9 MHz
const uint8_t  CHAN_STEP = 2;    // 200 kHz, o passo do plano brasileiro

// ======================= AJUSTES DA VARREDURA =======================
// Os tres valores abaixo sao os unicos que voce precisa mexer para mudar
// o comportamento da varredura. Nada mais depende deles.
//
// VELOCIDADE. Tempo parado em cada canal, em milissegundos. Abaixo de
// 100 o chip nao termina de travar o sinal e so sai estalo. Acima de 350
// o aparelho passa a tocar frases inteiras de locutor, o que descaracteriza
// o metodo. Os aparelhos comerciais usam de 100 a 350; o P-SB7 fica perto
// de 150. Aqui esta em 130.
//
// ATENCAO AO QUE ISSO DESFAZ: este numero ja tinha subido de 120 para
// 250 por causa dos estalos, e os estalos sao a troca de canal, nao
// defeito. Em 130 ms sao quase oito trocas por
// segundo e o estalo volta. Medido: o radio-so, que soava limpo, parava
// 2000 ms em cada canal. Varredura completa: 13,1 s em 130 ms contra
// 25,3 s em 250 ms, nos 101 canais da grade brasileira.
// Se os bips incomodarem de novo, o numero a mexer e este.
const uint16_t DWELL_MS = 130;

// SENTIDO. +1 varre subindo, de 87.9 para 107.9. -1 varre descendo.
// Trocar o sinal e tudo que e preciso.
const int8_t SWEEP_DIR = +1;
// ====================================================================

// Era 12. O teste com o radio sozinho saiu baixo demais na caixa de
// som mesmo com o volume do chip no maximo, entao nao ha motivo para
// deixar tres passos na mesa aqui.
const uint8_t VOLUME = 15;       // 0 a 15

// ===================== AJUSTES DO AUDIO DO CHIP =====================
// MONO forcado. No registrador 0x02 e o bit 13. Ganho real e medido em
// teoria de radio: o decodificador estereo precisa da subportadora de
// 19 kHz, e quando o sinal e fraco ele gera muito ruido tentando separar
// dois canais que mal existem. Numa varredura, quase todo canal e sinal
// fraco. Em mono o chip soma tudo e o resultado e mais limpo e mais alto.
// Para uma spirit box nao ha perda nenhuma: o alto-falante e um so.
// DESLIGADO PARA BISSECAO. Com MONO e BASS ligados o audio sumiu por
// completo, nem chiado saiu. O unico suspeito e esta mudanca, porque foi
// a unica coisa que mudou. Voltando os dois a zero, o registrador 0x02
// vira 0xC005 de novo, byte a byte igual a versao que funcionava.
// Confirmado que o chiado volta, liga so este aqui e testa de novo.
// MONO LIGADO. Em FM, forcar mono realmente melhora sinal fraco: o
// decodificador estereo precisa de mais relacao sinal-ruido e, abaixo do
// limiar, ele entrega chiado no lugar de audio. Isso vale para qualquer
// receptor de FM e nao depende de folha de dados.
//
// O QUE EU NAO POSSO CONFIRMAR: que o bit 13 do registrador 0x02 seja o
// MONO neste chip. Essa posicao eu dei de memoria, sem a folha de dados
// do RDA5807M em maos, e ja avisei antes que nao tinha como verificar.
// Da outra vez que liguei este bit o audio sumiu, mas depois ficou
// provado que a causa era fio solto, nao este bit - entao a suspeita
// contra ele caiu, mas nao virou prova a favor.
//
// SE O AUDIO SUMIR DEPOIS DE GRAVAR: volte este 1 para 0 e regrave. Sao
// trinta segundos e devolve o aparelho ao estado medido funcionando.
#define RADIO_MONO 1

// BASS BOOST. Registrador 0x02, bit 12. Foi pedido, entao esta ligado.
// Ressalva honesta: bass boost levanta graves, e inteligibilidade de voz
// mora entre 1 e 4 kHz. Ele engorda o som, nao clareia a fala, e num
// alto-falante pequeno pode ate embolar. Se achar que embolou, troca o 1
// por 0 aqui e regrava.
#define RADIO_BASS 0

// LNA_PORT_SEL: bits 7:6 do registrador 0x05.
//
// Este valor foi decidido medindo, nao no papel. A justificativa usual
// para trocar 0xC0 por 0x80, "direcionar o ganho para o pino de antena
// do P2", esta errada: o modulo tem quatro pinos, SDA, SCL, VCC e GND,
// e a antena E o proprio cabo de audio. Mesmo assim o 0x80 ganhou, e
// quem decidiu foi a medicao.
//
// Medido com o lna-teste.ino, tres passadas de oito leituras em quatro
// canais (96.1, 97.1, 101.1 e 96.5), com MONO ligado, como aqui:
//
//   0xC0 = 11 = as duas portas ...... somou 286
//   0x80 = 10 = so a porta LNAP ..... somou 322   <= o que esta valendo
//   0x40 = 01 = so a porta LNAN ..... somou  38
//
// O 0x40 quase zera a recepcao: e a prova de que o P2 esta ligado na
// porta LNAP desta placa. Por isso concentrar o ganho nela ganha, e por
// isso as duas portas juntas perdem: a LNAN so soma ruido.
// A diferenca aparece principalmente em 96.1, que subiu de 15-33 para
// 33-35 e ficou estavel; nos outros tres canais o ganho e de 1 a 2
// pontos de RSSI, pequeno mas consistente nas tres passadas.
//
// SE A RECEPCAO PIORAR: volte para 0xC0. Nada mais depende deste numero.
#define RADIO_LNA 0x80

// 0xC005 = DHIZ (saida ativa) + DMUTE (sem mute) + NEW_METHOD + ENABLE,
// com CLK_MODE 000 para o cristal de 32.768 kHz do modulo.
const uint16_t R02 = 0xC005
                   | (RADIO_MONO ? 0x2000 : 0x0000)
                   | (RADIO_BASS ? 0x1000 : 0x0000);
// ====================================================================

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
// Era 60, escolhido quando o ruido do EMF era de 30 contagens. Depois
// que a serie de 3 M foi refeita o ruido caiu para 2, medido: base 31,1
// com d_emf entre -5 e +3. Com 15 o limiar fica sete vezes acima do
// ruido e abaixo do sinal de uma mao a um palmo, que mede 15. E a
// primeira vez no projeto que o EMF tem margem para detectar aproximacao
// e nao so contato.
const int16_t LIMIAR_EMF = 15;
const int16_t LIMIAR_REM = 60;

// ----------------------------------------------------------------- pinos

const uint8_t PIN_EMF     = A0;
const uint8_t PIN_REM_OUT = 4;   // PD4
const uint8_t PIN_REM_IN  = 5;   // PD5
const uint8_t PIN_DS18B20 = 6;
#ifdef TEM_PIR
const uint8_t PIN_PIR     = 7;
#endif
#ifdef TEM_PIR2
const uint8_t PIN_PIR2    = 8;
#endif
#ifdef TEM_BARRA
// Do mais fraco para o mais forte. A1, A2 e A3 sao pinos analogicos usados
// como saida digital comum, o que e permitido. A6 e A7 nao entrariam aqui:
// no Nano eles sao so entrada e nao acendem nada.
const uint8_t PINO_BARRA[5] = { A1, A2, A3, 2, 3 };
#endif

// Mascara da porta para a leitura rapida do REM. Se mudar PIN_REM_IN de
// pino, mude isto junto: PD0 a PD7 valem para D0 a D7.
#define REM_IN_BIT _BV(PD5)

// U8x8 e o modo so texto da mesma biblioteca: 16 colunas por 8 linhas,
// sem motor grafico e sem buffer em RAM. Custa cerca de 3 KB no lugar dos
// 11.730 bytes do U8g2, e e essa economia que abre espaco para o cartao.
// Preco pago: nao ha barra, nao ha linha, e a fonte e so ASCII, entao as
// frases da tela ficam sem acento. O CSV e a serial seguem acentuados.
U8X8_SSD1306_128X64_NONAME_HW_I2C tela(U8X8_PIN_NONE);

OneWire barramento(PIN_DS18B20);
DallasTemperature termometro(&barramento);

#define RDA_SEQ_ADDR ((uint8_t)0x10)  // escrita em 0x02; leitura em 0x0A

// ----------------------------------------------------------------- estado

uint16_t canal = CHAN_MIN;
bool     radioOk = false;      // o radio respondeu na ultima escrita?
// Recuperacao do radio. radioResets conta quantas vezes o programa teve
// que reanimar o chip; tRadioReset limita essa tentativa a uma a cada
// tres segundos, porque com o modulo realmente desligado cada tentativa
// custa varios tempos-limite de 25 ms e travaria a varredura.
uint8_t  radioResets = 0;
uint32_t tRadioReset = 0;
int16_t  rssi = -1;            // -1 = sem leitura valida
bool     estacao = false;      // o proprio chip diz se ha emissora ali

float baseEmf = 0, baseRem = 0;
bool  temTermometro = false;

float    tempC = 0;
uint16_t emf = 0, rem = 0;
int16_t  dEmf = 0, dRem = 0;
#ifdef TEM_PIR
bool movimento = false;
#endif
#ifdef TEM_PIR2
bool movimento2 = false;
#endif

#ifdef TEM_SD
// SdFat32 e File32 de proposito, nao SdFat e File: as classes genericas
// arrastam o suporte a exFAT junto e nao sobra flash para isso.
const uint8_t PIN_SD_CS = 10;          // MOSI D11, MISO D12, SCK D13
SdFat32 cartao;
File32  registro;
bool    gravando = false;
uint8_t linhasDesdeSync = 0;
// Contadores da recuperacao do cartao. falhasSeguidas desiste em cinco;
// falhasTotal e so para mostrar na tela e na serial; linhasBoas zera o
// contador de seguidas depois de um trecho saudavel.
uint8_t falhasSeguidas = 0;
uint8_t falhasTotal    = 0;
uint8_t linhasBoas     = 0;
char    nomeLog[11] = "";              // mostrado na linha 6 da tela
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
  // r02: montado la em cima em R02, com MONO e BASS conforme os dois
  //      #define. Ver os comentarios de AJUSTES DO AUDIO DO CHIP.
  // r03: canal nos bits 15:6, TUNE no bit 4, BAND 00 (87-108 MHz) e
  //      SPACE 00 (100 kHz) ficam em zero de proposito. O passo real da
  //      varredura nao vem daqui: vem de CHAN_STEP, que anda de dois em
  //      dois canais de 100 kHz, ou seja 200 kHz.
  // r04 = 0x0000: SOFTMUTE DESLIGADO. Isto ja estava assim e e essencial,
  //      porque e justamente o chiado do canal vazio que o aparelho
  //      precisa produzir. Com softmute ligado o chip emudece onde nao ha
  //      estacao e a spirit box fica muda entre as emissoras.
  //      Os demais bits de 0x04 ficam em zero porque eu nao tenho a folha
  //      de dados aqui para afirmar a posicao de cada um, e escrever bit
  //      errado neste registrador quebra o que ja funciona.
  //
  //      Cogitei "adicionar o bit de desabilitar o AGC/de-emphasis se
  //      necessario". NAO FIZ, por dois motivos.
  //
  //      Primeiro: nao sei qual bit e. Escrever um bit adivinhado num
  //      registrador de controle de audio e a forma mais rapida de
  //      quebrar o que acabou de voltar a funcionar. Para fazer isso
  //      direito falta a folha de dados do RDA5807M.
  //
  //      Segundo, e mais importante: a premissa esta errada. Desligar
  //      AGC ou de-emphasis nao tira os bips. De-emphasis e equalizacao
  //      de agudos, 50 ou 75 microssegundos; mexer nela muda o timbre,
  //      nao o estalo. Os bips sao o transitorio da troca de canal, e
  //      isso esta medido: o mesmo hardware, no radio-so, parando 2000 ms
  //      por canal, nao faz bip nenhum. O que controla o bip e o
  //      DWELL_MS, nada mais.
  // r05: 0x88C0 poe LNA_PORT_SEL em 11, que e o que faz a entrada de radio
  //      usar a linha de audio como antena. E por isso que o cabo P2
  //      precisa estar plugado.
  radioOk = (rdaWrite(R02, (c << 6) | 0x0010,
                      0x0000, 0x8800 | RADIO_LNA | (VOLUME & 0x0F)) == 0);
}

// REANIMA O RADIO DEPOIS DE UMA QUEDA NO BARRAMENTO.
// O modulo e ligado por quatro fios macho-femea soltos. Quando um deles
// perde contato, o chip some do I2C e nao volta sozinho: o teste com o
// radio-so mostrou dezenas de varreduras seguidas terminando em "radio
// parou de responder", sem recuperacao nem depois de reiniciar o sketch.
//
// Esta funcao repete, em campo, exatamente o que o setup faz na partida:
// solta o barramento com nove pulsos de SCL (caso o escravo tenha ficado
// preso no meio de um byte segurando o SDA em nivel baixo), reabre o Wire
// com os mesmos ajustes, manda o soft reset e sintoniza de novo.
//
// Nao conserta fio solto. O que ela faz e transformar "morreu ate a
// proxima queda de energia" em "volta sozinho assim que o contato
// voltar", que e a diferenca entre perder a sessao e perder tres
// segundos dela.
void reinicializaRadio() {
  if (radioResets < 255) radioResets++;

  Wire.end();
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
  // Pull-ups internos de 5 V desligados de novo: Wire.begin() os reativa.
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);

  Wire.beginTransmission(RDA_SEQ_ADDR);     // soft reset
  Wire.write(0x00); Wire.write(0x02);
  Wire.endTransmission();
  delay(50);
  sintoniza(canal);
}

// So aceita a leitura com o bit STC aceso. STC e "sintonia completa": o
// chip leva uns 50 ms para trocar de canal, e o laco le a cada 200 ms
// enquanto a sintonia troca a cada 120 ms, entao as duas coisas andam
// fora de fase e parte das leituras caia no meio da troca. Numero lido
// no meio da troca nao vale nada, e era isso que enchia o log de 3.
//
// FM_TRUE e o veredito do proprio chip sobre haver emissora no canal, e
// vale mais do que o RSSI: o RSSI sobe com qualquer energia, inclusive
// com o ruido do proprio Arduino captado pela antena.
void leRssi() {
  uint16_t r0A, r0B;
  if (!radioOk || !rdaRead(r0A, r0B)) { rssi = -1; estacao = false; return; }
  if (!(r0A & 0x4000)) return;             // ainda sintonizando: mantem
  rssi    = (r0B >> 9) & 0x7F;
  estacao = (r0B & 0x0100) != 0;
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
  for (uint8_t amostra = 0; amostra < 32; amostra++) {
    pinMode(PIN_REM_IN, INPUT);
    digitalWrite(PIN_REM_OUT, LOW);
    delayMicroseconds(50);

    uint16_t ciclos = 0;
    digitalWrite(PIN_REM_OUT, HIGH);
    while (!(PIND & REM_IN_BIT) && ciclos < 2000) ciclos++;
    soma += ciclos;

    digitalWrite(PIN_REM_OUT, LOW);
    pinMode(PIN_REM_IN, OUTPUT);     // descarrega a antena
    digitalWrite(PIN_REM_IN, LOW);
    delayMicroseconds(50);
  }
  // Soma, nao media. Medir 32 vezes e somar multiplica a escala por 32:
  // o sinal cresce 32 vezes enquanto o ruido aleatorio cresce so pela raiz
  // de 32. Com a media de 4 a base ficava em 20 contagens e a mao movia 2,
  // perto demais do degrau de uma unidade para ser util. Somando 32 a base
  // vai para cerca de 640 e a mao move dezenas. O teto por amostra caiu de
  // 20000 para 2000 para a soma caber em 16 bits: 32 vezes 2000 da 64000.
  return (uint16_t)soma;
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

// Os limites de calma sao fracoes do proprio limiar, nunca numeros fixos.
// A versao anterior usava 6 e 10, que vinham da escala antiga do REM; ao
// multiplicar essa escala por 32 o limite de 10 virou impossivel de
// satisfazer e o rastreador parou de funcionar sem avisar. Amarrado ao
// limiar, ele acompanha qualquer mudanca de escala futura sozinho.
//
// A constante tambem subiu de 0,99 para 0,95: a cada 200 ms isso da uma
// constante de tempo de uns 4 s, rapida o bastante para acompanhar a
// deriva de aquecimento da partida antes que ela cruze o limiar, e lenta
// o bastante para nao engolir uma mao que chega em menos de um segundo.
void atualizaBase() {
  if (abs(dEmf) < LIMIAR_EMF) baseEmf = baseEmf * 0.95 + emf * 0.05;
  if (abs(dRem) < LIMIAR_REM) baseRem = baseRem * 0.95 + rem * 0.05;
}

// Tres segundos, com contagem na tela. A versao anterior levava 0,44 s:
// a mensagem "fique longe da antena" sumia antes de voce conseguir reagir,
// e uma base tao curta de um detector de pico e ruidosa. Achado F8.
void calibra() {
  uint32_t somaE = 0, somaR = 0;
  const uint8_t N = 24;              // 24 x ~125 ms = ~3 s

  for (uint8_t i = 0; i < N; i++) {
    const uint8_t falta = ((N - i) * 3 + N - 1) / N;   // 3..1 segundos
    tela.drawString(0, 2, "calibrando...");
    tela.drawString(0, 4, "fique longe das");
    tela.drawString(0, 5, "antenas");
    tela.setCursor(0, 7); tela.print(falta); tela.print('s');

    somaE += leEmf();
    somaR += leRem();
  }
  baseEmf = somaE / (float)N;
  baseRem = somaR / (float)N;
}

// ---------------------------------------------------------------- display

// Escreve a linha inteira, completando com espaco ate a coluna 16. Sem
// isso fica lixo da leitura anterior: o U8x8 nao tem buffer para apagar.
void preenche(uint8_t ate) {
  for (uint8_t i = ate; i < 16; i++) tela.print(' ');
}

// Barra de dez casas no lugar do numero cru. O desvio exato muda a cada
// leitura e ninguem consegue acompanhar quatro digitos pulando quatro
// vezes por segundo. O que interessa em campo nao e o valor: e a
// distancia ate o limiar, e isso uma barra mostra de relance. A barra
// enche exatamente quando o sensor passa a considerar que ha presenca,
// entao barra cheia e o aviso da linha de baixo dizem a mesma coisa.
//
// Ocupa as dezesseis colunas certas: tres do rotulo, uma do sinal de
// alerta, duas dos colchetes e dez da barra. Por isso nao precisa de
// preenche() depois: nao sobra coluna com lixo da leitura anterior.
void barra(const __FlashStringHelper *rotulo, int16_t desvio, int16_t limiar) {
  const int16_t a = desvio < 0 ? -desvio : desvio;
  uint8_t n;
  if (limiar <= 0 || a >= limiar) n = 10;
  else n = (uint8_t)(((int32_t)a * 10) / limiar);

  tela.print(rotulo);
  tela.print(a >= limiar ? '!' : ' ');
  tela.print('[');
  for (uint8_t i = 0; i < 10; i++) tela.print(i < n ? '#' : '-');
  tela.print(']');
}

void desenha() {
  const uint16_t decimos = 870 + canal;

  // Frequencia em corpo dobrado, linhas 0 e 1. Largura fixa de 5 colunas
  // de proposito: sem isso sobra um digito na tela ao passar de 99.9 para
  // 100.0, porque nao ha buffer que apague o que ja foi escrito.
  char f[6];
  f[0] = decimos >= 1000 ? '1' : ' ';
  f[1] = '0' + (decimos / 100) % 10;
  f[2] = '0' + (decimos / 10) % 10;
  f[3] = '.';
  f[4] = '0' + decimos % 10;
  f[5] = '\0';
  tela.draw2x2String(0, 0, f);

  // Forca do sinal, ou o aviso de que o radio nao respondeu no I2C.
  tela.setCursor(11, 0);
  if (rssi >= 0) {
    // O asterisco e o FM_TRUE: o chip reconheceu emissora neste canal.
    // Sem ele, o numero e so energia, e pode ser o proprio aparelho.
    tela.print(estacao ? '*' : 'S'); tela.print(rssi);
    if (rssi < 100) tela.print(' ');
    if (rssi < 10)  tela.print(' ');
  } else {
    tela.print(F("RF? "));
  }

  tela.setCursor(0, 2); barra(F("EMF"), dEmf, LIMIAR_EMF);
  tela.setCursor(0, 3); barra(F("REM"), dRem, LIMIAR_REM);

  tela.setCursor(0, 4);
  if (!temTermometro) {
    tela.print(F("TEMP --"));       preenche(7);
  } else if (tempValida(tempC)) {
    tela.print(F("TEMP "));
    tela.print(tempC, 1);
    tela.print(F(" C"));            preenche(13);
  } else {
    tela.print(F("TEMP erro"));     preenche(9);
  }

  tela.setCursor(0, 5);
#ifdef TEM_PIR2
  // Dois sensores cabem na mesma linha: "MOV A:sim B:nao" tem 15 dos 16
  // caracteres, entao nenhuma das oito linhas da tela se perde.
  tela.print(F("MOV A:"));
  tela.print(movimento  ? F("sim") : F("nao"));
  tela.print(F(" B:"));
  tela.print(movimento2 ? F("sim") : F("nao"));
  preenche(15);
#elif defined(TEM_PIR)
  tela.print(movimento ? F("MOV  SIM") : F("MOV  nao"));
  preenche(8);
#else
  tela.print(F("MOV  --"));
  preenche(7);
#endif

  // Linha 6: estado da gravacao. E a unica forma de saber, em campo e sem
  // notebook, que o arquivo esta mesmo sendo escrito.
  tela.setCursor(0, 6);
#ifdef TEM_SD
  if (gravando) {
    tela.print(nomeLog);
    // O asterisco e o numero so aparecem se houve falha. Sessao limpa
    // continua mostrando so o nome, como antes.
    if (falhasTotal) {
      tela.print(F(" *"));
      tela.print(falhasTotal);
      preenche(falhasTotal > 99 ? 15 : (falhasTotal > 9 ? 14 : 13));
    } else {
      preenche(10);
    }
  }
  else          { tela.print(F("SEM CARTAO")); preenche(10); }
#else
  preenche(0);
#endif

  // Sem acento porque a fonte do U8x8 e ASCII. A frase continua sendo uma
  // etiqueta sobre um limiar numerico, e nao o veredito de coisa alguma.
  const bool presenca = (abs(dEmf) >= LIMIAR_EMF) || (abs(dRem) >= LIMIAR_REM);
  tela.setCursor(0, 7);
  if (presenca) { tela.print(F("HA ESPIRITO"));     preenche(11); }
  else          { tela.print(F("NAO HA ESPIRITO")); preenche(15); }
}

// --------------------------------------------------------- ciclo principal

uint32_t tRadio = 0, tSensor = 0, tTela = 0, tTemp = 0;
// Ultima tentativa de reabrir o cartao depois de uma falha de escrita.
uint32_t tCartao = 0;

// Uma funcao so, recebendo Print por referencia, serve para a serial e
// para o arquivo. Escrever duas versoes dobraria o custo em flash.
void emiteCsv(Print &s, uint32_t agora) {
  const uint16_t decimos = 870 + canal;
  s.print(agora);                            // ms desde que ligou
  s.print(',');
  s.print(decimos / 10); s.print('.'); s.print(decimos % 10);
  s.print(','); s.print(rssi);               // -1 = radio nao respondeu
  // fm: o veredito do proprio chip sobre haver emissora neste canal.
  // O RSSI sobe com qualquer energia; esta coluna e a que diz se e
  // emissora de verdade. Filtrar fm igual a 1 na planilha responde de
  // uma vez se o aparelho recebe alguma coisa nesta casa.
  s.print(','); s.print(estacao ? 1 : 0);
  s.print(','); s.print(emf);
  s.print(','); s.print(dEmf);
  s.print(','); s.print(rem);
  s.print(','); s.print(dRem);
  s.print(',');
  if (temTermometro && tempValida(tempC)) s.print(tempC, 1);
  s.print(',');
#ifdef TEM_PIR
  s.print(movimento ? 1 : 0);
#else
  s.print(-1);                               // -1 = PIR desabilitado
#endif
  s.print(',');
#ifdef TEM_PIR2
  s.print(movimento2 ? 1 : 0);
#else
  s.print(-1);                               // -1 = segundo PIR desabilitado
#endif

  // Coluna de evento. Sem ela, achar o instante interessante num arquivo
  // de milhares de linhas obriga a comparar duas colunas contra dois
  // limiares, planilha afora. Com ela, basta filtrar presenca igual a 1.
  s.print(',');
  s.println(((abs(dEmf) >= LIMIAR_EMF) || (abs(dRem) >= LIMIAR_REM)) ? 1 : 0);
}

#ifdef TEM_BARRA
// Quantos LEDs um desvio merece, de 0 a 5. A comparacao com o limiar vem
// antes da multiplicacao de proposito: assim o produto nunca passa de 5
// vezes o limiar e a conta cabe num int16 por mais alto que o desvio va.
uint8_t nivelBarra(int16_t desvio, int16_t limiar) {
  const int16_t a = desvio < 0 ? -desvio : desvio;
  if (a >= limiar) return 5;
  return (uint8_t)((a * 5) / limiar);
}

void atualizaBarra() {
  const uint8_t a = nivelBarra(dEmf, LIMIAR_EMF);
  const uint8_t b = nivelBarra(dRem, LIMIAR_REM);
  const uint8_t acesos = a > b ? a : b;
  for (uint8_t i = 0; i < 5; i++)
    digitalWrite(PINO_BARRA[i], i < acesos ? HIGH : LOW);
}
#endif

// Conta reinicios sem perder a alimentacao. A primeira tentativa lia o
// registrador MCUSR, e nao funcionou: o bootloader novo deste Nano zera
// esse registrador antes do programa comecar, entao a partida sempre se
// dizia normal, mesmo depois do watchdog. Este jeito nao depende de
// bootloader nenhum.
//
// A secao .noinit e a parte da memoria que a partida do C nao limpa. A
// RAM so perde o conteudo quando falta energia; um reinicio do watchdog,
// do botao ou da USB preserva tudo. Entao: se a marca estiver la, nao
// houve queda de energia e isto e um reinicio. Se nao estiver, o aparelho
// acabou de ser ligado. O numero magico de 32 bits torna o engano por
// lixo de RAM uma chance em quatro bilhoes.
//
// Nao distingue watchdog de botao de reset. Em campo, com a caixa
// fechada, nao existe botao: qualquer aumento deste contador quer dizer
// que o programa travou e se recuperou sozinho.
uint32_t marcaViva    __attribute__((section(".noinit")));
uint16_t reinicios    __attribute__((section(".noinit")));

// Quanta RAM sobra entre o topo das variaveis e a pilha, neste instante.
// O cartao e a parte do programa que chama mais fundo: a SdFat empilha
// varias funcoes uma dentro da outra para montar o sistema de arquivos.
// Se a folga for pequena, a pilha escreve por cima das variaveis e o
// resultado e falha aleatoria, que e exatamente o sintoma que temos.
// Menos de 200 bytes aqui ja e motivo de desconfianca.
int ramLivre() {
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval ? (int)__brkval : (int)&__heap_start);
}

void setup() {
  wdt_disable();                            // antes de qualquer demora

  if (marcaViva == 0xC0FFEE42UL) {
    reinicios++;
  } else {
    marcaViva = 0xC0FFEE42UL;
    reinicios = 0;
  }

  Serial.begin(115200);

  pinMode(PIN_REM_OUT, OUTPUT);
#ifdef TEM_PIR
  pinMode(PIN_PIR, INPUT);
#endif
#ifdef TEM_PIR2
  pinMode(PIN_PIR2, INPUT);
#endif
#ifdef TEM_BARRA
  for (uint8_t i = 0; i < 5; i++) {
    pinMode(PINO_BARRA[i], OUTPUT);
    digitalWrite(PINO_BARRA[i], LOW);
  }
#endif

#ifdef TEM_SD
  // O cartao e o primeiro de todos, antes do radio e do display. Ele e o
  // modulo mais sensivel a queda de tensao do projeto, e o instante de
  // maior consumo dele e justamente a inicializacao. Na ordem anterior
  // ele acordava por ultimo, com o radio ja ligado e puxando corrente, e
  // falhava em silencio. Trocar a ordem nao custa um byte e resolve na
  // raiz, em vez de remediar com capacitor depois.
  bool    cartaoOk   = false;
  uint8_t tentativas = 0;

  // Uma pausa antes de falar com o cartao. O sketch cartao-so.ino, que
  // inicializa o mesmo cartao a 4 MHz sem erro nenhum, espera 300 ms
  // depois do Serial.begin antes de tentar. Este firmware tentava alguns
  // milissegundos depois da partida. Essa e a diferenca mais visivel
  // entre o programa que funciona e o que falha, e custa 300 ms de
  // partida.
  //
  // Honestidade sobre isto: e uma diferenca observada, nao uma causa
  // comprovada. O modulo tem regulador e conversor de nivel proprios, e
  // ambos levam tempo para estabilizar, entao a pausa tem fundamento.
  // Mas se o cartao continuar falhando com ela, a causa e outra.
  Serial.print(F("# RAM livre antes do cartao: "));
  Serial.println(ramLivre());

  delay(300);

  // DESTRAVAMENTO DO CARTAO ANTES DE INICIALIZAR
  // Quando o Nano reinicia sem a energia cair - o que acontece toda vez
  // que a IDE grava um sketch, porque o upload reseta a placa pelo DTR -
  // o cartao continua no estado em que estava. Se ele parou no meio de
  // uma transferencia, segura a linha de dados e nunca responde ao
  // comando de inicializacao. So o corte de energia zerava isso, e era
  // por isso que tirar e recolocar o USB era o unico jeito de recuperar.
  //
  // O que destrava sem cortar energia: pelo menos 74 pulsos de clock com
  // o CS solto e a linha de dados em nivel alto. O cartao termina o byte
  // em que estava e volta para o estado ocioso. Aqui vao 100 pulsos, por
  // folga, a cerca de 100 kHz, que e a faixa que a especificacao manda
  // usar na inicializacao. E a mesma ideia dos nove pulsos do I2C mais
  // abaixo neste mesmo setup.
  //
  // Isso resolve o cartao preso no meio de uma transferencia. Nao resolve
  // um cartao que travou de outro jeito, nem um fio solto: nesses casos
  // o corte de energia continua sendo o unico caminho.
  // NAO HA MAIS NENHUM PREPARO MANUAL DO BARRAMENTO AQUI.
  // Tudo que eu tinha escrito a mao para "destravar" o cartao foi saindo
  // por partes, e cada remocao melhorou o resultado. O que restava eram
  // os pulsos de clock com o CS solto. Sao previstos na especificacao,
  // mas a biblioteca SdFat ja os emite dentro do begin(), e o sketch
  // cartao-so.ino - que nao faz nada disso e inicializa este mesmo
  // cartao - e a prova de que sao dispensaveis aqui.
  //
  // A partir desta versao a abertura do cartao no firmware e identica a
  // do cartao-so.ino: esperar, chamar begin(), e insistir se falhar.
  // Se ainda assim falhar, a diferenca deixa de ser software, porque nao
  // existe mais diferenca de software entre os dois.
  //
  // 4 MHz, nao 8: os tres fios de SPI atravessam a protoboard inteira, do
  // cartao na coluna 55 ate o Nano nas colunas 2 a 4, e jumper comprido
  // tem indutancia suficiente para sujar a borda do clock. A 4 MHz o
  // cartao ainda escreve muito mais rapido do que as 5 linhas por segundo
  // que o programa gera.
  //
  // Oito tentativas, com espera crescente: no pior caso somam 2,8 s na
  // partida, e so acontece quando o cartao esta mesmo ruim.
  while (!cartaoOk && tentativas < 8) {
    if (tentativas) delay(100UL * tentativas);
    tentativas++;

    if (!cartao.begin(PIN_SD_CS, SD_SCK_MHZ(4))) continue;

    // Procura o primeiro LOGnnn.CSV livre, para nao sobrescrever sessao
    // anterior. Nomes 8.3 porque nome longo custa flash a toa.
    strcpy(nomeLog, "LOG000.CSV");
    for (uint16_t i = 0; i < 1000; i++) {
      nomeLog[3] = '0' + (i / 100);
      nomeLog[4] = '0' + ((i / 10) % 10);
      nomeLog[5] = '0' + (i % 10);
      if (!cartao.exists(nomeLog)) break;
    }
    gravando = registro.open(nomeLog, O_WRONLY | O_CREAT | O_TRUNC);
    cartaoOk = true;
  }
#endif

  // Nove pulsos de clock antes de qualquer coisa. O estouro de tempo da
  // Wire, logo abaixo, impede o programa de travar, mas nao solta um
  // escravo que ficou parado no meio de um byte segurando a linha de
  // dados em nivel baixo. Para isso so clocando ele ate o fim do byte e
  // dando uma parada. Sem este trecho, um modulo que travou no uso
  // anterior deixa o barramento inutil mesmo depois de reiniciar, e o
  // sintoma e a tela congelada no ultimo texto que conseguiu escrever.
  pinMode(A4, INPUT);
  for (uint8_t i = 0; i < 9; i++) {
    pinMode(A5, OUTPUT);
    digitalWrite(A5, LOW);
    delayMicroseconds(6);
    pinMode(A5, INPUT);
    delayMicroseconds(6);
  }
  pinMode(A4, OUTPUT);                      // condicao de parada
  digitalWrite(A4, LOW);
  delayMicroseconds(6);
  pinMode(A5, INPUT);
  delayMicroseconds(6);
  pinMode(A4, INPUT);
  delayMicroseconds(6);

  Wire.begin();
  // Se um dos modulos travar o barramento com SDA preso em nivel baixo, a
  // biblioteca Wire fica presa para sempre e o aparelho congela. Com o
  // timeout ela desiste em 25 ms e reseta o barramento. Achado F9.
  Wire.setWireTimeout(25000, true);
  Wire.clearWireTimeoutFlag();
  // CINQUENTA QUILOHERTZ, NAO CEM.
  // CORRECAO DE UMA NOTA ANTERIOR MINHA: esta linha existia no
  // radio-parado.ino, mas NAO existia no radio-so.ino - e o radio-so fez
  // som a 100 kHz, que e o padrao. Entao os 50 kHz NAO explicam o silencio,
  // e eu nao vou fingir que explicam.
  //
  // Fica assim mesmo porque e margem de graca, nao porque e o conserto:
  // o modulo e alimentado em 3.3 V e puxado por resistores de 4,7 k, com
  // fios macho-femea soltos, e metade da velocidade da o dobro do tempo
  // para a borda de subida. O display tambem esta neste barramento e fica
  // mais lento, mas e texto de dezesseis colunas: nao se nota.
  Wire.setClock(50000);
  // Desliga os pull-ups internos de 5 V: o barramento e de 3.3 V e o radio
  // nao tolera mais que isso. Tem que vir depois de Wire.begin().
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);

  tela.begin();
  tela.setFont(u8x8_font_chroma48medium8_r);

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
  Serial.print(F("# cartao: "));
  if (gravando)      Serial.println(nomeLog);
  else if (cartaoOk) Serial.println(F("abriu o cartao, nao o arquivo"));
  else {
    Serial.println(F("NAO INICIALIZOU"));
    // O motivo, com nome e codigo, em vez de so o aviso. CMD0 sem
    // resposta aponta para fio ou alimentacao; erro em ACMD41 ou CMD58
    // aponta para o cartao; erro na montagem do volume quer dizer que o
    // cartao respondeu e o sistema de arquivos e que nao subiu.
    Serial.print(F("# motivo: "));
    cartao.initErrorPrint(&Serial);
  }
  // Quantas tentativas foram precisas. Numero maior que 1 com o cartao
  // montado quer dizer que a insistencia esta trabalhando. Numero 8 com
  // o cartao fora quer dizer que nem oito bastaram, e ai e hardware.
  Serial.print(F("# tentativas do cartao: ")); Serial.println(tentativas);
#endif

  Serial.print(F("# reinicios sem desligar: "));
  Serial.println(reinicios);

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
  Serial.println(F("ms,mhz,rssi,fm,emf,d_emf,rem,d_rem,tempC,mov1,mov2,presenca"));
#ifdef TEM_SD
  if (gravando) {
    // O motivo do reinicio tambem vai para o arquivo. Em campo nao existe
    // serial: se o aparelho travar dentro do cemiterio, a unica pista vai
    // ser esta linha no comeco do LOG seguinte.
    registro.print(F("# reinicios sem desligar: "));
    registro.println(reinicios);
    registro.println(F("ms,mhz,rssi,fm,emf,d_emf,rem,d_rem,tempC,mov1,mov2,presenca"));
    registro.sync();
  }
#endif

  // O watchdog so entra agora, no fim da partida. A calibracao sozinha
  // leva 3 s e a inicializacao do cartao pode levar mais: ligado antes,
  // ele reiniciaria o aparelho no meio da propria partida, de novo e de
  // novo. Quatro segundos e folgado para o laco, que roda a cada 200 ms.
  //
  // Isto nao conserta a causa do travamento: faz sozinho o que eu fazia
  // na mao, tirando e pondo o USB. Em campo, com a caixa fechada, e a diferenca
  // entre perder 10 segundos de log e perder a noite inteira.
  // Oito segundos, nao quatro. O laco roda a cada 200 ms, entao quatro
  // ja eram folgados para ele - mas uma escrita no cartao com o cartao
  // ruim pode passar de quatro segundos, e ai o watchdog reiniciava um
  // aparelho que nao estava travado. Com oito, so dispara em travamento
  // de verdade.
  wdt_enable(WDTO_8S);
}

void loop() {
  wdt_reset();

  const uint32_t agora = millis();

  if (agora - tRadio >= DWELL_MS) {
    tRadio = agora;
    // Sentido escolhido em SWEEP_DIR. A comparacao com CHAN_MIN + CHAN_STEP
    // na descida existe porque canal e sem sinal: subtrair antes de
    // comparar faria o valor dar a volta e virar um numero enorme.
    if (SWEEP_DIR > 0) {
      canal += CHAN_STEP;
      if (canal > CHAN_MAX) canal = CHAN_MIN;
    } else {
      if (canal < CHAN_MIN + CHAN_STEP) canal = CHAN_MAX;
      else                              canal -= CHAN_STEP;
    }
    sintoniza(canal);

    // Se a escrita falhou, o chip nao esta mais no barramento. Tenta
    // reanimar, no maximo uma vez a cada tres segundos. Enquanto nao
    // voltar, leRssi() mantem rssi em -1 e a tela mostra RF?, que e a
    // verdade: antes dela a tela continuava exibindo a frequencia subindo
    // como se o radio estivesse varrendo, um numero inventado pelo
    // proprio programa.
    if (!radioOk && agora - tRadioReset >= 3000) {
      tRadioReset = agora;
      wdt_reset();
      reinicializaRadio();
      Serial.print(F("# radio caiu, reinicializacao "));
      Serial.print(radioResets);
      Serial.println(radioOk ? F(": voltou") : F(": nao voltou"));
    }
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
#ifdef TEM_PIR2
    movimento2 = digitalRead(PIN_PIR2) == HIGH;
#endif
#ifdef TEM_BARRA
    atualizaBarra();
#endif
    leRssi();
    atualizaBase();

    emiteCsv(Serial, agora);
#ifdef TEM_SD
    if (gravando) {
      emiteCsv(registro, agora);
      // sync() e o que realmente grava no cartao e atualiza a FAT.
      // Dez linhas, nao cinquenta. A 5 linhas por segundo, cinquenta eram
      // 10 s de dados parados na memoria, e um arquivo que nunca chegasse
      // a cinquenta linhas sumia inteiro: a prova disso e que o nome
      // LOG001 foi reaproveitado depois de uma sessao interrompida, ou
      // seja, o arquivo anterior nunca existiu no diretorio. Com dez, a
      // janela de perda cai para 2 s.
      if (++linhasDesdeSync >= 10) {
        linhasDesdeSync = 0;
        registro.sync();
      }

      // DESISTIR DO CARTAO EM VEZ DE REINICIAR EM LACO.
      // Se o cartao falhar no meio da sessao, a SdFat marca o erro de
      // escrita e as chamadas seguintes podem demorar muito. Quando
      // demoram mais que o watchdog, o aparelho reinicia; na partida ele
      // reabre o cartao, falha de novo, e o ciclo recomeca. Era esse o
      // travamento em laco com SEM CARTAO na tela.
      //
      // Aqui o programa desiste de gravar e segue vivo: tela, serial e
      // sensores continuam funcionando, e a tela passa a mostrar SEM
      // CARTAO, que e a verdade. Perder o log e ruim; ficar reiniciando
      // sem parar e pior, porque perde tudo e ainda esconde a causa.
      if (registro.getWriteError()) {
        // DESISTIR NA PRIMEIRA FALHA ERA CEDO DEMAIS.
        // A versao anterior fechava o arquivo e desligava a gravacao
        // para sempre assim que uma escrita falhasse, e nada no programa
        // reabria o arquivo depois: so a queda de energia. A cinco
        // linhas por segundo, meia hora de sessao sao nove mil escritas,
        // e uma falhar em nove mil e normal num cartao em protoboard.
        // Uma em nove mil derrubava a sessao inteira.
        //
        // Agora o programa limpa o erro, reabre em modo de acrescimo e
        // segue. So desiste depois de cinco falhas seguidas, que ai nao
        // e tropeco, e defeito. O contador vai para a tela ao lado do
        // nome do arquivo: LOG001.CSV *3. Isso transforma uma falha
        // invisivel em numero - tres por hora e conviver, trinta por
        // minuto e ir atras do problema eletrico.
        registro.clearWriteError();
        registro.close();
        linhasBoas = 0;
        if (falhasTotal < 255) falhasTotal++;

        if (++falhasSeguidas >= 5) {
          gravando = false;
          Serial.println(F("# cartao desistiu apos 5 falhas seguidas"));
        } else {
          // O watchdog e de 8 s e a reabertura costuma levar poucos
          // milissegundos, mas cartao.begin() com o cartao mudo demora
          // mais. Um wdt_reset() aqui compra o laco inteiro de folga.
          wdt_reset();
          // Primeiro a tentativa barata, so reabrir. Se o cartao caiu do
          // barramento, reabrir nao basta e e preciso reinicializar.
          gravando = registro.open(nomeLog, O_WRONLY | O_CREAT | O_APPEND);
          if (!gravando && cartao.begin(PIN_SD_CS, SD_SCK_MHZ(4)))
            gravando = registro.open(nomeLog, O_WRONLY | O_CREAT | O_APPEND);
          Serial.print(F("# cartao falhou e "));
          Serial.print(gravando ? F("voltou") : F("nao voltou"));
          Serial.print(F(", falhas: "));
          Serial.println(falhasTotal);
        }
      } else if (++linhasBoas >= 50) {
        // Cinquenta linhas limpas, cerca de dez segundos. O que passou
        // foi tropeco isolado, nao uma sequencia: zera o contador de
        // seguidas para que falhas espalhadas ao longo de horas nao se
        // somem ate cinco e derrubem uma sessao saudavel.
        linhasBoas = 0;
        falhasSeguidas = 0;
      }
    } else if (nomeLog[0] && falhasSeguidas < 5 && agora - tCartao >= 5000) {
      // A BRECHA QUE FALTAVA FECHAR.
      // O bloco acima so roda com gravando verdadeiro. Quando a reabertura
      // imediata falhava, gravando ficava falso e nada mais no programa
      // tentava de novo: a gravacao morria ate a queda de energia, mesmo
      // que o cartao voltasse a funcionar um segundo depois. Foi o que o
      // log mostrou, duas vezes, com "cartao falhou e nao voltou".
      //
      // Agora tenta de novo a cada cinco segundos enquanto nao tiver
      // desistido de vez (cinco falhas seguidas). Cinco segundos e folgado
      // de proposito: com o cartao mudo, cartao.begin() demora, e tentar
      // a cada laco atrapalharia os sensores e a varredura.
      tCartao = agora;
      wdt_reset();
      gravando = registro.open(nomeLog, O_WRONLY | O_CREAT | O_APPEND);
      if (!gravando && cartao.begin(PIN_SD_CS, SD_SCK_MHZ(4)))
        gravando = registro.open(nomeLog, O_WRONLY | O_CREAT | O_APPEND);
      if (gravando) {
        linhasBoas = 0;
        Serial.println(F("# cartao voltou sozinho"));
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
