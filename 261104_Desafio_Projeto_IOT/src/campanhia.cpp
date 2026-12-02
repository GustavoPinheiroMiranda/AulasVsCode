#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Botao.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);

void sorteioSomAleatorio();
void aoReceberMsg(char *, byte *, unsigned int);
void tratarJson(String);

const char *SSID = "SENAI EDUCACIONAL";
const char *SENHA = "info@134";
const char *enderecoApi_MyInstants = "https://www.myinstants.com/api/v1/instants/?format=json&page=";

String pedirParaApiSomAleatorio(String codigo);

bool estadoCampainha = false;

unsigned long tempoInicial = 0;
const unsigned long duracaoToqueCampainha = 2000;

Botao btnCampainha(10);

const char *BROKER = "broker.emqx.io";
const int PORTA = 1883;

const char *TOPICO_SUB = "senai134/esp32/campainha/comando";
const char *TOPICO_PUB = "senai134/esp32/campainha/status";
const char *TOPICO_SUB_PORTA = "senai134/esp32/porta/comando";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

void setup()
{
  rgbLedWrite(48,251, 43, 157);
  Serial.begin(115200);
  Serial.println();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Campainha : ");
  lcd.setCursor(0, 1);
  lcd.print("Desligada   ");

  btnCampainha.iniciar();
  btnCampainha.habilitarCliqueDuplo(false);

  WiFi.begin(SSID, SENHA);

  Serial.print("\n\nIniciando conexão WiFi.......\n\r");

  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print("#");
    delay(200);
  }
  delay(500);

  Serial.printf("\n\rConectado com sucesso!\n\r");
  Serial.printf("Endereço IPv4: %s\n\r", WiFi.localIP().toString().c_str());

  mqtt.setServer(BROKER, PORTA);
  mqtt.setCallback(aoReceberMsg);

  String ID = "esp32-campainha-" + String((uint32_t)ESP.getEfuseMac(), HEX);

  if (mqtt.connect(ID.c_str()))
  {
    Serial.printf("Conectado ao Broker %s com sucesso \n\r", BROKER);
    mqtt.subscribe(TOPICO_SUB);
    mqtt.subscribe(TOPICO_SUB_PORTA);
  }
  else
  {
    Serial.printf("Falha ao conectar ao Broker. Erro: %d\n\r", mqtt.state());
  }

  lcd.setCursor(0, 0);
  lcd.print("Campainha : ");
  lcd.setCursor(0, 1);
  lcd.print("Desligada   ");
}

void loop()
{
  mqtt.loop();

  btnCampainha.atualizar();

if (btnCampainha.pressionou() && !estadoCampainha)
  {
    estadoCampainha = true;

    lcd.setCursor(0, 0);
    lcd.print("Campainha : ");
    lcd.setCursor(0, 1);
    lcd.print("Tocando...  ");

    sorteioSomAleatorio();
    
    tempoInicial = millis();
  }

if (estadoCampainha && (millis() - tempoInicial >= duracaoToqueCampainha))
  {
    estadoCampainha = false;

    lcd.setCursor(0, 0);
    lcd.print("Campainha : ");
    lcd.setCursor(0, 1);
    lcd.print("Desligada   ");

    Serial.println("Estado da campainha reiniciado");
  }

  static unsigned long ultimoEnvio = 0;
  const unsigned long tempoEntreEnvios = 2000;

  if (millis() - ultimoEnvio > tempoEntreEnvios)
  {
    ultimoEnvio = millis();

    JsonDocument doc;
    doc["CampainhaTocando"] = estadoCampainha ? "Campainha tocando" : "Nada está tocando";

    String mensagem;
    serializeJson(doc, mensagem);
    mqtt.publish(TOPICO_PUB, mensagem.c_str());

    Serial.printf("Json enviado pro mqtt: %s\n\r", mensagem.c_str());
  }
}

void aoReceberMsg(char *topico, byte *payLoad, unsigned int tamanho)
{
  String mensagem;
  mensagem.reserve(tamanho);

  for (unsigned int i = 0; i < tamanho; i++)
  {
    mensagem += (char)payLoad[i];
  }

  Serial.printf("Mensagem recebida no tópico: %s\n\r Mensagem:\n\r%s\n\n\r", topico, mensagem.c_str());

  tratarJson(mensagem);
}

