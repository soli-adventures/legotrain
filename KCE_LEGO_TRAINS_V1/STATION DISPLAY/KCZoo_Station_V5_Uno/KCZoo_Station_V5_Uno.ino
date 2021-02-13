 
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
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>

// Define Slave I2C Address
#define DEFAULT_PLATFORM 1
#define MAX_PLATFORM 1

Servo servo;

//Variables and Definitions
const int pinCE = 10; //This pin is used to set the nRF24 to standby (0) or active mode (1)
const int pinCSN = 9; //This pin is used to tell the nRF24 whether the SPI communication is a command or message to send out
RF24 radio(pinCE, pinCSN); // Declare object from nRF24 library (Create your wireless SPI)
//LiquidCrystal_I2C lcd(0x27,20,4); // Display  I2C 20 x 4
LiquidCrystal_I2C lcd(0x3F,16,2); // Display  I2C 16 x 2
RTC_DS1307 RTC;


//Create up to 6 pipe addresses P0 - P5;  the "LL" is for LongLong type
const uint64_t rAddress[] = {0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL };

const byte keyPin = 2; //the number of the key pin
byte stationID = 2; //1 = Hong Kong Station
byte p_stationID = 252; //Hong Kong Program Station ID
byte doubleCheck = 0;
const byte MAX_ROUTES = 6; //Maximum number of lines

// Cargo/Passenger Track Switch variables - RT Switch
byte SW201 = 3;
byte SW202 = 4;
const byte STRAIGHT202 = 105;
const byte TURN202 = 25;
const byte STRAIGHT201 = 105;
const byte TURN201 = 25;
byte SW201Points;
byte SW202Points;


// Push Buttons
//byte dipPins[] = {4,5};
//const byte PGM1 = 4;
//const byte PGM2 = 5;
const byte PGM = 5;

// Push Buttons  
const byte P3 = 6;     
const byte P2 = 7;
const byte P1 = 8; 

// RTC variables
int hourupg;
int minupg;
int yearupg = 2020;
int monthupg;
int dayupg;
int menu =0;

// Debounce button variables
long lastDebounceTime = 0;  // the last time the output pin was toggled
long debounceDelay = 200;    // the debounce time; increase if the output flickers
boolean firstTime = true;


// Station Display Strings
// Station Display Strings
char routeTypes[][11] = {"","Connector","Limited","Short Turn","Only to...","To","Via","Special","Express","On Detour","Dwtn Loop","Winter","Depot via","KCDepot v/","MTDepot v/"};
char routeNames[][11] = {"","Service","Downtown","Tri-Cities","Market","Sunrise","Pier 39","Hong Kong","Kelvin Cty","KC Zoo","Dub/Pleasn","Airport","Lego City","Wonderland","North Pole"};
char train3Message[][17] = {"   Airport      ",
                            "   Lego City    ",
                            "    Sunrise     "};

char train4Message[][17] = {"    Airport     "};
                           
char train5Message[][17] = {"Dublin/Pleasantn",
                            "    Pier 39     ",
                            " Dtwn SF/Market "};

char train6Message[][17] = {"Dublin/Pleasantn"};

char months[][4] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
                             
