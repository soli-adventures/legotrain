/*************************************************
 * Lego Locomotive Remote Control
 * 
 * 
 * Push Button SW
 * 5 - P1
 * 6 - P2
 * 
 * OLED
 * 5.5 - Vin
 * GND - GND
 * SCL - A5
 * SDA - A4
 * 
 */

#include <SPI.h> //Call SPI library so you can communicate with the nRF24L01+
#include <nRF24L01.h> //nRF2401 libarary found at https://github.com/tmrh20/RF24/
#include <RF24.h> //nRF2401 libarary found at https://github.com/tmrh20/RF24/
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const int pinCE = 10; //This pin is used to set the nRF24 to standby (0) or active mode (1)
const int pinCSN = 9; //This pin is used to tell the nRF24 whether the SPI communication is a command or message to send out

RF24 radio(pinCE, pinCSN); // Declare object from nRF24 library (Create your wireless SPI)

//Variables
//Create up to 6 pipe addresses P0 - P5;  the "LL" is for LongLong type
const uint64_t rAddress[] = {0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL };
byte locoID = 5; //Locomotive ID
const uint64_t pipe = rAddress[ locoID - 1 ];
const byte keyPin = 7; //the number of the key pin

struct SIGN_t {
  byte locoID;
  byte stationID;
  byte routeNum;
  char routeType[11];
  char routeName[11];
}; SIGN_t destSign;

void setup() {
  Serial.begin(9600);
  pinMode(keyPin,INPUT);//initialize the key pin as input
  
  radio.begin();  //Start the nRF24 module

  radio.setPALevel(RF24_PA_LOW);  // "short range setting" - increase if you want more range AND have a good power supply
  radio.setChannel(108);          // the higher channels tend to be more "open"

  // Open up to six pipes for message from Locomotives
  radio.openReadingPipe(0,pipe);  //open reading or receive pipe
  radio.stopListening();

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3D for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    exit;
  }
  display.display();
  display.clearDisplay();
  destSign.routeNum = 0;
  Serial.println(destSign.routeType);
  Serial.println(destSign.routeName);
  renderSign(destSign);
}

void loop() {
  boolean program;
  boolean success;
  byte stationID;

  if (digitalRead(keyPin) == LOW) {
    success = sendByte(pipe,locoID);
    if (success) {
      stationID = getByte();
      Serial.println(stationID);
      destSign.stationID = stationID;
      destSign.locoID = locoID;
      if(stationID >= 240) {
        Serial.println("Program Mode");
        destSign = getPayload();
        renderSign(destSign);
      } else {
        Serial.println("Switch Mode");
        success=sendPayload(pipe,destSign);
        if(success) {
          destSign = getPayload();
          renderSign(destSign);
          Serial.println("DONE");
        }
      }
    }
  }
}

boolean sendByte(uint64_t pipem,byte data) {
  boolean ok;
  radio.stopListening();
  radio.openWritingPipe(pipe);
  if(!radio.write(&data, sizeof(data)))  ok = false; //write the correct number to the nRF24 module, and check that it was received
    else ok = true; //it was received
  return ok;
}

byte getByte() {
  byte message;
  radio.startListening();
  unsigned long startTimer = millis();  //start timer, we will wait 200ms 
  bool timeout = false;
  while(!radio.available() && !timeout) { //run while no receive data and not timed out
    if (millis() - startTimer > 200 ) timeout = true; //timed out
  }

  if (timeout); //no data received
  else {
    radio.read(&message,sizeof(message)); // read message
  }
  radio.stopListening(); // go back to transmit mode
  return message;
}

struct SIGN_t getPayload() {
  struct SIGN_t message;
  radio.startListening();
  unsigned long startTimer = millis();  //start timer, we will wait 200ms 
  bool timeout = false;
  while(!radio.available() && !timeout) { //run while no receive data and not timed out
    if (millis() - startTimer > 200 ) timeout = true; //timed out
  }

  if (timeout); //no data received
  else {
    radio.read(&message,sizeof(message)); // read message
  }
  radio.stopListening(); // go back to transmit mode
  return message;
}

boolean sendPayload(uint64_t pipe,struct SIGN_t msg) {
  boolean worked;
  radio.openWritingPipe(pipe);
  worked = radio.write(&msg, sizeof(msg));
  return worked;
}

void renderSign(struct SIGN_t data){
  String routeType = data.routeType;
  String routeName = data.routeName;
  
    display.clearDisplay();
    display.setTextSize(3); 
    display.setTextColor(WHITE);
    if(data.routeNum == 0) {
      display.setCursor(8,0);
      display.println("NOT IN");
      display.setCursor(0,40);
      display.println("SERVICE");
      display.display();

    } else {
      display.setTextSize(4); //4 = 5 digits/line 128/5=25.6
      if(data.routeNum > 9) {
        display.setCursor(38.4,0);
      } else {
        display.setCursor(51.2,0);
      }
      display.println(data.routeNum);

      display.setTextSize(2); 
      display.setTextColor(WHITE);
      display.setCursor(findXPos(routeType),32);
      display.println(routeType);
      display.setCursor(findXPos(routeName),48);
      display.println(routeName);
       
    }
    display.display();
}

float findXPos(String str) {
  float xPos = 0;
  int strLength;
  strLength = str.length();
  xPos = (11 - strLength)/2 * 11.6;

  return xPos;
}
