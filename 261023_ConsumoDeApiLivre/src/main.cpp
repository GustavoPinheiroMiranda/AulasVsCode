#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>

//==============================Wifi=================
const char* nomeRedeWiFi = "SENAI EDUCACIONAL";
const char* senhaRedeWiFi = "info@134";
const char* enderecoApiPokemon = "https://pokeapi.co/api/v2/pokemon/6";
//===================================================
String pedirParaApiPokemon();
//==========================================
void setup() 
{
   Serial.begin(115200);
   //==========================//==========================//====================
   WiFi.begin(nomeRedeWiFi, senhaRedeWiFi);
   Serial.print("\n\nIniciando conexão WiFi.......\n\r");

   while(WiFi.status() != WL_CONNECTED)
  {
   Serial.print("#");
   delay(500);
  }
  
   Serial.print("\n\rConectado com sucessso!\n\r");
   Serial.printf("Endereço IPv4: %s\n\r", WiFi.localIP().toString().c_str());
   Serial.printf("Endereço MASC: %s\n\r", WiFi.macAddress().c_str());
   //==============//===============================//=====================

   

    String ResultadoApi = pedirParaApiPokemon();

   JsonDocument doc;
//===========================================================
    deserializeJson(doc, ResultadoApi);


//===========================================================================

   String nome = doc["name"] | "NAO INFORMADO";
   int altura = doc["height"] | -1;
   int peso = doc["weight"] | -1;

   Serial.printf("o nome do pokemon é: %s, e sua altura é %i Metros\n\r Seu peso pode chegar á: %i Kilos\n\r", nome, altura , peso);
  //  Serial.printf("o nome do pokmeon é  %s\n\r", nome);


}

void loop() 
{


}

String pedirParaApiPokemon()
{
  HTTPClient http;

  http.begin(enderecoApiPokemon);

  int codigoHTTP = http.GET(); //* Retorna o código HTTP ex : 200 -> OK | 404 -> página não encontrada
String resposta = "";

  if (codigoHTTP == 200)
  {
      resposta = http.getString(); //* Retorna o conteudo HTML da página
  }
  else
  {
      Serial.printf("Deu erro. Código: %d", codigoHTTP);
  }

  http.end();
  return resposta;


}