byte count = 0;
byte mode = 0;
byte train = 0;
byte routeNum = 0;
byte pgm = 0;
byte switcher = 0;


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

  lcd.init();                   // Initialize LCD display
  lcd.backlight();
  lcd.clear();                  // Clears the LCD display
  SPI.begin();                  // SPI communication initialization

  pinMode(keyPin,INPUT);//initialize the key pin as input (IR Sensor)
  pinMode(P2,INPUT);
  pinMode(P3,INPUT);
  pinMode(SW201,OUTPUT); //initialize servo pin
  pinMode(SW202,OUTPUT); //initialize servo pin 

  //for(i = 0; i <= 1; i++) {
  //  pinMode(dipPins[1],INPUT);     // set the digital pins as input
  //  digitalWrite(dipPins[i],HIGH); // set internal pullup resister on
  //}

  //Clock Setup
  RTC.begin();

  if (! RTC.isrunning()) {
    Serial.println("RTC is NOT running!");
    // Set the date and time at compile time
    RTC.adjust(DateTime(__DATE__, __TIME__));
  }
  // RTC.adjust(DateTime(__DATE__, __TIME__)); //removing "//" to adjust the time
  // The default display shows the date and time
  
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
  //byte pgm = address();

  if(digitalRead(PGM)) {
    pgm = (pgm + 1) % 3;
  }

  // Operations Mode
  if(pgm == 0) { 
    // reset program mode
    mode = 0;
    count = 0;
    firstTime = true;
    if(digitalRead(P1)) {
      switcher = (switcher + 1) % 3;
      Serial.println("Switcher");
      Serial.println(switcher);
      switchTracks(switcher);
    }

    DisplayDateTime();

    if (digitalRead(keyPin) == LOW) {
      switchTrains();
    }
  // Program Mode
  } else if(pgm == 1) { 
    if (firstTime) {
      lcd.setCursor(0,0);
      lcd.print(F("  Program Mode  "));
      lcd.setCursor(0,1);
      lcd.print(F("                "));
    }
    firstTime = false;
    locoID = getByte();
    pipe = rAddress[ locoID - 1 ];
    if(locoID > 0 && locoID < 10) {
      //Serial.println(locoID);
      success=sendByte(pipe,p_stationID);
      if (success) {
        //Serial.println("Enter Program Mode");
        enterProgramMode(locoID);
      }
    }
  // Set Time Mode  
  } else if(pgm == 2) {
    setTime();
  } else {
    mode = 0;
    count = 0;
    firstTime = true;
  }
}

/*
 * Methods
 */

//byte address(){
//  int i,j=0;
//
  //Get the switches state
//  for(i=0; i<=1; i++){
//    j = (j << 1) | digitalRead(dipPins[i]);
//  }
//  return j; // return address
//}

/*
 * Binary method to switch tracks
 */
void switchTracks (byte select) {
  switch (select) {
    case 0:
      SW201Points = switchTrack201(SW201,STRAIGHT201);
      SW202Points = switchTrack202(SW202,STRAIGHT202);
      break;
    case 1:
      SW201Points = switchTrack201(SW201,STRAIGHT201);
      SW202Points = switchTrack202(SW202,TURN202);
      break;
    case 2:
      SW201Points = switchTrack201(SW201,TURN201);
      SW202Points = switchTrack202(SW202,STRAIGHT202);
      break;
    case 3:
      SW201Points = switchTrack201(SW201,TURN201);
      SW202Points = switchTrack202(SW202,TURN202);
      break;
  }
}

/*
 * TRAIN ARRIVING (to RASPBERRY PI for ANNOUNCEMENT)
 */
void serialPiTrainArriving (byte platform) {

  if (engine.locoID > 0) {
      Serial.print("RPi:");
      Serial.print(engine.routeNum);
      Serial.print(":");
      if (strcmp(engine.routeType,"") == 0) {
        Serial.print("Empty");
      } else {
        Serial.print(engine.routeType);
      }
      Serial.print(":");
      if (strcmp(engine.routeName,"") == 0) {
        Serial.print("Empty");
      } else {
        Serial.print(engine.routeName);
      }
      Serial.print(":");
      Serial.println(platform);
  }
}

boolean switchTrains() {
  boolean success = 0;
  byte platform = DEFAULT_PLATFORM;
  uint64_t pipe; //variable to hold which reading pipe sent data
  byte locoID = 0; //used to store payload from transmit module
  
  locoID = getByte();
  pipe = rAddress[ locoID - 1 ];
  if(locoID > 0 && locoID < 10) {
    //Serial.println(locoID);
    success=sendByte(pipe,stationID);
    if (success) {
      Serial.println("Switch Mode");
      engine = getPayload();
      Serial.print("Engine Number: ");
      Serial.println(engine.locoID);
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
        platform = detectTrains(engine.routeNum);
        serialPiTrainArriving(platform);
        displaySign();
      }
    }
  }
  return success;
}

