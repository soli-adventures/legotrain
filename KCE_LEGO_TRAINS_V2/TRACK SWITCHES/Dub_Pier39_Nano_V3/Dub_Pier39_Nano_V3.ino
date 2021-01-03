 
 /*************************************************
 * Lego Switch RF module for track control
 * 
 * NRF24L01 2.4GHz Wireless XCVR Module
 * 10    - CE
 * 9   - CS(N)
 * 11   - MOSI
 * 12   - MISO
 * 13   - SCK
 * 3.3V - VCC
 * GND  - GND
 * 
 * DS3231 RTC and 1602 LCD with IC2
 * SCL, SDA, VCC, GND
 * 
 * Photoresistor Key Pin - 7 (Track switches)
 * 
 */

#include <SPI.h> //Call SPI library so you can communicate with the nRF24L01+
#include <nRF24L01.h> //nRF2401 libarary found at https://github.com/tmrh20/RF24/
#include <RF24.h> //nRF2401 libarary found at https://github.com/tmrh20/RF24/
#include <Servo.h> // Track switch motor library

Servo servo;

//Variables and Definitions
const int pinCE = 10; //This pin is used to set the nRF24 to standby (0) or active mode (1)
const int pinCSN = 9; //This pin is used to tell the nRF24 whether the SPI communication is a command or message to send out
RF24 radio(pinCE, pinCSN); // Declare object from nRF24 library (Create your wireless SPI)


//Create up to 6 pipe addresses P0 - P5;  the "LL" is for LongLong type
const uint64_t rAddress[] = {0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL };

const byte keyPin = 2; //the number of the key pin
byte stationID = 52; //52 = Dublin/Pleasanton split to Kelvin City/Market
byte doubleCheck = 0;

// Pier 39/ Dublin switch - Left
byte SW52 = 3;
const byte STRAIGHT = 25;
const byte TURN = 105;
byte SW52Points;

// Winter Wonderland Switch - Right
byte SW52A = 4;
const byte STRAIGHT52A = 105;
const byte TURN52A = 25;
byte SW52APoints;

// Push Buttons  
const byte P1 = 8;
const byte P2 = 7; 

int menu =0;

// Debounce button variables
long lastDebounceTime = 0;  // the last time the output pin was toggled
long debounceDelay = 200;    // the debounce time; increase if the output flickers
boolean firstTime = true;
                             
byte count = 0;
byte mode = 0;
byte train = 0;
byte routeNum = 0;


struct SIGN_t {
  byte locoID;
  byte stationID;
  byte routeNum;
  char routeType[11];
  char routeName[11];
}; SIGN_t engine;

void setup() {
  byte i;
  Serial.begin(9600);
  Serial.println("Switch Station Module");

  SPI.begin();                  // SPI communication initialization

  pinMode(keyPin,INPUT);//initialize the key pin as input (IR Sensor)
  pinMode(P1,INPUT);
  pinMode(P2,INPUT);
  pinMode(SW52A,OUTPUT);
  pinMode(SW52,OUTPUT); //initialize servo pin 
  
  radio.begin();  //Start the nRF24 module

  radio.setPALevel(RF24_PA_MIN);  // "short range setting" - increase if you want more range AND have a good power supply
  radio.setChannel(108);          // the higher channels tend to be more "open"

  // Open up to six pipes for message from Locomotives
  radio.openReadingPipe(0,rAddress[0]);
  radio.openReadingPipe(1,rAddress[1]);
  radio.openReadingPipe(2,rAddress[2]);
  radio.openReadingPipe(3,rAddress[3]);
  radio.openReadingPipe(4,rAddress[4]);
  radio.openReadingPipe(5,rAddress[5]);

}

void loop() {
  boolean success;
  byte locoID;
  uint64_t pipe;

  if(digitalRead(P2)) {
    Serial.println("P2 pressed");
    if (SW52APoints == TURN52A) {
      SW52APoints = switchTrack52A(SW52A,STRAIGHT52A);
    } else {
      SW52APoints = switchTrack52A(SW52A,TURN52A);
    }  
  }

  if(digitalRead(P1)) {
    Serial.println("P1 pressed");
    if (SW52Points == TURN) {
      SW52Points = switchTrack(SW52,STRAIGHT);
    } else {
      SW52Points = switchTrack(SW52,TURN);
    }  
  }

  if (digitalRead(keyPin) == LOW) {
    switchTrains();
  }
}

/*
 * Methods
 */