void tratarJson(String mensagem)
{
  JsonDocument doc;
  DeserializationError codigoErro = deserializeJson(doc, mensagem);

  if (codigoErro)
  {
    Serial.println("Erro no JSON!");
    return;
  }

  const char *autorizacao = doc["autorizacao"];

  if (autorizacao != nullptr)
  {
    if (strcmp(autorizacao, "sim") == 0)
    {
      Serial.println("ENTRADA AUTORIZADA!");

      lcd.clear();
      lcd.setCursor(0, 3);
      lcd.print("ENTRADA AUTORIZADA");
    }
    else if (strcmp(autorizacao, "nao") == 0)
    {
      Serial.println("ENTRADA NEGADA!");

      lcd.clear();
      lcd.setCursor(0, 3);
      lcd.print("ENTRADA NEGADA");
    }
  }

 if (doc["estadoCampainha"].is<bool>())
  {
    bool novoEstado = doc["estadoCampainha"].as<bool>();
    if (novoEstado == true && !estadoCampainha)
    {
      estadoCampainha = true;

      sorteioSomAleatorio();
      
      tempoInicial = millis();
    }
  }
}

void sorteioSomAleatorio()
{
  int numeroPagina = (esp_random() % 20) + 1;
  String codigoPagina = String(numeroPagina);
  String resposta = pedirParaApiSomAleatorio(codigoPagina);

  JsonDocument filtro;
  filtro["results"][0]["name"] = true;
  filtro["results"][0]["sound"] = true;

  JsonDocument doc;
  DeserializationError errorJson = deserializeJson(doc, resposta, DeserializationOption::Filter(filtro));

  switch (errorJson.code())
  {
  case DeserializationError::Ok:
    break;
  case DeserializationError::InvalidInput:
    Serial.println("Sintaxe inválida");
    return;
  case DeserializationError::EmptyInput:
    Serial.println("JSON vazio ou expirou o tempo");
    return;
  case DeserializationError::IncompleteInput:
    Serial.println("JSON incompleto");
    return;
  case DeserializationError::NoMemory:
    Serial.println("Memória insuficiente");
    return;
  case DeserializationError::TooDeep:
    Serial.println("Acima do limite definido pela função");
    return;
  default:
    Serial.println(errorJson.c_str());
    return;
  }

  if (doc["results"].is<JsonArray>())
  {
    JsonArrayConst resultados = doc["results"].as<JsonArrayConst>();
    size_t tamanhoTotalSons = resultados.size();

    if (tamanhoTotalSons > 0)
    {
      size_t sorteio = esp_random() % tamanhoTotalSons;
      JsonObjectConst somSorteado = resultados[sorteio];

      String nomeEfeito = somSorteado["name"] | "Som Desconhecido";
      String audioLink = somSorteado["sound"] | "https://www.myinstants.com/media/sounds/ding-dong.mp3";

      Serial.print("Efeito sorteado: ");
      Serial.println(nomeEfeito);

      Serial.print("URL do Áudio: ");
      Serial.println(audioLink);

      JsonDocument respostaDoc;
      respostaDoc["estadoCampainha"] = true;
      respostaDoc["efeitoSonoro"] = nomeEfeito;
      respostaDoc["urlSfx"] = audioLink;

      String respostaMqtt;
      serializeJson(respostaDoc, respostaMqtt);

      mqtt.publish(TOPICO_PUB, respostaMqtt.c_str());
      Serial.printf("JSON enviado ao MQTT: %s\n\r", respostaMqtt.c_str());
    }
  }
}

String pedirParaApiSomAleatorio(String codigo)
{
  HTTPClient http;
  String urlCompleta = String(enderecoApi_MyInstants) + codigo;

  http.begin(urlCompleta);

  int codigoHTTP = http.GET();
  String resposta = "";

  if (codigoHTTP == 200)
  {
    resposta = http.getString();
  }
  else
  {
    Serial.printf("Deu erro. Código: %d\n\r", codigoHTTP);
  }

  http.end();
  return resposta;
}




