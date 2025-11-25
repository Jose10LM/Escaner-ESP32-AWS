// ESP32 — Escáner Wi-Fi + BLE + Envío a AWS (HTTP POST) + Distancia aprox

#include <WiFi.h>
#include <HTTPClient.h>
#include <BLEDevice.h>
#include <math.h>

///////////////////////
// CONFIGURACIÓN WiFi
///////////////////////
const char* WIFI_SSID     = "Redmi"Note 14 Pro+ 5G;     // TU RED
const char* WIFI_PASSWORD = "joya1410";   // TU CONTRASEÑA

// URL de tu servidor en Amazon (EC2 con Apache/PHP)
const char* SERVER_URL = "http://18.222.185.150 /guardar_scan.php";

BLEScan* bleScan;

////////////////////////////////////////////////
// Estimar distancia (en metros) a partir del RSSI
////////////////////////////////////////////////
float estimateDistance(int rssi) {
  const int txPower = -59;   // RSSI típico a 1m (ajustable)
  const float n = 2.0f;      // factor de propagación (entorno abierto aprox)

  float expo = (txPower - rssi) / (10.0f * n);
  return pow(10.0f, expo);
}

////////////////////////////////////////////////
// Función para conectarse al WiFi (internet)
////////////////////////////////////////////////
void conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.printf("Conectando a WiFi: %s\n", WIFI_SSID);
  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 30) {
    delay(500);
    Serial.print(".");
    intentos++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Conectado. IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n[WiFi] NO se pudo conectar :(");
  }
}

//////////////////////////////
// Escaneo WiFi + JSON
//////////////////////////////
String scanWiFiJSON() {
  Serial.println("\n--- Escaneando WiFi ---");

  int n = WiFi.scanNetworks(false, true);
  Serial.printf("[WiFi] Redes: %d\n", n);

  String json = "\"wifi\":[";
  for (int i = 0; i < n; i++) {
    String ssid   = WiFi.SSID(i);
    int32_t rssi  = WiFi.RSSI(i);
    int32_t ch    = WiFi.channel(i);
    wifi_auth_mode_t enc = WiFi.encryptionType(i);
    String bssid  = WiFi.BSSIDstr(i);
    float dist    = estimateDistance(rssi);

    Serial.printf("%2d) SSID:%s  RSSI:%d dBm  CH:%d  ENC:%d  BSSID:%s  DIST:%.2f m\n",
                  i + 1, ssid.c_str(), rssi, ch, (int)enc, bssid.c_str(), dist);

    json += "{";
    json += "\"ssid\":\""  + ssid + "\",";
    json += "\"bssid\":\"" + bssid + "\",";
    json += "\"rssi\":"    + String(rssi) + ",";
    json += "\"channel\":" + String(ch)   + ",";
    json += "\"enc\":"     + String((int)enc) + ",";
    json += "\"dist_m\":"  + String(dist, 2);
    json += "}";

    if (i < n - 1) json += ",";
  }
  json += "]";

  WiFi.scanDelete();
  return json;
}

//////////////////////////////
// Helper: binario -> HEX (para String)
//////////////////////////////
String toHex(const String& data) {
  String out;
  char buf[4];
  for (size_t i = 0; i < data.length(); i++) {
    sprintf(buf, "%02X", (uint8_t)data[i]);
    out += buf;
  }
  return out;
}

//////////////////////////////
// Escaneo BLE + JSON
//////////////////////////////
String scanBLEJSON(uint32_t seconds = 6) {
  Serial.println("\n--- Escaneando BLE ---");

  bleScan->setActiveScan(true);
  bleScan->setInterval(45);
  bleScan->setWindow(30);

  bleScan->start(seconds, false); // escaneo bloqueante
  BLEScanResults* results = bleScan->getResults();
  int n = results->getCount();

  Serial.printf("[BLE] Dispositivos: %d\n", n);

  String json = "\"ble\":[";
  for (int i = 0; i < n; i++) {
    BLEAdvertisedDevice d = results->getDevice(i);

    String name = d.getName().c_str();
    String mac  = d.getAddress().toString().c_str();
    int rssi    = d.getRSSI();
    int advType = (int)d.getAdvType();

    // Manufacturer data como String
    String md    = d.getManufacturerData().c_str();
    String mdHex = toHex(md);

    // UUID de servicio principal (si hay)
    String serviceUUID = "";
    if (d.haveServiceUUID()) {
      serviceUUID = d.getServiceUUID().toString().c_str();
    }

    float dist = estimateDistance(rssi);

    Serial.printf("%2d) NAME:%s  MAC:%s  RSSI:%d  ADV:%d  MANUF:%s  SVC_UUID:%s  DIST:%.2f m\n",
                  i + 1,
                  name.c_str(),
                  mac.c_str(),
                  rssi,
                  advType,
                  mdHex.c_str(),
                  serviceUUID.c_str(),
                  dist);

    json += "{";
    json += "\"name\":\"" + name + "\",";
    json += "\"mac\":\""  + mac  + "\",";
    json += "\"rssi\":"   + String(rssi) + ",";
    json += "\"adv_type\":"+ String(advType) + ",";
    json += "\"manufacturer_data\":\"" + mdHex + "\",";
    json += "\"service_uuid\":\"" + serviceUUID + "\",";
    json += "\"dist_m\":" + String(dist, 2);
    json += "}";

    if (i < n - 1) json += ",";
  }
  json += "]";

  bleScan->clearResults();
  return json;
}

////////////////////////////////////////
// Enviar JSON al servidor en AWS (HTTP)
////////////////////////////////////////
void enviarAServidor(const String& jsonBody) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[HTTP] No hay conexión WiFi. Reintentando conexión...");
    conectarWiFi();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[HTTP] Sigue sin conexión. No se envía.");
      return;
    }
  }

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");

  Serial.println("\n[HTTP] Enviando JSON al servidor...");
  Serial.println(jsonBody);

  int httpCode = http.POST(jsonBody);
  if (httpCode > 0) {
    String respuesta = http.getString();
    Serial.printf("[HTTP] Código: %d, Respuesta: %s\n", httpCode, respuesta.c_str());
  } else {
    Serial.printf("[HTTP] Error en POST: %s\n", http.errorToString(httpCode).c_str());
  }
  http.end();
}

//////////////////////////////
// SETUP
//////////////////////////////
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== ESP32 Escáner Wi-Fi + BLE + AWS ===");

  // Conectar a WiFi (internet)
  conectarWiFi();

  // Inicializar BLE
  BLEDevice::init("");
  bleScan = BLEDevice::getScan();

  // Primer barrido
  String wifiJson = scanWiFiJSON();
  String bleJson  = scanBLEJSON(6);

  // Construir JSON completo
  String json = "{";
  json += "\"device_id\":\"esp32-scanner-1\",";
  json += "\"ts_ms\":" + String(millis()) + ",";
  json += wifiJson + ",";
  json += bleJson;
  json += "}";

  // Enviar a Amazon
  enviarAServidor(json);
}

//////////////////////////////
// LOOP: repetir cada 30 s
//////////////////////////////
void loop() {
  static unsigned long t0 = 0;
  if (millis() - t0 > 30000) {   // 30 000 ms = 30 s
    t0 = millis();

    String wifiJson = scanWiFiJSON();
    String bleJson  = scanBLEJSON(6);

    String json = "{";
    json += "\"device_id\":\"esp32-scanner-1\",";
    json += "\"ts_ms\":" + String(millis()) + ",";
    json += wifiJson + ",";
    json += bleJson;
    json += "}";

    enviarAServidor(json);
  }
}
