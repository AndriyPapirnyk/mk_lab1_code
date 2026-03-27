#include <WiFi.h>
#include <WebServer.h>

// pins
const int ledPins[] = {2, 4, 5};
const int numLeds = 3;
const int buttonPin = 19;

const char* ap_ssid = "ESP32_Lab1_WROOM";
const char* ap_password = "12345678";
WebServer server(80);

// alg variables
bool isPaused = false;
int currentLed = 0;
unsigned long lastBlinkTime = 0;
const int blinkInterval = 500; 

// iterrapt and buttons vars 
volatile bool buttonFlag = false;  
volatile int isrButtonState = LOW; 
volatile unsigned long lastIsrTime = 0;
unsigned long buttonPressTime = 0;
bool isHolding = false;
const int holdThreshold = 1000;         

// isr
void IRAM_ATTR buttonISR() {
  unsigned long interruptTime = millis();
  if (interruptTime - lastIsrTime > 50) {
    isrButtonState = digitalRead(buttonPin);
    buttonFlag = true;
    lastIsrTime = interruptTime;
  }
}

// webserver
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>Lab1</title>
  <script>
    setInterval(function() {
      fetch('/state')
        .then(response => response.text())
        .then(data => {
          document.getElementById('status').innerText = data;
        });
    }, 500);
  </script>
</head>
<body>
<h1>lab1: alg 8 Papirnyk Andriy</h1>
<p>Alg state: <b id="status">%STATE%</b></p>
<button onclick="location.href='/toggle'">Switch alg</button>
</body>
</html>
)rawliteral";

void handleRoot() {
  String page = htmlPage;
  page.replace("%STATE%", isPaused ? "Pause" : "Working");
  server.send(200, "text/html", page); 
}

void handleToggle() {
  isPaused = !isPaused;
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleGetState() {
  server.send(200, "text/plain", isPaused ? "Pause" : "Working");
}

void handleWebClient() {
  server.handleClient(); 
}

// func of holding
void processButtonLogic() {
  if (buttonFlag) {
    buttonFlag = false; 
    
    if (isrButtonState == HIGH) {
      buttonPressTime = millis();
      isHolding = false;
    } else {
      isHolding = false; 
    }
  }

  if (isrButtonState == HIGH && !isHolding) {
    if (millis() - buttonPressTime >= holdThreshold) {
      isPaused = !isPaused;
      isHolding = true; 
      Serial.println(isPaused ? "Algoritm stopped" : "Algoritm resumed");
    }
  }
}

// alg of diods
void executeLedAlgorithm() {
  if (!isPaused) {
    if (millis() - lastBlinkTime >= blinkInterval) {
      lastBlinkTime = millis();
      
      digitalWrite(ledPins[currentLed], LOW); 
      currentLed = (currentLed + 1) % numLeds; 
      digitalWrite(ledPins[currentLed], HIGH); 
    }
  }
}

// setup
void setup() {
  Serial.begin(9600);

  for (int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  digitalWrite(ledPins[currentLed], HIGH); 

  pinMode(buttonPin, INPUT); 
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, CHANGE);

  Serial.println("\n Running");
  WiFi.softAP(ap_ssid, ap_password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("Network: "); Serial.println(ap_ssid);
  Serial.print("Password: "); Serial.println(ap_password);
  Serial.print("IP: "); Serial.println(IP);

  server.on("/", handleRoot);
  server.on("/toggle", handleToggle);
  server.on("/state", handleGetState);
  server.begin();
  Serial.println("Web-server running!");
}

void loop() {
  handleWebClient();       
  processButtonLogic();   
  executeLedAlgorithm();   
}
