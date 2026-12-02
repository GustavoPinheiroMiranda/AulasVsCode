#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

void aoReceberMsg(char*, byte* , unsigned int);
void tratarJson(String);

const char* SSID = "SENAI EDUCACIONAL";
const char* SENHA = "info@134";
const char* BROKER = "broker.emqx.io";
const int PORTA = 1883;
const char* TOPICO_SUB = "senai134/esp32/gustavo/status";
const char* TOPICO_PUB = "senai134/esp32/gustavo/status";

WiFiClient wifiClient; //* Instância um cliente para que o objeto PubSubClient consiga acessar a Rede.
PubSubClient mqtt(wifiClient); //* Instância um objeto para conectar ao servidor MQTT.


void setup()
{
   Serial.begin(115200);
   Serial.println();
   Serial.printf("Conectando a rede %s", SSID);
   WiFi.begin(SSID, SENHA);

   while (WiFi.status() != WL_CONNECTED)
   {
    Serial.print(".");
    delay(500);
   }

   delay(2000);

   Serial.printf("\n\rConectado a rede %s com sucesso\n\r", SSID);
//=================================================================================

   Serial.printf("Conectadno ao Broker %s\n\r", BROKER);

   mqtt.setServer(BROKER, PORTA);
   mqtt.setCallback(aoReceberMsg);

   String id = "esp32-" + String((uint32_t)ESP.getEfuseMac(),HEX);
  Serial.printf("Id do dispositivo: %s\n\r", id.c_str());

  bool conectadoAoBroker;
  conectadoAoBroker =   mqtt.connect(id.c_str());
 
  if(conectadoAoBroker)
  {
    Serial.printf("Conectado ao broker %s com sucesso!\n\r", BROKER);
    mqtt.subscribe(TOPICO_SUB);
    Serial.printf("Inscrito no tópico: %s\n\r", TOPICO_SUB);
  }
else
{
  Serial.printf("Falha ao conectar ao broker %s\n\r", BROKER);
  Serial.print("Falha: "); Serial.println(mqtt.state());
}

}

void loop() 
{
   mqtt.loop();

   static unsigned long ultimoEnvio = 0;
   const unsigned long tempoEntreEnvios = 5000;

   //Dasdos simulados
   float temperatura = 50.0f;
   bool estado = true;
   unsigned int timestamp = 1793796662;
   String mensagemErro = "Sem Erro";
   int posicaoDisplay = 3;
   
   if(millis() - ultimoEnvio > tempoEntreEnvios)
   {
    ultimoEnvio = millis();
    JsonDocument doc;
    doc["temperatura"] = temperatura;
    doc["estado"] = estado;
    doc["timestamp"] = timestamp;
    doc["posicaoDisplay"] = posicaoDisplay;
    
    String mensagem;
    serializeJson(doc, mensagem);

    mqtt.publish(TOPICO_PUB, mensagem.c_str());
     }

}

void aoReceberMsg(char* topico, byte* payload, unsigned int tamanho)
{
   
   String mensagem;
   mensagem.reserve(tamanho);//* evita realocações enquanto a String cresce 

   for(unsigned int i =0; i < tamanho; i++)
   {
    mensagem += (char)payload[i];
   }
   Serial.printf("Mensagem Recebida no Tópico: %s \n\r Mensagem:\n\r %s\n\n\r", topico, mensagem.c_str());
  tratarJson(mensagem);
}

void tratarJson(String mensagem)
{
 JsonDocument doc;

 DeserializationError codigoErro = deserializeJson(doc, mensagem);

 bool estadoLed = doc["estadoLed"].as<bool>();
int R = 0;
int G = 0;
int B = 255;

if (doc["R"].is<int>() && doc["G"].is<int>() && doc["B"].is<int>())
{
  R = doc["R"].as<int>();
  G = doc["G"].as<int>();
  B = doc["B"].as<int>();

}


 if(estadoLed)
 {
   Serial.println("LED LIGADO");
   rgbLedWrite(48, R, G, B);


 }
else
{
  Serial.println("LED DESLIGADO");
  rgbLedWrite(48, 0 , 0,0);
  

}
 


}