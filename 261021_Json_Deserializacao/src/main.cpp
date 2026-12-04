#include <Arduino.h>
#include <ArduinoJson.h>



void setup()
{
  Serial.begin(115200);
  
 //* RAW  String Literal
  const char* resposta = 
  R"({
  "nome" : "Gustavo",
  "idade" : 17,
  "naturalidade" : "Santo andre",
  "profissao" : "Desempregado",
  "isSingle" : true,
  "hobbies" : ["jogar", "codar", "dormindo"],
  "endereco": 
   {
    "rua" : "Niteroi",
    "numero" : 180,
    "coordenadas": 
      {
        "lat": -23.62,
        "lon": -46.55
      }
   }
  })";



   JsonDocument doc;

   //* DeserializationError =  tipo, um classe do ArduinoJson que guarda o código
  //* informando que o parse (Segmetação de chave valor) terminou
  DeserializationError errorJson = deserializeJson(doc, resposta);

  //  deserializeJson(doc, resposta);

  //* ================//==============//possiveis erros//======================//=========================
  //* 0 ou OK                Sucesso
  //* 1 ou Empty Input        entrada vazia ou timeout de stream
  //* 2 ou IncompleteInput     Json cortado antes de terminar
  //* 3 ou InvalidInput         Sintaxe invalida
  //* 4 ou NoMemory              Memoria insuficiente para montar o documento ( API do pokemon - retorna um json muito grande)
  //* 5 ou TooDeep                alinhamento acima do limite definido pela função NestingLimit defenido como
  //*                             padrao em ARDUINOJSON_DEFAULT_NESTING_LIMIT = 10
  //*                             cada { ou [ aberto dentro do outro soma um nível   
  //*                             exemplo: {"a": {"b" : [1,2]}} tem 3 níveis
  //*===================================//===========================//=======================================
switch(errorJson.code())
{
  case DeserializationError::Ok:

    
  break;
  case DeserializationError::InvalidInput:
    Serial.println("JSON com Sintaxe invalida");
  return;

  case DeserializationError::EmptyInput:
    Serial.println("JSON vazio ou expirou o tempo");
  return;
  case DeserializationError::IncompleteInput:
    Serial.println("JSON incompleto");
  case DeserializationError::NoMemory:
  Serial.println("Sem memoria");
  return;

  case DeserializationError::TooDeep:
   Serial.println("Aninhamento acia do limite definido pela função");
  return;  
  default:
   Serial.print(errorJson.c_str());
   return;
}


//* Verificar a existencia da chave e seu tipo correto

String nome = doc["nome"] | "Não informado";
String naturalidade = doc["naturalidade"] | "Nao informado";
//*Verifica a existência da chave e um valor padrao caso nao existir passase um valor negativo definido
//* para indicar a inexrencia poir 0 neste caso é um valor possivel
//* o Simbolo "|" (pipe) aqui não é um "OU bit a bit" , a biblioteca redefine esse
//* operador para siginifcar "Valor padrão",a logica é seo valor a esquerda pudar
//* ser convertifo psts o tipo da deireita ele, usa ele, se nao uso o da direit
int idade = doc["idade"] | -1;
String profissao = doc["profissao"] | "Não informado";
//* Por padrão uma variavel boleana
bool estadoCivil = doc["isSingle"] | false;


//?====================================SEPARADO==========================================================
int numeros[] ={10, 20, 30, 40, 50};
//* for range-based for loop | for baseado em intervalos 
//* informalmente é chamado de foreach (para cada)

for(int n : numeros)
    Serial.println(n);
//?=====================================================================================================

//*=========Tratamento de vetores============
const char* vetor_hobbies[10];
size_t posicaoHobbies = 0;

size_t tamanhoVetorMax = sizeof(vetor_hobbies) / sizeof(vetor_hobbies[0]);

//*size_t é o tipo inteiro usado para representar tamanhos e quantidade
//* de bytes de memória, números de elementos e índices de vetor, é o tipo que
//* a função sizeoff() retorna. Não tem sinal (unsigned ) e a largura depende
//* da arquitetura mas tem o tamanho necessário para representar qualquer objeto
//* na memória da máquina em questão.

//*sizeof() retorna o tamanho em bytes, porem cada posição pode ter mais que um byte
//* por isso dividimos o tamanho total pelo tamanho de um item do vetor existente,
//* como sempre existe a posição [0], utilizamos ela como padrão.

//* sizeof() em printf usa %zu
if(doc["hobbies"].is<JsonArray>())
{
  for(JsonVariantConst v: doc["hobbies"].as<JsonArrayConst>())
  {
    if(posicaoHobbies >= tamanhoVetorMax)
      break;

      vetor_hobbies[posicaoHobbies++] = v | "Não Informado";
  }
   
   //* JsonVariantConst representa um valor Json qualquer:texto, número, booleando, nulll, objeto ou array
   //* O tipo só é conhecido em tempo de execução, por isso é necessário verificar com is<T>() e converter
   //* com as <T>. É usado quando ainda não se sabe ou não importa o que está sendo guardado ali

   //* JsonArrayConst representa um array Json, e oferece operações de array:
   //* array.size()                  retorna quantidade de itens
   //* array.isNull()                retorna true se não aponta para um array
   //* arry.nesting()                retorna a profundidade de aninhamento dentro do array
   //* array[i] = item na posição i ex.: array[1].as<const char*>() retornaria um "texto"
   //* array[i] | default retorna item ou valor padrão se null]
   //* array[i].is<T>() retorna true para o teste de tipo T
   //* Acessar um índice fora do limite do array não trava, retorna valor nulo(0, false, nullptr)
   //*
   //*Em casos de arrat de numeros ou booleanos é possivel copiar um array para outro(NÃO FUNCIONA COM STRINGS!!!)
   //*int notas [10];
   //*size_t quantidadeItensCopiados = copyArray(doc["numeros"].as<JsonArrayConst>(), notas);
   //*quando o vetor destino enche não trava e devolve quantos itens foram copiados.
   //*=============//================================//================================


   for(size_t i = 0; i < posicaoHobbies; i++){
    Serial.printf("Hobby %d: %s\n\r", i + 1, vetor_hobbies[i]);

   }
}


//  const char* nome = doc["nome"];
  //  int idade = doc["Idade"];
  //  const char* naturalidade = doc["Naturalidade"];
  //  const char* profissao = doc["Profissao"];
  //  bool isSingle = doc["isSingle"];

   Serial.printf("\n Meu nome é: %s tenho %s, sou de %s, sou %s, e atualmente estou %s",
     nome,
     idade < 0 ? "Não informado" : String(idade).c_str(), 
     naturalidade,
     profissao,
     estadoCivil ? "Solteiro" : "Triste"
  );
  //*Aninhamento
  //*Jeito 01
  if(doc["endereco"]["rua"].is<const char*>())
    const char* rua = doc["endereco"]["rua"].as<const char*>();
  
  float lat = doc["endereco"]["coordenadas"]["lat"] | 0.0f;

  //*jeito 2
  JsonObjectConst endereco = doc["endereco"];
  Serial.println(endereco["numero"].as<const char*>());
  Serial.println(endereco["coordenadas"]["lon"].as<float>());

  JsonObjectConst coordenadas = doc["endereco"]["coordenadas"];
  Serial.println(coordenadas["lat"].as<float>());
  Serial.println(coordenadas["lon"] | 0.0f);

}

void loop() 
{



}