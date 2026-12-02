#include <Arduino.h>
//* Bibliote nativa para gerenciar um sistema de arquivos na Flahs
#include <LittleFS.h>

void setup() 
{
Serial.begin(115200);


//* LittleFS.begin() inicializa a partição de arquivos na memória (como "plugar um pendrive")
if(!LittleFS.begin())
{
    Serial.println("Falha ao montar o LittleFS! Faça o Upload Filesystem Image");
    return;
}
//*Abre o arquivo "/mensagem.txt" localizado na raiz
//*Modos de abertura mais comuns:
//* "r" = Read (apenas leitura)
//* "w" = Write (escrever - apaga o conteúdo anterior e cria um novo)
//* "a" = Append (anaxar - escreve no final sem apagar o que já existia)
File arquivoTexto = LittleFS.open("/mensagem.txt", "r");

if(!arquivoTexto)
{
 Serial.println("Arquivo não encontrado!");
 
 return;
}

  Serial.println("Conteudo do arquivo: ");
  
  while(arquivoTexto.available())
  {
  Serial.write(arquivoTexto.read());
//==========================================================
  arquivoTexto.close();

  //Integridade do arquivo(Não entende depois de um tempo)
  //Liberar o buffer da memória ram(deixando menor)
  //Memória limitada no ESP32(NÃO LIMITA E DEIXA EM ABERTO)
//==========================================================
  }

  
}

void loop() 
{

}