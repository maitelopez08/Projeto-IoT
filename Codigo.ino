#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==== PINOS (ESP32-C6) ====
#define LED_PIN     2
#define BUZZER_PIN  5
#define BOTAO_PIN   6
#define POT_PIN     4
#define SERVO_PIN   3

// Wi-Fi e Telegram
const char* ssid = "Maite";
const char* password = "------";

String BOT_TOKEN = "-----";
String CHAT_ID   = "-----";

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

unsigned long ultimaMensagem = 0;

bool alertaAtivo = false;
bool portaAberta = false;

String medicamento = "Nenhum";
String horario     = "00:00";

// ===== SERVO =====
void moverServo(int angulo) {
  int pulseMin = 500;
  int pulseMax = 2500;

  int pulse = map(angulo, 0, 180, pulseMin, pulseMax);
  int duty = map(pulse, 0, 20000, 0, 255);

  analogWrite(SERVO_PIN, duty);
}

// ===== ALERTA =====
void iniciarAlerta() {
  alertaAtivo = true;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tomar: ");
  lcd.print(medicamento);
  lcd.setCursor(0, 1);
  lcd.print("Horario: ");
  lcd.print(horario);

  digitalWrite(LED_PIN, HIGH);

  bot.sendMessage(CHAT_ID, "⏰ ALERTA! Tomar: " + medicamento, "");
}

void encerrarAlerta() {
  alertaAtivo = false;
  digitalWrite(LED_PIN, LOW);
  analogWrite(BUZZER_PIN, 0);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Medicamento");
  lcd.setCursor(0, 1);
  lcd.print("Confirmado!");

  bot.sendMessage(CHAT_ID, "✔ Alerta confirmado!", "");
}

// ===== PORTA =====
void abrirPorta() {
  portaAberta = true;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Abrindo Porta...");
  moverServo(90);
  delay(800);

  lcd.setCursor(0, 1);
  lcd.print("Porta Aberta");
}

void fecharPorta() {
  portaAberta = false;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Fechando Porta...");
  moverServo(0);
  delay(800);

  lcd.setCursor(0, 1);
  lcd.print("Porta Fechada");
}

// ===== RECEBER MENSAGENS DO TELEGRAM =====
void verificarTelegram() {
  int novasMsg = bot.getUpdates(bot.last_message_received + 1);

  while (novasMsg) {
    for (int i = 0; i < novasMsg; i++) {

      String texto = bot.messages[i].text;
      String chat  = bot.messages[i].chat_id;

      if (chat != CHAT_ID) continue;

      // /med nome
      if (texto.startsWith("/med ")) {
        medicamento = texto.substring(5);
        bot.sendMessage(CHAT_ID, "Medicamento atualizado para: " + medicamento, "");
      }

      // /hora 12:30
      else if (texto.startsWith("/hora ")) {
        horario = texto.substring(6);
        bot.sendMessage(CHAT_ID, "Horario atualizado para: " + horario, "");
      }

      else if (texto == "/abrir") {
        abrirPorta();
      }
      else if (texto == "/fechar") {
        fecharPorta();
      }
      else if (texto == "/alerta") {
        iniciarAlerta();
      }
      else {
        bot.sendMessage(CHAT_ID, "Comandos:\n/med DIPIRONA\n/hora 14:00\n/alerta\n/abrir\n/fechar", "");
      }
    }

    novasMsg = bot.getUpdates(bot.last_message_received + 1);
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BOTAO_PIN, INPUT_PULLUP);

  analogWrite(BUZZER_PIN, 0);
  analogWrite(SERVO_PIN, 0);

  moverServo(0);

  // LCD
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Conectando WiFi");

  // WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
  }

  secured_client.setInsecure();

  lcd.clear();
  lcd.print("WiFi Conectado!");
  delay(800);

  lcd.clear();
  lcd.print("Telegram OK!");
  delay(800);

  lcd.clear();
}

void loop() {
  int botao = digitalRead(BOTAO_PIN);

  // === BOTÃO ===
  if (alertaAtivo && botao == LOW) {
    encerrarAlerta();
    abrirPorta();
    delay(300);
  }
  else if (portaAberta && botao == LOW) {
    fecharPorta();
    delay(300);
  }

  // === BUZZER LIGADO ===
  if (alertaAtivo) {
    int leitura = analogRead(POT_PIN);
    int volume = map(leitura, 0, 4095, 80, 255);

    analogWrite(BUZZER_PIN, volume);
  }

  // === TELEGRAM A CADA 1s ===
  if (millis() - ultimaMensagem > 1000) {
    verificarTelegram();
    ultimaMensagem = millis();
  }
}


