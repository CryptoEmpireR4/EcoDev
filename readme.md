Proyecto de transformación digital, monitoreo ambiental y telemetría desarrollado para la Feria de Ciencias. El sistema realiza la captura analógica y digital de variables críticas y las transmite en tiempo real a la nube utilizando arquitectura de vanguardia.

## 🛠️ Tecnologías Utilizadas
* **Hardware:** ESP32-C3 Super Mini.
* **Sensores:** MQ-2 (Gas/Humo) y DHT11 (Temperatura y Humedad).
* **Firmware:** C++ con PlatformIO (Framework Arduino), utilizando la API REST de Cloud Firestore.
* **Backend:** Cloud Firestore (Base de datos NoSQL orientada a documentos).
* **Frontend:** Angular con renderizado de datos en tiempo real y gráficos dinámicos.

## 📡 Estructura del JSON enviado a Firestore
Cada 5 segundos, la microestación realiza un bypass de red y envía el siguiente payload de manera atómica a la colección `mediciones`:
* `nombre_estacion` (String) -> Identificador de la microestación.
* `latitud` / `longitud` (Double) -> Coordenadas fijas de posicionamiento geográfico.
* `gas_raw` (Integer) -> Lectura analógica directa del sensor MQ-2.
* `temperatura` / `humedad` (Double) -> Variables climáticas procesadas del DHT11.

> ⏱️ **Nota sobre la estampa de tiempo:** Para optimizar los recursos de hardware y evitar el uso de clientes NTP en la placa, la fecha y hora son calculadas automáticamente por el servidor de Google mediante el metadato nativo `createTime` al momento del ingreso del documento.
EOF