// #include <Arduino.h>
// #include <WiFi.h>
// #include <HTTPClient.h>
// #include <PubSubClient.h>
// #include <ArduinoJson.h>
// #include <Botao.h>
// #include <LiquidCrystal_I2C.h>

// void aoReceberMsg2(char *, byte *, unsigned int);
// void tratarJson(String);

// void tratarJson1(String mensagem);

// const char *SSID = "SENAI EDUCACIONAL";
// const char *SENHA = "info@134";

// const char *BROKER = "broker.emqx.io";
// const int PORTA = 1883;
// const char *TOPICO_SUB = "senai134/esp32/campainha/comando";
// const char *TOPICO_PUB = "senai134/esp32/campainha/status";
// const char *TOPICO_AUTORIZACAO = "senai134/esp32/porta/comando";
// uint32_t modo = 0;
// WiFiClient wifiClient;
// PubSubClient mqtt(wifiClient);

// Botao btnCampanhia(10);
// // Botao btnPortaAbre(11);
// // Botao btnPortaFecha(12);

// LiquidCrystal_I2C lcd(0x27, 20, 4);

// bool estadoCampanhia = false;
// void setup()
// {
//   //========================Lcd=======================//
//   lcd.init();
//   lcd.backlight();
//   //===========================botao===================//
//   btnCampanhia.iniciar();
//   // btnPortaAbre.iniciar();
//   // btnPortaFecha.iniciar();

//   //=======================WIFI========================//
//   Serial.begin(115200);
//   Serial.println();

//   WiFi.begin(SSID, SENHA);

//   Serial.print("\n\nIniciando conexão WiFi.......\n\r");

//   while (WiFi.status() != WL_CONNECTED)
//   {
//     Serial.print("#");
//     delay(500);
//   }
//   delay(2000);

//   Serial.printf("\n\rConectado com sucessso!\n\r", SSID);
//   Serial.printf("Endereço IPv4: %s\n\r", WiFi.localIP().toString().c_str());
//   Serial.printf("Endereço MASC: %s\n\r", WiFi.macAddress().c_str());

//   //=============================Broker=====================//
//   Serial.printf("Conectando ao broker %s\n\r", BROKER);

//   mqtt.setServer(BROKER, PORTA);
//   // mqtt.setCallback(aoReceberMsg1);
//   mqtt.setCallback(aoReceberMsg2);
//   mqtt.setKeepAlive(60);

//   String ID = "esp32-x" + String((uint32_t)ESP.getEfuseMac(), HEX);
//   Serial.printf("ID do dipositivo: %s\n\r", ID.c_str());
//   ID = "qwert1234";
//   bool conectadoAoBroker;
//   conectadoAoBroker = mqtt.connect(ID.c_str());

//   if (conectadoAoBroker)
//   {
//     Serial.printf("Conectado ao Broker %s com sucesso \n\r", BROKER);
//     mqtt.subscribe(TOPICO_AUTORIZACAO);
//     Serial.printf("Inscrito no tópico %s\n\r", TOPICO_SUB);
//   }
//   else
//   {
//     Serial.printf("Falha ao conectar ao Broker %s\n\r", BROKER);
//     Serial.print("Falha: ");
//     Serial.println(mqtt.state());
//   }
//   //===============================//=====================//
//   lcd.setCursor(0,0);
//   lcd.print("Campanhia :");
// }

// void loop()
// {
//   mqtt.loop();


//   btnCampanhia.atualizar();
//   if (btnCampanhia.pressionou())
//   {
//     Serial.print(estadoCampanhia);
//     estadoCampanhia = true;
    
//   }
//   //=================MANDAR ESTADO====================
//   static unsigned long ultimoEnvio = 0;
//   const unsigned long tempoEntreEnvios = 2000;

//   if (millis() - ultimoEnvio > tempoEntreEnvios)
//   {
//     Serial.println("Enviando o JSON");
//     ultimoEnvio = millis();
//     JsonDocument doc;
//     doc["CampanhiaTocando"] = estadoCampanhia ? "Campanhia Tocando" : "Nada esta tocando";

