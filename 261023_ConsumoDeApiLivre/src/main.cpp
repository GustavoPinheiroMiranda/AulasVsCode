#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>

//==============================Wifi=================
const char* nomeRedeWiFi = "SENAI EDUCACIONAL";
const char* senhaRedeWiFi = "info@134";
const char* enderecoApiPokemon = "https://pokeapi.co/api/v2/pokemon/6";
//===================================================
void setup() 
{
   Serial.begin(115200);
   WiFi.begin(nomeRedeWiFi, senhaRedeWiFi);

   const char* Api = enderecoApiPokemon;
   JsonDocument doc;

   deserializeJson(doc,Api);

   String name = doc["name"];

   Serial.printf("o nome do pokmeon é name %s/n/r", name);

}

void loop() 
{


}

String pedirParaApiPokemon(String codigo)
{
  HTTPClient http;

  http.begin(enderecoApiPokemon + codigo);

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