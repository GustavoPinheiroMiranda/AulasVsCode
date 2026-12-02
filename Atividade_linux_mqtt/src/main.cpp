#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>

const char *TOPICO_SUB = "gustavoP/led/comando";
const char *TOPICO_PUB = "gustavoP/led/status";
const char *BROKER = "35.175.255.120";
const int PORTA = 8883;


WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

void setup() 
{

}

void loop() 
{

}