void getDestination() {

  if (strcmp(engine.routeType,"Depot via") == 0 || strcmp(engine.routeType,"KCDepot /v") == 0 || strcmp(engine.routeType,"MTDepot v/") == 0) {
    // No action for now
  } else if (engine.routeNum == 1 || engine.routeNum == 2) {
    strlcpy(engine.routeType,"To:",11);
    strlcpy(engine.routeName,"Sunrise",11);
  } else if (engine.routeNum == 3) {
    strlcpy(engine.routeName,"Sunrise",11);
  } else if (engine.routeNum == 4) {
    strlcpy(engine.routeType,"Dwtn Loop",11);
    strlcpy(engine.routeName,"Airport",11);
  } else if (engine.routeNum == 5) {
    if (strcmp(engine.routeType,"To:") == 0) {
      strlcpy(engine.routeType,"Only to...",11);
      strlcpy(engine.routeName,"Dub/Pleasn",11);
    } else if (strcmp(engine.routeType,"Local To") == 0){
      strlcpy(engine.routeType,"Short Turn",11);
      strlcpy(engine.routeName,"Pier 39",11);
    } else if (strcmp(engine.routeType,"") == 0){
      strlcpy(engine.routeName,"Market",11);
    }
  } else if (engine.routeNum == 6) {
    strlcpy(engine.routeType,"Winter",11);
    strlcpy(engine.routeName,"Wonderland",11);
  }
  
  if (strcmp(engine.routeType,"Special") == 0) {
    strlcpy(engine.routeName,"Service",11);
  } 
}