//     String mensagem;
//     serializeJson(doc, mensagem);

//     mqtt.publish(TOPICO_PUB, mensagem.c_str());
//   }
// }

// void aoReceberMsg2(char *topico, byte *payLoad, unsigned int tamanho)
// {
//   String mensagem;
//   mensagem.reserve(tamanho);

//   for (unsigned int i = 0; i < tamanho; i++)
//   {
//     mensagem += (char)payLoad[i];
//   }

//   Serial.printf("Mensagem recebida no tópico: %s\n\r Mensagem:\n\r%s\n\n\r", topico, mensagem.c_str());

//   tratarJson1(mensagem);
//   lcd.setCursor(1, 1);
//   lcd.print(estadoCampanhia ? "Tocando" : "Desligada");
// }
// // void tratarJson2(String mensagem)
// // {
// //   JsonDocument doc;

// //   DeserializationError erro =
// //       deserializeJson(doc, mensagem);

// //   if (erro)
// //   {
// //     Serial.println("Erro ao interpretar JSON!");
// //     return;
// //   }

// //   const char *autorizacao = doc["autorizacao"];

// //   if (autorizacao == nullptr)
// //     return;

// //   JsonDocument resposta;

// //   if (strcmp(autorizacao, "sim") == 0)
// //   {
// //     Serial.println("PORTA AUTORIZADA!");

// //     // LED VERDE
// //     rgbLedWrite(48, 0, 255, 0);

// //     resposta["autorizacao"] = "sim";
// //   }

// //   else if (strcmp(autorizacao, "nao") == 0)
// //   {
// //     Serial.println("PORTA NEGADA!");

// //     // LED VERMELHO
// //     rgbLedWrite(48, 255, 0, 0);

// //     resposta["autorizacao"] = "nao";
// //   }

// //   else
// //   {
// //     Serial.println("Autorizacao invalida!");
// //     return;
// //   }

// //   String mensagemResposta;

// //   serializeJson(resposta, mensagemResposta);

// //   mqtt.publish(TOPICO_SUB,
// //                mensagemResposta.c_str());
// // }
// // void aoReceberMsg1(char *topico, byte *payload, unsigned int tamanho)
// // {
// //   {
// //   String mensagem;

// //   for (unsigned int i = 0; i < tamanho; i++)
// //   {
// //     mensagem += (char)payload[i];
// //   }

// //   Serial.print("Topico: ");
// //   Serial.println(topico);

// //   Serial.print("Mensagem: ");
// //   Serial.println(mensagem);

// //   if (strcmp(topico, TOPICO_PUB) == 0)
// //   {
// //     JsonDocument doc;

// //     if (deserializeJson(doc, mensagem))
// //       return;

// //     const char *estado = doc["campainha"];

// //     if (estado != nullptr &&
// //         strcmp(estado, "tocando") == 0)
// //     {
// //       Serial.println("ALGUEM TOCOU A CAMPAINHA!");
// //     }
// //   }

// //   else if (strcmp(topico, TOPICO_AUTORIZACAO) == 0)
// //   {
// //     tratarJson(mensagem);
// //   }
// // }
// // }
// void tratarJson1(String mensagem)
// {
//   JsonDocument doc;

//   DeserializationError erro = deserializeJson(doc, mensagem);

//   if (erro)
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

//     lcd.clear();
//     lcd.setCursor(0, 3);
//     lcd.print("ENTRADA AUTORIZADA");
//   }
//   else if (strcmp(autorizacao, "nao") == 0)
//   {
//     Serial.println("ENTRADA NEGADA!");

//     lcd.clear();
//     lcd.setCursor(0, 3);
//     lcd.print("ENTRADA NEGADA");
//   }
// }
 
// // {
// //   lcd.setCursor(0, 0);
// //   lcd.print("CAMPAINHA - MQTT");

// //   lcd.setCursor(1, 1);
// //   // lcd.printf("Campainha: \n %s", estadoCampainha ? "Campanhia tocando" : "Nada Tocando");
// // }
