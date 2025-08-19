#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

// WiFi & server config
const char* ssid = "OPPO A54";
const char* password = "22223333";
const char* serverUrl = "http://aquator.my.id/api/sensor";

WiFiClient client;

// Timer
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 30000; // 30 detik

// Buffer data terbaru
String latestData = "";

bool sendDataToServer(String data) {
  float ph = -1, suhu = -1, kekeruhan = -1;

  int idxPH = data.indexOf("PH:");
  int idxNTU = data.indexOf("NTU:");
  int idxTEMP = data.indexOf("TEMP:");

  if (idxPH != -1) {
    int endPH = data.indexOf(";", idxPH);
    ph = data.substring(idxPH + 3, endPH).toFloat();
  }

  if (idxNTU != -1) {
    int endNTU = data.indexOf(";", idxNTU);
    kekeruhan = data.substring(idxNTU + 4, endNTU).toFloat();
  }

  if (idxTEMP != -1) {
    int endTEMP = data.indexOf(";", idxTEMP);
    suhu = data.substring(idxTEMP + 5, endTEMP).toFloat();
  }

  if (ph >= 0 && suhu >= 0 && kekeruhan >= 0 && WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(client, serverUrl);
    http.addHeader("Content-Type", "application/json");

    String postData = "{\"ph\":" + String(ph, 2) +
                      ",\"suhu\":" + String(suhu, 2) +
                      ",\"kekeruhan\":" + String(kekeruhan, 2) + "}";

    Serial.println("📤 Mengirim data: " + postData);
    int httpCode = http.POST(postData);

    if (httpCode > 0) {
      Serial.println("✅ Respons: " + http.getString());
      http.end();
      return true;
    } else {
      Serial.println("❌ Kirim gagal. Kode: " + String(httpCode));
      Serial.println(http.errorToString(httpCode));
      http.end();
      return false;
    }
  } else {
    Serial.println("⚠️ Data tidak valid atau WiFi tidak terhubung.");
    return false;
  }
}

void setup() {
  Serial.begin(9600);
  WiFi.begin(ssid, password);
  Serial.println("🔌 Menghubungkan ke WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n📶 Terhubung ke WiFi!");
  Serial.println("🟢 ESP8266 siap menerima data dari ATmega...");
}

void loop() {
  // Terima data dari Arduino
  if (Serial.available()) {
    String incoming = Serial.readStringUntil('\n');
    incoming.trim();
    if (incoming.startsWith("PH:")) {
      latestData = incoming;
      Serial.println("📥 Data diterima: " + latestData);
    }
  }

  // Kirim data terbaru jika waktunya
  if (millis() - lastSendTime >= sendInterval && latestData != "") {
    sendDataToServer(latestData);
    lastSendTime = millis();
  }

  delay(100);
}
