#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHTStable.h> // Librería para el DHT11 en ESP32-C3

// 📶 CONFIGURACIÓN DE TU RED (Dejá los datos de la red que te funcionó)
#define WIFI_SSID "Clarofibra384DeptoC"
#define WIFI_PASSWORD "14140199"

// 🔗 URL DIRECTA DE LA API DE CLOUD FIRESTORE (Colección: mediciones)
const String FIRESTORE_URL = "https://firestore.googleapis.com/v1/projects/deveco-feria-87930/databases/(default)/documents/mediciones";

// 📍 DATOS FIJOS DE LA ESTACIÓN (Ubicación en Río Cuarto)
const String estacion_id = "Rio Cuarto";
const String latitud = "-33.1234";  
const String longitud = "-64.3456";

// Pines físicos de la Super Mini
#define MQ2PIN 0           // GPIO 0 (Sensor Gas)
#define DHTPIN 1           // GPIO 1 (Sensor DHT11)
#define LED_VERDE_TX 2     // GPIO 2 (LED Verde Transmisión)
#define LED_ROJO_ALERTA 3  // GPIO 3 (LED Rojo Alerta)

DHTStable DHT; // Objeto del sensor de temperatura/humedad

unsigned long sendDataPrevMillis = 0;
const int UMBRAL_GAS = 700; 

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println("\n--- ESTACIÓN TELEMÉTRICA DEV-ECO (FIRESTORE PRO) ---");

    // Configuración de pines de entrada y salida
    pinMode(MQ2PIN, INPUT);
    pinMode(LED_VERDE_TX, OUTPUT);
    pinMode(LED_ROJO_ALERTA, OUTPUT);
    digitalWrite(LED_VERDE_TX, LOW);
    digitalWrite(LED_ROJO_ALERTA, LOW);

    // 🧹 Limpieza inicial del chip WiFi para evitar cuelgues
    WiFi.disconnect(true);
    delay(1000); 

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("[WIFI] Conectando a la red");
    
    int intentos = 0;
    while (WiFi.status() != WL_CONNECTED && intentos < 20) {
        delay(1000); 
        Serial.print(".");
        intentos++;
    }
    
    if(WiFi.status() == WL_CONNECTED) {
        Serial.println("\n[WIFI] ¡Conectado con éxito!");
        Serial.printf("[WIFI] IP asignada: %s\n", WiFi.localIP().toString().c_str());
        Serial.println("[SYSTEM] Microestación lista para transmitir.");
    } else {
        Serial.println("\n❌ [WIFI] Error crítico. Reiniciando para reintentar...");
        delay(3000);
        ESP.restart(); // Auto-reinicio estratégico
    }
}

void loop() {
    // 1. Lectura de los sensores
    int chk = DHT.read11(DHTPIN);
    bool dhtOk = (chk == 0); // Si da 0, leyó perfecto
    
    float humedad = DHT.getHumidity();
    float temperatura = DHT.getTemperature();
    int mq2Raw = analogRead(MQ2PIN);

    // Monitor serie local (para control de ustedes en la compu)
    if (dhtOk) {
        Serial.printf("En vivo -> T: %.1fC | H: %.0f%% | Gas: %d\n", temperatura, humedad, mq2Raw);
    } else {
        Serial.printf("En vivo -> [Fallo DHT11 - Código Error: %d] | Gas: %d\n", chk, mq2Raw);
    }

    // 🔴 CONTROL DEL LED ROJO (Alerta por presencia de Gas)
    if (mq2Raw > UMBRAL_GAS) { 
        digitalWrite(LED_ROJO_ALERTA, HIGH); 
    } else {
        digitalWrite(LED_ROJO_ALERTA, LOW);  
    }

    // 2. 🔥 ENVÍO CON POST A CLOUD FIRESTORE (Cada 5 segundos)
    if (WiFi.status() == WL_CONNECTED && (millis() - sendDataPrevMillis > 5000 || sendDataPrevMillis == 0)) {
        sendDataPrevMillis = millis();

        Serial.println("----------------------------------------");
        Serial.println("Insertando nuevo documento en Firestore...");
        
        // 🟢 Prendemos el LED verde mientras dure la transmisión de datos
        digitalWrite(LED_VERDE_TX, HIGH); 

        // Armamos el JSON formateado según la sintaxis estricta de Firestore REST API
        String datosJson = "{";
        datosJson.concat("\"fields\":{");
        
        datosJson.concat("\"estacion_id\":{\"stringValue\":\"" + estacion_id + "\"},");
        datosJson.concat("\"latitud\":{\"doubleValue\":" + latitud + "},");
        datosJson.concat("\"longitud\":{\"doubleValue\":" + longitud + "},");
        
        datosJson.concat("\"co2\":{\"integerValue\":");
        datosJson.concat(mq2Raw);
        datosJson.concat("},");
        
        datosJson.concat("\"temperatura\":{\"doubleValue\":");
        datosJson.concat(dhtOk ? String(temperatura, 1) : "0.0");
        datosJson.concat("},");
        
        datosJson.concat("\"humedad\":{\"doubleValue\":");
        datosJson.concat(dhtOk ? String(humedad, 0) : "0.0");
        datosJson.concat("}"); // El último campo no lleva coma
        
        datosJson.concat("}"); // Cierra fields
        datosJson.concat("}"); // Cierra el JSON principal

        HTTPClient http;
        http.begin(FIRESTORE_URL);
        http.addHeader("Content-Type", "application/json");

        // Mandamos el paquete de datos a Google
        int httpResponseCode = http.POST(datosJson);

        if (httpResponseCode > 0) {
            Serial.print("¡Insert exitoso en Firestore! Código HTTP: ");
            Serial.println(httpResponseCode); // 200 o 201 significa éxito rotundo
            Serial.print("Datos enviados: "); Serial.println(datosJson);
            digitalWrite(LED_VERDE_TX, HIGH); delay(80);
            digitalWrite(LED_VERDE_TX, LOW);  delay(80);
            digitalWrite(LED_VERDE_TX, HIGH); delay(80);
            digitalWrite(LED_VERDE_TX, LOW);
        } else {
            Serial.print("Error al insertar en Firestore: ");
            Serial.println(http.errorToString(httpResponseCode).c_str());
        }

        http.end(); 
        
        // 🟢 Apagamos el LED verde (Transmisión finalizada)
        digitalWrite(LED_VERDE_TX, LOW); 
    }

    delay(300000); // Pequeña pausa para no saturar el procesador
}