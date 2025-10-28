# 🧠 Monitoramento de Temperatura Corporal com ESP32 e MQTT  

## 📋 Descrição  
Este projeto implementa um sistema de monitoramento de temperatura corporal utilizando um **ESP32**, **sensor DS18B20** e um **LED indicador de febre**.  
Os dados são enviados periodicamente via **protocolo MQTT** em formato **JSON**, permitindo acompanhamento remoto em tempo real através de dashboards (ex: HiveMQ Web Client, Node-RED, etc.).  

---

## ⚙️ Funcionalidades  
- Leitura contínua da temperatura corporal (DS18B20 – protocolo OneWire)  
- Envio periódico dos dados em JSON:  
  ```json
  {
    "timestamp": "2025-09-28T12:30:00Z",
    "temperatura": 38.2,
    "alerta": true
  }
  ```
- Lógica de alerta: LED vermelho acende para **temperaturas ≥ 37,5 °C**  
- Conexão automática ao Wi-Fi e ao broker MQTT  
- Sincronização de tempo via NTP para geração de timestamps ISO 8601  

---

## 🧩 Componentes Utilizados  

| Componente | Função Principal |
|-------------|------------------|
| **ESP32 DevKit v1** | Processamento e comunicação MQTT |
| **Sensor DS18B20** | Medição da temperatura corporal |
| **LED vermelho 5 mm + resistor 220 Ω** | Indicação visual de febre |
| **Resistor 4,7 kΩ** | Pull-up para linha de dados do DS18B20 |
| **Protoboard e jumpers** | Interligação dos componentes |
| **Cabo USB** | Alimentação e upload do firmware |

---

## 🔌 Conexões  

- **DS18B20:**  
  - VCC → 3V3  
  - GND → GND  
  - DATA → GPIO 4 (com resistor de 4,7 kΩ para 3V3)  
- **LED vermelho:**  
  - Anodo → GPIO 2 (via resistor de 220 Ω)  
  - Catodo → GND  

---

## 🧰 Ferramentas e Bibliotecas  

- **Arduino IDE** (compilação e upload)  
- **Bibliotecas:**  
  - `WiFi.h`  
  - `PubSubClient.h`  
  - `OneWire.h`  
  - `DallasTemperature.h`  
- **Simulador:** [Wokwi](https://wokwi.com/)  
- **Broker MQTT:** [test.mosquitto.org](https://test.mosquitto.org/)  

---

## 🚀 Execução  

1. Abra o projeto na **Arduino IDE**.  
2. Instale as bibliotecas listadas acima.  
3. Selecione a placa **ESP32 DevKit v1**.  
4. Faça o upload do código.  
5. Acompanhe as mensagens no **Serial Monitor** ou em um **cliente MQTT** (ex: HiveMQ).  

---

## 📈 Exemplo de Publicação MQTT  

Tópico:  
```
casa/temperatura/dados
```

Payload:  
```json
{
  "timestamp": "2025-10-27T18:05:00Z",
  "temperatura": 36.8,
  "alerta": false
}
```

---

## 📚 Referências  
- GUBBI, J. et al. *Internet of Things (IoT): A vision, architectural elements, and future directions.* FGCS, 2013.  
- MONK, S. *Programming Arduino Next Steps.* McGraw-Hill, 2017.  
- MAXIM INTEGRATED. *DS18B20 Datasheet*, 2025.  
- IBM. *MQTT Protocol Overview.*, 2025.  