void displaySign() {
  byte train3MessageLen = *(&train3Message + 1) - train3Message;
  byte train4MessageLen = *(&train4Message + 1) - train4Message;
  byte train5MessageLen = *(&train5Message + 1) - train5Message;
  byte train6MessageLen = *(&train6Message + 1) - train6Message;
  int waitTime=2000;
  lcd.clear();

  if (engine.routeNum == 0) {
    lcd.setCursor(0,0);
    lcd.print(F(" Not In Service "));
    lcd.setCursor(0,1);
    lcd.print(F("will not stop..."));
    delay(waitTime);
  } else if (engine.routeNum == 6) {
    lcd.setCursor(0,0);
    lcd.print(F("6-Wtr Wonderland"));
    lcd.setCursor(0,1);
    lcd.print(F("won't stop here "));
    delay(waitTime);
  } else if (strcmp(engine.routeType,"")==0)  {
    if (engine.routeNum == 1 || engine.routeNum == 2 || engine.routeNum == 3) {
      displayTrainMessageHeader();
      displayTrainMessage(train3Message, train3MessageLen, waitTime);
    }
  
  
    if (engine.routeNum == 4) {
      displayTrainMessageHeader();
      displayTrainMessage(train4Message, train4MessageLen, waitTime);
    }
    
  
    if (engine.routeNum == 5) {
      displayTrainMessageHeader();
      displayTrainMessage(train5Message, train5MessageLen, waitTime);
    }

  } else {
    //displayTrainMessageHeader();
    lcd.setCursor(0,0);
    lcd.print(">>");
    lcd.setCursor(3,0);
    lcd.print(engine.routeType);
    lcd.setCursor(2,1);
    lcd.print("to:");
    lcd.setCursor(6,1);
    lcd.print(engine.routeName);
    delay(1800);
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

byte detectTrains(byte routeID) {
  byte platform = 1;
  // Cargo/Passenger Switch
  if (routeID == 3 || routeID == 5) {
      SW201Points=switchTrack201(SW201,TURN201);
      if (routeID == 3) {
        SW202Points=switchTrack202(SW202,TURN202);
        platform = 2;
      } else {
        SW202Points=switchTrack202(SW202,STRAIGHT202);
        platform = 1;
      }
  } else {
      SW201Points=switchTrack201(SW201,STRAIGHT201);
  } 
  return platform;
}

byte switchTrack201 (byte switchID, byte direction){
  Serial.println("switchTrack201");
  Serial.println(direction);
  if (SW201Points != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW201Points = direction;
  }
  return SW201Points;
}

byte switchTrack202 (byte switchID, byte direction){
  Serial.println("switchTrack202");
  Serial.println(direction);
  if (SW202Points != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW202Points = direction;
  }
  return SW202Points;
}

// Display destination of arriving train
void displayTrainMessageHeader (){
  //String platform;
  //if (SW202Points == STRAIGHT) {
  //  platform = 1;
  //} else {
  //  platform = 2;
  //}

  lcd.setCursor(2,0);
  lcd.print(engine.routeNum);
  lcd.setCursor(3,0);
  lcd.print("-");
  lcd.setCursor(4,0);
  lcd.print(engine.routeName);
  //lcd.setCursor(0,1);
  //lcd.print("arriving track: ");
  //lcd.setCursor(16,1);
  //lcd.print(platform);
  //lcd.setCursor(0,2);
  //lcd.print("                    ");
}

void displayTrainMessage (char Message[][17], byte n, int wait) {
  lcd.setCursor(0,1);
  lcd.print("   Service to...    ");
  delay(1000);
  for (int i = 0; i< n; i++) {
    lcd.setCursor(0,1);
    lcd.print(Message[i]);
    delay(wait);
  }
}

void enterProgramMode (byte locoID) {
  byte routeTypesLen = (*(&routeTypes + 1) - routeTypes) -1;
  byte routeNamesLen = (*(&routeNames + 1) - routeNames) -1;
  byte maxEl[3] ={MAX_ROUTES,routeTypesLen,routeNamesLen};  
  
  boolean buttonState1 = digitalRead(P2);
  boolean buttonState2 = digitalRead(P3);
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
        lcd.clear();
        lcd.setCursor(0,2);
        lcd.print("                   "); 
        lastDebounceTime = millis(); //set the current time
      }
      if(buttonState1) {
        count = 0;
        lcd.clear();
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
    lcd.print(F("Set Line Number "));
    lcd.setCursor(0,1);
    lcd.print(F("Line : "));
    lcd.setCursor(8,1);
    lcd.print(route);
  } else if (mode == 1) {
    strlcpy(rType,routeTypes[count],11); 
    lcd.setCursor(0,0);
    lcd.print(F("Set Route Type  "));
    lcd.setCursor(0,1);
    lcd.print(rType);       
  } else if (mode == 2) {
    strlcpy(rName,routeNames[count],11);
    lcd.setCursor(0,0);
    lcd.print(F("Set Route Name  "));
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

/*
 * Time Methods
 */
void setTime () {
  boolean buttonState1 = digitalRead(P1);

  if((millis() - lastDebounceTime) > debounceDelay) {
    if(buttonState1) {
      menu++;
    }
    if (menu==0) {
      DisplayDateTime(); // void DisplayDateTime
    }
    if (menu==1) {
      DisplaySetHour();
    }
    if (menu==2){
      DisplaySetMinute();
    }
    if (menu==3){
      DisplaySetYear();
    }
    if (menu==4){
      DisplaySetMonth();
    }
    if (menu==5){
      DisplaySetDay();
    }
    if (menu==6){
      StoreAgg(); 
      delay(500);
      menu=0;
    }
    lastDebounceTime = millis(); //set the current time
  }
}

void DisplayDateTime ()
{
// We show the current date and time
  DateTime now = RTC.now();
  lcd.setCursor(0, 0);
  lcd.print(" HK/KC ZOO STN  ");
 
  lcd.setCursor(0,1);
  int mon = now.month() - 1;
  lcd.print(months[mon]);
  lcd.print("-");
  if (now.day() < 10) {
    lcd.print("0");
  }
  lcd.print(now.day(), DEC);
  lcd.print("  ");
  lcd.print(now.hour(), DEC);
  lcd.print(":");
  if (now.minute()<=9)
  {
    lcd.print("0");
  }
  lcd.print(now.minute(), DEC);
  lcd.print(":");
  if (now.second()<=9)
  {
    lcd.print("0");
  }
  lcd.print(now.second(), DEC);
  if (now.hour() <= 9) {
    lcd.setCursor(15,1);
    lcd.print(" ");
  }
}

void DisplaySetHour(){
// time setting
  boolean buttonState2 = digitalRead(P2);
  boolean buttonState3 = digitalRead(P3);
  lcd.clear();
  if((millis() - lastDebounceTime) > debounceDelay) {
    DateTime now = RTC.now();
    if(buttonState2){
      if(hourupg==23){
        hourupg=0;
      } else {
        hourupg=hourupg+1;
      }
      lastDebounceTime = millis(); //set the current time
    }
    if(buttonState3){
      if(hourupg==0) {
        hourupg=23;
      } else {
        hourupg=hourupg-1;
      }
      lastDebounceTime = millis(); //set the current time
    }
  }
  lcd.setCursor(0,0);
  lcd.print("Set time:");
  lcd.setCursor(0,1);
  lcd.print(hourupg,DEC);
  delay(200);
}

void DisplaySetMinute(){
// Setting the minutes
  boolean buttonState2 = digitalRead(P2);
  boolean buttonState3 = digitalRead(P3);
  lcd.clear();
  if((millis() - lastDebounceTime) > debounceDelay) {
    if(buttonState2){
      if (minupg==59){
        minupg=0;
      } else {
        minupg=minupg+1;
      }
      lastDebounceTime = millis(); //set the current time
    }
     if(buttonState3){
      if (minupg==0){
        minupg=59;
      } else {
        minupg=minupg-1;
      }
      lastDebounceTime = millis(); //set the current time
    }
  }
  lcd.setCursor(0,0);
  lcd.print("Set Minutes:");
  lcd.setCursor(0,1);
  lcd.print(minupg,DEC);
  delay(200);
}
  
void DisplaySetYear()
{
// setting the year
  boolean buttonState2 = digitalRead(P2);
  boolean buttonState3 = digitalRead(P3);
  lcd.clear();
  if((millis() - lastDebounceTime) > debounceDelay) {
    if(digitalRead(P2)==HIGH){    
      yearupg=yearupg+1;
      lastDebounceTime = millis(); //set the current time
    }
     if(digitalRead(P3)==HIGH){
      yearupg=yearupg-1;
      lastDebounceTime = millis(); //set the current time
    }
  }
  lcd.setCursor(0,0);
  lcd.print("Set Year:");
  lcd.setCursor(0,1);
  lcd.print(yearupg,DEC);
  delay(200);
}

void DisplaySetMonth()
{
// Setting the month
  boolean buttonState2 = digitalRead(P2);
  boolean buttonState3 = digitalRead(P3);
  lcd.clear();
  if((millis() - lastDebounceTime) > debounceDelay) {
    if(buttonState2){
      if (monthupg==12){
        monthupg=1;
      } else {
        monthupg=monthupg+1;
      }
      lastDebounceTime = millis(); //set the current time
    }
     if(buttonState3){
      if (monthupg==1){
        monthupg=12;
      } else {
        monthupg=monthupg-1;
      }
      lastDebounceTime = millis(); //set the current time
    }
  }
  lcd.setCursor(0,0);
  lcd.print("Set Month:");
  lcd.setCursor(0,1);
  lcd.print(monthupg,DEC);
  delay(200);
}

void DisplaySetDay()
{
// Setting the day
  boolean buttonState2 = digitalRead(P2);
  boolean buttonState3 = digitalRead(P3);
  lcd.clear();
  if((millis() - lastDebounceTime) > debounceDelay) {
    if(buttonState2){
      if (dayupg==31){
        dayupg=1;
      } else {
        dayupg=dayupg+1;
      }
      lastDebounceTime = millis(); //set the current time
    }
     if(buttonState3){
      if (dayupg==1){
        dayupg=31;
      } else {
        dayupg=dayupg-1;
      }
      lastDebounceTime = millis(); //set the current time
    }
  }
  lcd.setCursor(0,0);
  lcd.print("Set Day:");
  lcd.setCursor(0,1);
  lcd.print(dayupg,DEC);
  delay(200);
}

void StoreAgg()
{
// Variable saving
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("SAVING IN");
  lcd.setCursor(0,1);
  lcd.print("PROGRESS");
  RTC.adjust(DateTime(yearupg,monthupg,dayupg,hourupg,minupg,0));
  delay(200);
  lcd.clear();
}