boolean switchTrains() {
  boolean success;
  uint64_t pipe; //variable to hold which reading pipe sent data
  byte locoID = 0; //used to store payload from transmit module
  
  locoID = getByte();
  pipe = rAddress[ locoID - 1 ];
  if(locoID > 0 && locoID < 10) {
    //Serial.println(locoID);
    success=sendByte(pipe,stationID);
    if (success) {
      //Serial.println("Switch Mode");
      engine = getPayload();
      //Serial.print("Engine Number: ");
      //Serial.println(engine.locoID);
      //Serial.print("Switch ID: ");
      //Serial.println(engine.stationID);
      //Serial.print("Route Number: ");
      //Serial.println(engine.routeNum);
      //Serial.print("Route Type: ");
      //Serial.println(engine.routeType);
      //Serial.print("Route Name: ");
      //Serial.print(engine.routeName);
      //Serial.println();
      getDestination();
      success=sendPayload(pipe,engine);
      if (engine.stationID == stationID) {
        detectTrains();
      }
    }
  }
  return success;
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

boolean sendByte(uint64_t pipe,byte msg) {
  boolean worked;
  radio.openWritingPipe(pipe);
  worked = radio.write(&msg, sizeof(msg));
  return worked;
}

boolean sendPayload(uint64_t pipe,struct SIGN_t msg) {
  boolean worked;
  radio.openWritingPipe(pipe);
  worked = radio.write(&msg, sizeof(msg));
  return worked;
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

void getDestination() {


  if (strcmp(engine.routeType,"Only to...") == 0 && strcmp(engine.routeName,"RT Airport") == 0) {
    if (engine.routeNum == 1 || engine.routeNum == 2){
      strlcpy(engine.routeType,"To:",11);
      strlcpy(engine.routeName,"Sunrise",11);
    } else if (engine.routeNum == 3){
      strlcpy(engine.routeName,"KC Zoo",11);
    } else if (engine.routeNum == 5){
      strlcpy(engine.routeType,"To:",11);
      strlcpy(engine.routeName,"KC Zoo",11);
    }
  } else if (strcmp(engine.routeType,"Depot via") == 0 && strcmp(engine.routeName,"RT Airport") == 0) {
    strlcpy(engine.routeType,"KCDepot v/",11);
    strlcpy(engine.routeName,"Going NIS",11);
  } else if (strcmp(engine.routeType,"KCDepot v/") == 0) {
    strlcpy(engine.routeType,"KCDepot",11);
    strlcpy(engine.routeName,"Going NIS",11);
  } else if (strcmp(engine.routeType,"MKDepot v/") == 0) {
    strlcpy(engine.routeType,"MKDepot v/",11);
    strlcpy(engine.routeName,"Market",11);
  } else if (strcmp(engine.routeType,"Depot via") == 0) {
    strlcpy(engine.routeType,"Depot via",11);
  } else if (engine.routeNum == 1 && strcmp(engine.routeType,"Short Turn") == 0) {
    strlcpy(engine.routeType,"Short Turn",11);
    strlcpy(engine.routeName,"Pier 39",11);
  } else if (engine.routeNum == 2 && strcmp(engine.routeType,"Short Turn") == 0) {
    strlcpy(engine.routeType,"Short Turn",11);
    strlcpy(engine.routeName,"Pier 39",11);
  } else if (engine.routeNum == 1) {
    strlcpy(engine.routeName,"Market",11);
  } else if (engine.routeNum == 2) {
    strlcpy(engine.routeType,"Express",11);
    strlcpy(engine.routeName,"Market",11);
  } else if (engine.routeNum == 3) {
    strlcpy(engine.routeName,"KC Zoo",11);
  } else if (engine.routeNum == 4){
    strlcpy(engine.routeType,"Dwtn Loop",11);
    strlcpy(engine.routeName,"RT Airport",11);
  } else if (engine.routeNum == 5) {
    strlcpy(engine.routeName,"KC Zoo",11);
  } else if (engine.routeNum == 6){
    strlcpy(engine.routeType,"Winter",11);
    strlcpy(engine.routeName,"Wonderland",11);
  }

  if (strcmp(engine.routeType,"Special") == 0) {
    strlcpy(engine.routeName,"Service",11);
  } 
}

void detectTrains() {
  if (strcmp(engine.routeName,"Wonderland") == 0 || strcmp(engine.routeName,"North Pole") == 0) {
    SW52APoints=switchTrack52A(SW52A,TURN52A);
  } else if (engine.routeNum == 6) {
    SW52APoints=switchTrack52A(SW52A,TURN52A);
  } else {
    SW52APoints=switchTrack52A(SW52A,STRAIGHT52A);
  }
  
  if (strcmp(engine.routeName,"RT Airport") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeName,"Going NIS") == 0 && engine.locoID == 2) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeName,"Going NIS") == 0 && engine.locoID == 3) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeType,"Depot via") == 0 && strcmp(engine.routeName,"RT Airport") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeType,"KCDepot v/") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeType,"KC Depot") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeType,"MKDepot v/") == 0) {
    SW52Points=switchTrack(SW52,TURN);
  } else if (strcmp(engine.routeType,"Depot via") == 0 && engine.locoID == 5) {
    SW52Points=switchTrack(SW52,TURN);
  } else if (strcmp(engine.routeName,"Lego City") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeName,"Sunrise") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeName,"Pier 39") == 0) {
    SW52Points=switchTrack(SW52,TURN);
  } else if (strcmp(engine.routeName,"RT Airport") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeName,"Market") == 0) {
    SW52Points=switchTrack(SW52,TURN);
  } else if (strcmp(engine.routeName,"Kelvin City") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (strcmp(engine.routeName,"KC Zoo") == 0) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (engine.routeNum == 0 || engine.routeNum == 4 || engine.routeNum == 5) {
    SW52Points=switchTrack(SW52,STRAIGHT);
  } else if (engine.routeNum == 0 && engine.locoID == 5) {
    SW52Points=switchTrack(SW52,TURN);
  } else {
    SW52Points=switchTrack(SW52,STRAIGHT);
  }
}

byte switchTrack (byte switchID, byte direction){
  //Serial.println("switchTrack");
  //Serial.println(direction);
  if (SW52Points != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW52Points = direction;
  }
  return SW52Points;
}

byte switchTrack52A (byte switchID, byte direction){
  //Serial.println("switchTrack");
  //Serial.println(direction);
  if (SW52APoints != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW52APoints = direction;
  }
  return SW52APoints;
}
