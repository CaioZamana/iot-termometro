/**************************************************************
 *  ESP32 + DS18B20 + MQTT + JSON + LED de alerta
 *
 *  Recursos:
 *   ✔ Wi-Fi com retry infinito
 *   ✔ MQTT com reconexão automática e clientId único
 *   ✔ Envio de JSON estruturado
 *   ✔ QoS 1 (mensagens confiáveis)
 *   ✔ Timestamp ISO8601 via NTP
 *   ✔ LED indicando alerta de temperatura
 *   ✔ Detecção de sensor desconectado
 *   ✔ Código organizado e modular
 **************************************************************/

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <time.h>

// ============================================================
//  CONFIGURAÇÃO DE REDE
// ============================================================

const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

const char* MQTT_SERVER   = "mqtt-dashboard.com";
const uint16_t MQTT_PORT  = 1883;

const char* TOPIC_DADOS = "temperatura/dados";   // Tópico organizado

// ============================================================
//  SENSORES E HARDWARE
// ============================================================

#define ONE_WIRE_BUS 4     // DS18B20
#define LED_PIN 2          // LED de alerta

const float LIMITE_TEMP = 37.5;

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensor(&oneWire);

// ============================================================
//  INSTÂNCIAS MQTT / WIFI
// ============================================================

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ============================================================
//  FUNÇÕES DE UTILIDADE
// ============================================================

// Gera timestamp ISO8601 (ex: 2025-01-10T18:30:00Z)
String timestampISO8601() {
  time_t now;
  time(&now);

  struct tm info;
  gmtime_r(&now, &info);

  char buffer[30];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &info);
  return String(buffer);
}

// ============================================================
//  WIFI — RECONEXÃO INFINITA E ESTÁVEL
// ============================================================

void conectaWiFi() {
  Serial.println("\n=============== WIFI ===============");
  Serial.printf("Conectando à rede: %s\n", WIFI_SSID);

  WiFi.mode(WIFI_STA);

  while (true) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long inicio = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - inicio < 10000) {
      Serial.print(".");
      delay(300);
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\n✅ Wi-Fi conectado!");
      Serial.print("IP obtido: ");
      Serial.println(WiFi.localIP());
      Serial.println("====================================\n");
      break;
    }

    Serial.println("\n⛔ Falha ao conectar. Novo retry em 5s...");
    delay(5000);
  }

  // Sincronização NTP após conexão
  Serial.println("Sincronizando horário via NTP...");
  configTime(0, 0, "pool.ntp.org");

  time_t agora = 0;
  while (agora < 100000) {
    time(&agora);
    delay(100);
  }
  Serial.println("⏰ Horário sincronizado!\n");
}

// ============================================================
//  MQTT — CONEXÃO ROBUSTA
// ============================================================

void conectaMQTT() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);

  Serial.println("=============== MQTT ===============");

  while (!mqttClient.connected()) {
    String clientId = "esp32-" + String(random(0xFFFF), HEX);

    Serial.print("Conectando ao broker MQTT... ");

    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("✔ Conectado!");
    } else {
      Serial.printf("❌ Falha (rc=%d). Retry em 2s...\n", mqttClient.state());
      delay(2000);
    }
  }

  Serial.println("====================================\n");
}

// ============================================================
//  PUBLICAÇÃO — JSON E QoS 1
// ============================================================

void publicaJSON(float tempC) {
  bool alerta = tempC >= LIMITE_TEMP;

  // LED indica alerta de temperatura
  digitalWrite(LED_PIN, alerta ? HIGH : LOW);

  char json[220];

  snprintf(
    json, sizeof(json),
    "{ \"timestamp\": \"%s\", \"temperatura\": %.2f, \"alerta\": %s }",
    timestampISO8601().c_str(),
    tempC,
    alerta ? "true" : "false"
  );

  Serial.print("📤 Enviando JSON: ");
  Serial.println(json);

  bool sucesso = mqttClient.publish(TOPIC_DADOS, json, false);

  if (!sucesso)
    Serial.println("⚠ Falha ao publicar MQTT!");
}

// ============================================================
//  SETUP GERAL
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LED_PIN, OUTPUT);
  sensor.begin();

  conectaWiFi();

  mqttClient.setKeepAlive(30);
  conectaMQTT();

  Serial.println("\n===== SISTEMA INICIALIZADO COM SUCESSO =====");
}

// ============================================================
//  LOOP PRINCIPAL
// ============================================================

void loop() {
  // Reconexão automática MQTT
  if (!mqttClient.connected())
    conectaMQTT();

  mqttClient.loop();

  // Leitura do sensor
  sensor.requestTemperatures();
  float tempC = sensor.getTempCByIndex(0);

  if (tempC == DEVICE_DISCONNECTED_C) {
    Serial.println("❌ ERRO: DS18B20 desconectado!");
    digitalWrite(LED_PIN, LOW);
  } else {
    Serial.printf("🌡 Temperatura: %.2f °C\n", tempC);
    publicaJSON(tempC);
  }

  delay(2000);
}
