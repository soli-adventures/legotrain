/*************************************************
 * Lego Locomotive Remote Control
 * 
 * 
 * Push Button SW
 * 5 - MODE
 * 6 - SET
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
#include <LiquidCrystal_I2C.h>

const int pinCE = 10; //This pin is used to set the nRF24 to standby (0) or active mode (1)
const int pinCSN = 9; //This pin is used to tell the nRF24 whether the SPI communication is a command or message to send out
RF24 radio(pinCE, pinCSN); // Declare object from nRF24 library (Create your wireless SPI)
LiquidCrystal_I2C lcd(0x27,16,2); // Display  I2C 16 x 2 //Sainsmart 1602

//Variables
//Create up to 6 pipe addresses P0 - P5;  the "LL" is for LongLong type
const uint64_t rAddress[] = {0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL };
//const uint64_t pipe = rAddress[ locoID - 1 ];

const byte stationID = 250;
const byte PGM = 7; //the number of the key pin
const byte MODE = 5;  //push button to set mode
const byte SET = 6;   //push button to set selections within that mode

long lastDebounceTime = 0;  // the last time the output pin was toggled
long debounceDelay = 200;    // the debounce time; increase if the output flickers

// Station Display Strings
char routeTypes[][11] = {"","Connector","Limited","Short Turn","Only to...","To","Via","Special","Express","On Detour","Dwtn Loop","Winter","Depot via","KCDepot v/","MTDepot v/","SUDepot v/"};
char routeNames[][11] = {"","Service","Downtown","Tri-Cities","Market","Sunrise","Pier 39","Hong Kong","Kelvin Cty","KC Zoo","Dub/Pleasn","Airport","Lego City","Wonderland","North Pole"};
                                                                                                                                                                        
byte count = 0;
byte mode = 0;
byte train = 0;
byte routeNum = 0;
const byte MAX_ROUTES = 6;


struct SIGN_t {
  byte locoID;
  byte stationID;
  byte routeNum;
  char routeType[11];
  char routeName[11];
}; SIGN_t engine;

void setup() {
  Serial.begin(9600);
  pinMode(MODE,INPUT);
  pinMode(SET,INPUT);
  pinMode(PGM,INPUT);
  lcd.init();                   // Initialize LCD display
  lcd.backlight();
  lcd.clear(); 
  SPI.begin();                  // SPI communication initialization
  Wire.begin();  
  lcd.setCursor(0,0);
  lcd.print("Program Station");
  delay(2000);
  lcd.noBacklight();
  lcd.clear();
  
  radio.begin();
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

  if(digitalRead(PGM)) {
    locoID = getByte();
    pipe = rAddress[ locoID - 1 ];
    if(locoID > 0 && locoID < 10) {
      //Serial.println(locoID);
      success=sendByte(pipe,stationID);
      if (success) {
        Serial.println("Enter Program Mode");
        lcd.backlight();
        enterProgramMode(locoID);
      }
    }
  } else {
    Serial.println("Standy Mode");
    lcd.clear();
    lcd.noBacklight();
  }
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

void enterProgramMode (byte locoID) {
  byte routeTypesLen = (*(&routeTypes + 1) - routeTypes) -1;
  byte routeNamesLen = (*(&routeNames + 1) - routeNames) -1;
  byte maxEl[3] ={MAX_ROUTES,routeTypesLen,routeNamesLen};  
  boolean buttonState1 = digitalRead(MODE);
  boolean buttonState2 = digitalRead(SET);
  boolean success;
  byte route;

  char rType[11];
  char rName[11];

  if((millis() - lastDebounceTime) > debounceDelay) {
      if(buttonState2) {
          count++;
          if (count > maxEl[mode]) {
            count = 0;
          }
        lcd.setCursor(0,1);
        lcd.print("                   "); 
        lastDebounceTime = millis(); //set the current time
      }
      if(buttonState1) {
        count = 0;
        if (route > 0) {
          mode ++;
          if (mode > 2){
            mode = 0;
          }
        }
        lastDebounceTime = millis(); //set the current time
      }
  }

  if (mode == 0) {
    route = count;
    lcd.setCursor(0,0);
    lcd.print("Set Line Number ");
    lcd.setCursor(0,1);
    lcd.print("Line : ");
    lcd.setCursor(6,1);
    lcd.print("  ");
    lcd.setCursor(8,1);
    lcd.print(route);
    lcd.print("     ");
  } else if (mode == 1) {
    strlcpy(rType,routeTypes[count],11); 
    lcd.setCursor(0,0);
    lcd.print("Set Route Type  ");
    lcd.setCursor(0,1);
    lcd.print(rType);       
  } else if (mode == 2) {
    strlcpy(rName,routeNames[count],11);
    lcd.setCursor(0,0);
    lcd.print("Set Route Name  ");
    lcd.setCursor(0,1);
    lcd.print(rName);
  }
  uint64_t pipe = rAddress[locoID - 1];
  radio.openReadingPipe(0,pipe);  //open reading or receive pipe
  radio.stopListening(); //go into transmit mode
  //Serial.println(route);
  //Serial.println(rType);
  //Serial.println(rName);
  
  engine.routeNum = route;
  if (mode > 0) {
    strlcpy(engine.routeType,rType,11);
    strlcpy(engine.routeName,rName,11);
  } else if (mode == 0) {
    strlcpy(engine.routeType,"",11);
    strlcpy(engine.routeName,"",11);
  }

  success=sendPayload(pipe,engine);
  //Serial.println(success);
}
