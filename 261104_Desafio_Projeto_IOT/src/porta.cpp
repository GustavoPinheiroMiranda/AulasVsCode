// #include <Arduino.h>
// #include <WiFi.h>
// #include <PubSubClient.h>
// #include <ArduinoJson.h>

// void aoReceberMsg(char *, byte *, unsigned int);
// void tratarJson(String);

// const char *SSID = "SENAI EDUCACIONAL";
// const char *SENHA = "info@134";

// const char *BROKER = "broker.emqx.io";
// const int PORTA = 1883;

// const char *TOPICO_SUB = "senai134/esp32/campainha/comando";
// const char *TOPICO_PUB = "senai134/esp32/campainha/status";
// const char *TOPICO_SUB_PORTA = "senai134/esp32/porta/comando";

// WiFiClient wifiClient;
// PubSubClient mqtt(wifiClient);

// void setup()
// {
//   Serial.begin(115200);
//   Serial.println();

//   rgbLedWrite(48, 0, 0, 0);

//   WiFi.begin(SSID, SENHA);

//   Serial.print("\n\nIniciando conexão WiFi.......\n\r");

//   while (WiFi.status() != WL_CONNECTED)
//   {
//     Serial.print("#");
//     delay(200);
//   }
//   delay(500);

//   Serial.printf("\n\rConectado com sucesso!\n\r");
//   Serial.printf("Endereço IPv4: %s\n\r", WiFi.localIP().toString().c_str());

//   mqtt.setServer(BROKER, PORTA);
//   mqtt.setCallback(aoReceberMsg);

//   String ID = "esp32-porta-" + String((uint32_t)ESP.getEfuseMac(), HEX);

//   if (mqtt.connect(ID.c_str()))
//   {
//     Serial.printf("Conectado ao Broker %s com sucesso \n\r", BROKER);
//     mqtt.subscribe(TOPICO_SUB);
//     mqtt.subscribe(TOPICO_SUB_PORTA);
//   }
//   else
//   {
//     Serial.printf("Falha ao conectar ao Broker. Erro: %d\n\r", mqtt.state());
//   }
// }

// void loop()
// {
//   mqtt.loop();
// }

// void aoReceberMsg(char *topico, byte *payLoad, unsigned int tamanho)
// {
//   String mensagem;
//   mensagem.reserve(tamanho);

//   for (unsigned int i = 0; i < tamanho; i++)
//   {
//     mensagem += (char)payLoad[i];
//   }

//   Serial.printf("Mensagem recebida no tópico: %s\n\r Mensagem:\n\r%s\n\n\r", topico, mensagem.c_str());

//   if (strcmp(topico, TOPICO_SUB_PORTA) == 0)
//   {
//     tratarJson(mensagem);
//   }
// }

// void tratarJson(String mensagem)
// {
//   JsonDocument doc;
//   DeserializationError codigoErro = deserializeJson(doc, mensagem);

//   if (codigoErro)
//   {
//     Serial.println("Erro no JSON!");
//     return;
//   }

//   const char *autorizacao = doc["autorizacao"];

//   if (autorizacao == nullptr)
//     return;

//   if (strcmp(autorizacao, "sim") == 0)
//   {
//     Serial.println("ENTRADA AUTORIZADA!");
//     rgbLedWrite(48, 0, 255, 0);
//   }
//   else if (strcmp(autorizacao, "nao") == 0)
//   {
//     Serial.println("PÁ! ACESSO NEGADO!");
//     rgbLedWrite(48, 255, 0, 0);
//   }
// }