#include <SoftwareSerial.h>
#include "DHT.h"
#define DHTPIN 8
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

#define DEBUG true
SoftwareSerial esp8266(2, 3); 


const String SERVER_IP = "192.168.0.14"; 
const int SERVER_PORT = 5000;
const String SERVER_PATH = "/data";

void setup() {
  Serial.begin(9600);
  esp8266.begin(9600);

  dht.begin();
  delay(2000);

  // ESP 초기화
  sendData("AT+RST\r\n", 2000, DEBUG);
  sendData("AT+CWMODE=1\r\n", 1000, DEBUG); // Station 모드
  sendData("AT+CWJAP=\"202호 강의실 2.4\",\"4719222202\"\r\n", 5000, DEBUG); // WiFi 연결
  sendData("AT+CIPMUX=0\r\n", 1000, DEBUG); // 다중 연결 허용
  sendData("AT+CWJAP?\r\n", 2000, true);
  sendData("AT+CIFSR\r\n", 2000, true);

}


void loop() {
  float temp = dht.readTemperature();
  if (isnan(temp)) {
    Serial.println("DHT11 센서 데이터 읽기 실패");
    delay(5000);
    return;
  }

  Serial.print("온도: ");
  Serial.println(temp);

  sendTemperature(temp);

  delay(10000); // 10초 간격 전송
}

void sendTemperature(float temp) {
  String jsonData = "{\"temp\":" + String(temp) + "}";

  String cmd = "AT+CIPSTART=\"TCP\",\"" + SERVER_IP + "\"," + String(SERVER_PORT) + "\r\n";
  sendData(cmd, 2000, DEBUG);

  String httpRequest = "POST " + SERVER_PATH + " HTTP/1.1\r\n";
  httpRequest += "Host: " + SERVER_IP + "\r\n";
  httpRequest += "Content-Type: application/json\r\n";
  httpRequest += "Content-Length: " + String(jsonData.length()) + "\r\n\r\n";
  httpRequest += jsonData;

  cmd = "AT+CIPSEND=" + String(httpRequest.length()) + "\r\n";
  sendData(cmd, 2000, DEBUG);
  sendData(httpRequest, 2000, DEBUG);
  sendData("AT+CIPCLOSE=\r\n", 1000, DEBUG);

  Serial.println("Flask 서버로 JSON 전송 완료!");
}

String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  esp8266.print(command);
  long int time = millis();

  while ((time + timeout) > millis()) {
    while (esp8266.available()) {
      char c = esp8266.read();
      response += c;
    }
  }

  if (debug) {
    Serial.print(response);
  }
  return response;
}
