#include <Arduino.h>
#include <Botao.h>
#include <Preferences.h> //Biblioteca nativa para salvar dados na memoria permanente 

void apagarRegistros();


Preferences prefs;//* Cria o objeto q gerencia a memória permanente(NVS)
Botao btnBoot(0);

void setup() 
{
  Serial.begin(115200);

  btnBoot.iniciar();

  btnBoot.setLongPressTime(3000);

  btnBoot.aoSoltarLongo(apagarRegistros);

//!------------------------------------------------------------------------
//*Abre a "Gaveta" (namespace) chamada "contadore" na memória Flash 
//* O paramêtro 'false' abre em modo de leitura e escrita
//* 'True' seria apenas leitura.

prefs.begin("contadores", false);


//* Lendo valores salvos nas "entiqueta" (chaves) boots e tempo
//* Ser for a primeira vez que o código roda e a chave não existir,
//* retorna 0 como padrão.
uint32_t boots = prefs.getUInt("boots", 0);
uint32_t ultimoTempo = prefs.getUInt("tempo", 0);

boots++;

prefs.putUInt("boots", boots);
//* Fecha a "Gaveta" para liberar recursos e garantir a integridade dos dados
prefs.end();

Serial.printf("\n\r Este ESP32 já ligou %u vezes\n", boots);
Serial.printf("Na ultima vez ele ficou ligado %us", ultimoTempo);

}

void loop() 
{
btnBoot.atualizar();

static unsigned long tempoAnterior = 0;
unsigned long tempoAtual = millis();
unsigned long duracao = tempoAtual - tempoAnterior;

if(duracao > 1000)
{ 
  tempoAnterior = tempoAtual;

  prefs.begin("contadores", false);
  prefs.putUInt("tempo", tempoAtual / 1000);
  prefs.end();
}

}
void apagarRegistros()
{
    prefs.begin("contadores");

    prefs.remove("tempo");
    prefs.remove("boots");

    prefs.end();
}
