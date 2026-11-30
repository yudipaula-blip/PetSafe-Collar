#include <WiFi.h>
#include <WebServer.h>
#include <TinyGPSPlus.h>


// ===============================
// CONFIGURAÇÃO DO GPS NEO-6M
// ===============================


// GPS TX -> ESP32 GPIO16
#define GPS_RX 16


// GPS RX -> ESP32 GPIO17
#define GPS_TX 17


// Cria o objeto do GPS
TinyGPSPlus gps;


// Usa a UART2 do ESP32
HardwareSerial GPS(2);




// ===============================
// CONFIGURAÇÃO DO WI-FI
// ===============================
// A coleira cria a própria rede Wi-Fi.
// O celular conecta nela e o app lê a localização em:
//   http://192.168.4.1/localizacao


const char* WIFI_NOME = "PetSafe-Coleira";
const char* WIFI_SENHA = "petsafe123";  // mínimo 8 caracteres


WebServer servidor(80);


// Bateria fixa só para a demonstração (não há sensor de bateria)
const int BATERIA = 85;




// ===============================
// ROTAS DO SERVIDOR
// ===============================


// GET /localizacao -> JSON lido pelo aplicativo
void enviarLocalizacao() {


  String json = "{";
  json += "\"valido\":";
  json += gps.location.isValid() ? "true" : "false";
  json += ",\"lat\":";
  json += String(gps.location.lat(), 6);
  json += ",\"lng\":";
  json += String(gps.location.lng(), 6);
  json += ",\"satelites\":";
  json += String(gps.satellites.value());
  json += ",\"bateria\":";
  json += String(BATERIA);
  json += "}";


  servidor.send(200, "application/json", json);
}


// GET / -> página simples para testar pelo navegador do celular
void paginaInicial() {


  String html = "<meta name='viewport' content='width=device-width'>";
  html += "<h2>PetSafe Collar</h2>";


  if (gps.location.isValid()) {
    html += "<p>Latitude: " + String(gps.location.lat(), 6) + "</p>";
    html += "<p>Longitude: " + String(gps.location.lng(), 6) + "</p>";
  } else {
    html += "<p>Aguardando sinal do GPS...</p>";
  }


  html += "<p>Satelites: " + String(gps.satellites.value()) + "</p>";
  html += "<p><a href='/localizacao'>/localizacao</a></p>";


  servidor.send(200, "text/html; charset=utf-8", html);
}




// ===============================
// CONFIGURAÇÃO INICIAL
// ===============================


void setup() {


  // Comunicação com o computador
  Serial.begin(115200);


  // Comunicação com o NEO-6M
  GPS.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);


  Serial.println();
  Serial.println("================================");
  Serial.println("       ESP32 + GPS NEO-6M");
  Serial.println("================================");
  Serial.println();


  // Cria a rede Wi-Fi da coleira
  WiFi.softAP(WIFI_NOME, WIFI_SENHA);


  Serial.print("Rede Wi-Fi: ");
  Serial.println(WIFI_NOME);
  Serial.print("Endereco da coleira: http://");
  Serial.println(WiFi.softAPIP());  // normalmente 192.168.4.1


  // Rotas
  servidor.on("/", paginaInicial);
  servidor.on("/localizacao", enviarLocalizacao);
  servidor.begin();


  Serial.println("Servidor iniciado!");
  Serial.println("GPS inicializado!");
  Serial.println("Aguardando sinal dos satelites...");
  Serial.println();
}




// ===============================
// PROGRAMA PRINCIPAL
// ===============================


void loop() {


  // Lê os dados enviados pelo GPS
  while (GPS.available() > 0) {


    char dado = GPS.read();


    // Envia os dados para a biblioteca TinyGPSPlus
    gps.encode(dado);
  }


  // Atende o aplicativo
  servidor.handleClient();




  // Mostra o status no monitor serial a cada 3 segundos
  // (sem delay, para não travar o servidor)
  static unsigned long tempoAnterior = 0;


  if (millis() - tempoAnterior >= 3000) {


    tempoAnterior = millis();


    if (gps.location.isValid()) {


      Serial.println("================================");
      Serial.println("       LOCALIZACAO ENCONTRADA");
      Serial.println("================================");


      Serial.print("Latitude:  ");
      Serial.println(gps.location.lat(), 6);


      Serial.print("Longitude: ");
      Serial.println(gps.location.lng(), 6);


      Serial.print("Satelites: ");
      Serial.println(gps.satellites.value());


      Serial.print("Google Maps: https://www.google.com/maps?q=");
      Serial.print(gps.location.lat(), 6);
      Serial.print(",");
      Serial.println(gps.location.lng(), 6);


      Serial.print("Celulares conectados: ");
      Serial.println(WiFi.softAPgetStationNum());
      Serial.println();


    } else {


      Serial.println("Aguardando localizacao...");


      Serial.print("Satelites encontrados: ");
      Serial.println(gps.satellites.value());
    }
  }
}