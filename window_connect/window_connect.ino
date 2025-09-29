#include <SoftwareSerial.h>

const char* ssid = "Lsy";
const char* password = "12345678";

// SoftwareSerial 설정: RX = D2, TX = D3
SoftwareSerial espSerial(11, 12);

void setup() {
  // SoftwareSerial 시작
  espSerial.begin(9600);

  // ESP8266 초기화
  sendCommand("AT+RST", 1000);
  delay(1000);

  // Wi-Fi 모드 설정: Station 모드
  sendCommand("AT+CWMODE=1", 1000);

  // Wi-Fi 네트워크에 연결
  String cmd = "AT+CWJAP=\"" + String(ssid) + "\",\"" + String(password) + "\"";
  sendCommand(cmd, 5000);

  // IP 주소 확인
  sendCommand("AT+CIFSR", 1000);

  // Serial.print("Connected to: ");
  // Serial.println(WiFi.SSID());
}

void loop() {
  // 메인 루프
}

void sendCommand(String command, int timeout) {
  String response = "";

  espSerial.println(command);
  long int time = millis();

  while ((time + timeout) > millis()) {
    while (espSerial.available()) {
      char c = espSerial.read();
      response += c;
    }
  }

  // 응답 처리 (필요에 따라 수정)
  if (response.length() > 0) {
    // 예: LED로 상태 표시
    if (response.indexOf("WIFI CONNECTED") != -1) {
      // Wi-Fi 연결 성공 시 LED 켜기
      digitalWrite(LED_BUILTIN, HIGH);
    } else if (response.indexOf("WIFI DISCONNECT") != -1) {
      // Wi-Fi 연결 해제 시 LED 끄기
      digitalWrite(LED_BUILTIN, LOW);
    }
  }
}
