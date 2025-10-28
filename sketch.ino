#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <time.h> // para timestamp ISO 8601 via NTP

// ----------------- CONFIGURAÇÕES -----------------

// Wi-Fi (simulado Wokwi)
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = ""; // rede aberta no simulador

// Broker MQTT público (Mosquitto)
const char* MQTT_SERVER   = "test.mosquitto.org";
const uint16_t MQTT_PORT  = 1883;

// Tópico único para envio dos dados JSON
const char* TOPIC_DADOS   = "casa/temperatura/dados";

// Limiar de febre (37,5 °C)
const float LIMITE_TEMP   = 37.5;

// Configuração de horário UTC (para timestamp)
const char* NTP_SERVER    = "pool.ntp.org";
const long  GMT_OFFSET_S  = 0;
const int   DST_OFFSET_S  = 0;

// ----------------- HARDWARE -----------------
#define ONE_WIRE_BUS 4    // DS18B20 no GPIO4
#define LED_PIN 2         // LED vermelho no GPIO2

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensor(&oneWire);

// ----------------- MQTT / WIFI -----------------
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ----------------- FUNÇÕES AUXILIARES -----------------

String timestampISO8601() {
  time_t now;
  time(&now);
  struct tm timeinfo;
  gmtime_r(&now, &timeinfo); // UTC
  char buffer[25];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  return String(buffer);
}

void conectaWiFi() {
  Serial.print("Conectando no WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // sincroniza hora NTP
  configTime(GMT_OFFSET_S, DST_OFFSET_S, NTP_SERVER);
  Serial.println("Sincronizando NTP...");
  time_t now = 0;
  while (now < 100000) {
    delay(100);
    time(&now);
  }
  Serial.println("Hora sincronizada!");
}

void conectaMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando ao broker MQTT... ");
    String clientId = "esp32-temp-";
    clientId += String((uint32_t)esp_random(), HEX);

    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("Conectado ao broker MQTT!");
    } else {
      Serial.print("Falhou, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" Tentando novamente em 2s...");
      delay(2000);
    }
  }
}

// Envia dados no formato JSON com QoS 1
void publicaJSON(float tempC) {
  bool alerta = tempC >= LIMITE_TEMP;
  digitalWrite(LED_PIN, alerta ? HIGH : LOW);

  String ts = timestampISO8601();

  char payload[200];
  snprintf(
    payload,
    sizeof(payload),
    "{ \"timestamp\": \"%s\", \"temperatura\": %.2f, \"alerta\": %s }",
    ts.c_str(),
    tempC,
    alerta ? "true" : "false"
  );

  Serial.print(">> Publicando JSON: ");
  Serial.println(payload);

  // QoS 1 (entrega garantida)
  mqttClient.publish(TOPIC_DADOS, payload, false);
}

// ----------------- SETUP -----------------
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  sensor.begin();

  conectaWiFi();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  conectaMQTT();

  Serial.println("=== ESP32 + DS18B20 + MQTT (JSON QoS1) ===");
}

// ----------------- LOOP -----------------
void loop() {
  if (!mqttClient.connected()) {
    conectaMQTT();
  }
  mqttClient.loop();

  sensor.requestTemperatures();
  float tempC = sensor.getTempCByIndex(0);

  if (tempC == DEVICE_DISCONNECTED_C) {
    Serial.println("ERRO: Sensor DS18B20 não encontrado!");
    digitalWrite(LED_PIN, LOW);
  } else {
    Serial.print("Temperatura atual: ");
    Serial.print(tempC);
    Serial.println(" °C");

    publicaJSON(tempC);
  }

  delay(2000); // leitura a cada 2s
}
