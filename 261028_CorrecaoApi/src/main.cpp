#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

String pedirDadosPokemonApi(unsigned int IdPesquisaPokemon);
void printPokemonInfo(int id);

//=============//=============Wifi========//=========//
const char *nomeRedeWiFi = "SENAI EDUCACIONAL";
const char *senhaRedeWiFi = "info@134";
String enderecoApi = "https://pokeapi.co/api/v2/pokemon/";
// TODO Nao esquecer de concaternar do Id do pokemon na url

void setup()
{
  Serial.begin(115200);
  Serial.println();
  WiFi.begin(nomeRedeWiFi, senhaRedeWiFi);

  Serial.print("Conectando ao WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(500);
  }

  Serial.printf("\n\rConectado com sucesso!\n\r");

  //========================//=================//==========//==============//

  randomSeed(esp_random());
 

}
void loop()
{ 
  int numeroPseudoAleatorio = random(1, 101);
  printPokemonInfo(numeroPseudoAleatorio);
  delay(5000);
}

void printPokemonInfo(int id)
{
 
  String jsonPokemon = (pedirDadosPokemonApi(id));
  
  JsonDocument docPokemon;
  JsonDocument filtroPokemon;
  filtroPokemon["name"] = true; 
  filtroPokemon["id"] = true; 
  filtroPokemon["abilities"][0]["ability"]["name"] = true; 
  filtroPokemon["types"][0]["type"]["name"] = true; 
  filtroPokemon["forms"][0]["name"] = true; 



  DeserializationError codigoStatusJson = deserializeJson(docPokemon, jsonPokemon, DeserializationOption::Filter(filtroPokemon));


  String nomePokemon = docPokemon["name"].as<String>();
  int IdPokemon = docPokemon["id"].as<int>();

  JsonArrayConst habilidades = docPokemon["abilities"];
  JsonArrayConst tipos = docPokemon["types"];
  JsonArrayConst formas = docPokemon["forms"];

  Serial.print("\n\r===================================\n\r");
  Serial.printf("Nome do pokemon: %s\n\r", nomePokemon.c_str());
  Serial.printf("Id: %d\n\r", IdPokemon);
  
  Serial.print("Habilidades: ");
  for(int i =0; i < habilidades.size(); i++)
  {
     Serial.print(habilidades[i]["ability"]["name"].as<const char*>());
     Serial.print(
     (i < habilidades.size() - 1 )
    ? ", " 
    : ".\n\r");
     
  }

    Serial.print("Tipos: ");
  for(int i =0; i < tipos.size(); i++)
  {
     Serial.print(tipos[i]["type"]["name"].as<const char*>());
     Serial.print(
     (i < tipos.size() - 1 )
    ? ", " 
    : ".\n\r");
     
  }

  Serial.print("Formas: ");
  for(int i =0; i < formas.size(); i++)
  {
     Serial.print(formas[i]["name"].as<const char*>());
     Serial.print(
     (i < formas.size() - 1 )
    ? ", " 
    : ".\n\r");
     
  }

}

String pedirDadosPokemonApi(unsigned int IdPesquisaPokemon)
{
  String resposta = "";
  String enderecoCompletoApi = enderecoApi + IdPesquisaPokemon + "/";

  

  HTTPClient httpPokemon;

  httpPokemon.begin(enderecoCompletoApi);

  int HTTPCode = httpPokemon.GET();

  if (HTTPCode != 200)
  {
    resposta = "Erro ao consultar a url: " + HTTPCode;
    return resposta;
  }
  resposta = httpPokemon.getString();

  return resposta;
}