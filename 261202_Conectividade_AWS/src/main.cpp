#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <ArduinoJson.h>
#include <time.h>

//*Prototipos das funções
void iniciarConexao();
void aoSalvarPortal(const String& ssid);
void aoConectarWifi();
void aoDesconectarWifi();
void verificarBotao();
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char* topico, const String& mensagem);
void enviarTelemetria();
void ligarLed(bool estado);
time_t tempoAgora_posix();


#define FUSO_HORARIO_LOCAL "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767226500; //* 1.767.225.600 01/01/2026 as 00:00

//*--- Configurações do Portal Cativo (Modo Acces Point)
#define NOME_PORTAL "Portal_Gustavo_Pinheiro"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;





// ==============AWS IOT CORE ======================
#define BROKER "aj4bvcsc6ufqm-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-gustavo67676767"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/dispositivo.crt"
#define CERT_CHAVE "/certs/private.key"

#define BASE_TOPICO "senai134/gustavoP"
const uint32_t INTERVALO_ENVIO_MS = 5000;

const char* TOPICO_PUB[] =
{
    BASE_TOPICO "/telemetria",
    BASE_TOPICO "/resposta"
};

const char* TOPICO_SUB[] =
{
    BASE_TOPICO "/comando"
};


ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

//*--- Configurações de Hardware ---
const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

void setup() 
{

  Serial.begin(115200);
  pinMode(PINO_BOOT, INPUT_PULLUP);
  iniciarConexao();
}

void loop() 
{
   conectividade.update();
   verificarBotao();

   static uint32_t ultimoEnvio_ms = 0;
   if (millis() - ultimoEnvio_ms > INTERVALO_ENVIO_MS)
   {
    ultimoEnvio_ms = millis();
    enviarTelemetria();

   }
}

//*Configurar as regras de conexão e eventos da biblioteca
void iniciarConexao()
{
  //* Configura o comportamento de emergência caso o Wifi conhecido falhe
  conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);

  //*Associa eventos da biblioteca ás funções criadas nesse código (Callbacks)
  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);//* Dispara ao salvar rede na página web
  conectividade.registrarCallbackWiFiConectado(aoConectarWifi);//* Dispar ao conseguir conectar ao roteador
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWifi);//* Disparar se o sinal cair


  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);
  conectividade.registrarCallbackMensagem(aoReceberMensagemMQTT);
  conectividade.configurarStatus(BASE_TOPICO "/status");


  ConfigAWS confAWS = {BROKER, PORTA_BROKER, CLIENT_ID, CERT_CA, CERT_DISPOSITIVO, CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO, {confAWS}, topicos);
}

void aoSalvarPortal(const String& ssid)
{ 
  Serial.printf("Rede slecionada: %s\n", ssid.c_str());  
}

void aoConectarWifi()
{
  Serial.printf("Conectado a %s - IP %s\n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());
  configTzTime (FUSO_HORARIO_LOCAL, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
}

void aoDesconectarWifi()
{
  Serial.printf("Wifi desconectado - tentando reconectar. \n");
}


void aoConectarMQTT()
{
  Serial.printf("Conectado ao Broker %s:%d como %s\n\r", BROKER, PORTA_BROKER,CLIENT_ID);
}


void aoDesconectarMQTT()
{
  Serial.println("Broker Desconectado, as mensagens vão ser salvas em fila");
}


void aoReceberMensagemMQTT(const char* topico, const String& mensagem)
{
 
  Serial.printf("Recebido em %s: %s\n\r", topico, mensagem.c_str());

  JsonDocument doc;
  deserializeJson(doc, mensagem);
  
  bool estadoLed = doc["estadoLed"];
  
  ligarLed(estadoLed);

}


void enviarTelemetria()
{
   static uint16_t sequencia = 0;
   JsonDocument doc;
   doc ["dispositivo"] = CLIENT_ID;
   doc ["seq"] = sequencia++;
   doc ["temp"] = 24.7;
   doc ["rssi"] = WiFi.RSSI(); //* Potencia
   doc ["timestamp"] = (uint32_t)tempoAgora_posix();

   String json;

   serializeJson(doc, json);
   bool enviouMsg = conectividade.publicar(0, json);

   Serial.printf("Telemetria %s: %s\n\r", enviouMsg ? "Mensagem enviada" : "Mensagem na fila", json.c_str());
}

time_t tempoAgora_posix()
{
  time_t agora = time(nullptr);

  //* Guarda 1: antes do servidor NTP responder nao aceitar tempo inferior ao mínimo 
  if(agora < TS_MINIMO) return 0;
  
  return agora;
}


void verificarBotao()
{
  static uint32_t tempoInicioAperto_ms = 0;

  bool estadoBotao = digitalRead(PINO_BOOT);

  //* Guarda 1 Botão Solto zera a contagem
  if(digitalRead(PINO_BOOT) == HIGH)
  {
    tempoInicioAperto_ms = 0;

    return;
  }

  if(tempoInicioAperto_ms == 0)
  {
    tempoInicioAperto_ms = millis();
  }

  uint32_t duracaoAperto = millis() - tempoInicioAperto_ms;

  //* Guarda 2 

    if(duracaoAperto < TEMPO_BOTAO_ABRIR_PORTAL_MS) return;
  //* Guarda 3: portal já está aberto
    if(conectividade.portalAtivo()) return;

    conectividade.iniciarPortalConfiguracao(NOME_PORTAL, SENHA_PORTAL, TEMPO_PORTAL_SEG); 
    
}

void ligarLed()
{
  rgbLedWrite(48, 255, 0, 0);

}