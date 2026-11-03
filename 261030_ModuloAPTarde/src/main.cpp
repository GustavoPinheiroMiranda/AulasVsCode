#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h> // Biblioteca para criar um servidor HTTP (página web)

void paginaInicial();
void paginaLedOn();
void paginaLedOff();

//=============================Configuração do Access Point ====================
const char* SSID = "ESP3-gustavoP";
const char* SENHA = "12345678"; // A senh deve ter no mínimo 8 caracteres

String estadoLed = "Desligado";
bool estaLigado = false;

// Inicia o servidor web rodando na porta padrão de internet (porta 80) - HTTP
WebServer servidor_web(80);

void setup() 
{
  Serial.begin(115200);

  //* Diz ao ESP32 para atuar como Ponto de Acesso (roteador de si mesmo)
  WiFi.mode(WIFI_AP);
  //* Cria a rede WI-FI usando o nome e a senha configurados no início
  WiFi.softAP(SSID, SENHA);

  Serial.println();
  Serial.println("=== MODO AP ATIVO ===");
  
  Serial.printf("Rede (SSID) : %s\n\r",SSID);
  Serial.printf("Senha :  %s\n\r",SENHA );
  Serial.print("IP do ESP32:  "); Serial.println(WiFi.softAPIP());
  Serial.print("MAC do AP:  "); Serial.println(WiFi.softAPmacAddress());

  //*============Rotas===============
  //* Ensina o servidor qual função chamar dependendo da URL que usuário acessar
  //*CRUD 
  //*Create - POST
  //*Read - GET
  //*Update - PUT
  //*Delete - DELETE


  //* Cadastro das rotas
  servidor_web.on("/", paginaInicial);
  servidor_web.on("/on", paginaLedOn);
  servidor_web.on("/off", paginaLedOff);
  

  // Coloca o servidor  no ar para começar a receber conexões
  servidor_web.begin();
}

void loop() 
{
  //* Verifica contantemente se há usuários acessando as páginas ou clicando nos botões
  //* ouvindo a porta 80
  servidor_web.handleClient();
}

void paginaInicial()
{
  estadoLed = estaLigado ? "LIGADO" : "DESLIGADO";
  String texto_banana = 
  "<meta charset='UTF-8'>"
  "<h1>Controle Led</h1>"
  "<p>Estado do LED: " + estadoLed + "</p>"
   "<a href='/on'> <button> LIGAR <button>" 
   "<a href='/off'> <button> DESLIGAR <button>" 
   ;
  //* O ESP32 envia essa página para o navegador
  servidor_web.send(200, "text/html", texto_banana);
}

void paginaLedOn()
{
  estadoLed = true;
  rgbLedWrite(48,255, 0, 205);
  paginaInicial();
}

void paginaLedOff()
{
  estadoLed = false;
  rgbLedWrite(48, 0, 255, 194);
 paginaInicial();
}