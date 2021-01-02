 
 /*************************************************
 * Lego Switch RF module for track control
 * 
 * NRF24L01 2.4GHz Wireless XCVR Module
 * 48    - CE
 * 53   - CS(N)
 * 51   - MOSI
 * 50   - MISO
 * 52   - SCK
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

Servo servo;


//Variables and Definitions
const int pinCE = 48; //This pin is used to set the nRF24 to standby (0) or active mode (1)
const int pinCSN = 53; //This pin is used to tell the nRF24 whether the SPI communication is a command or message to send out
RF24 radio(pinCE, pinCSN); // Declare object from nRF24 library (Create your wireless SPI)
//LiquidCrystal_I2C lcd(0x27,20,4); // Display  I2C 20 x 4
LiquidCrystal_I2C lcd(0x3F,16,2); // Display  I2C 16 x 2
//LiquidCrystal_I2C lcd(0x27,16,2); // Display  I2C 16 x 2
RTC_DS1307 RTC;


//Create up to 6 pipe addresses P0 - P5;  the "LL" is for LongLong type
const uint64_t rAddress[] = {0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL };

// Mega interrupt pins 2,3,18,19,20,21
//const byte interruptPin = 2;

const byte keyPin = 22; //the number of the key pin
const byte keyPin2 = 23;
byte stationID = 3; //3 = Market Station
byte p_stationID = 253; //Market Program Station ID
byte doubleCheck = 0;
const byte MAX_ROUTES = 6; //Maximum number of lines

// Cargo/Passenger Track Switch variables - RT Switch
byte SW301 = 26;
byte SW302 = 27;
const byte STRAIGHT = 25;
const byte TURN = 105;
byte SW301Points;
byte SW302Points;
const byte STRAIGHT_302 = 105;
const byte TURN_302 = 25;

// Push Buttons
byte dipPins[] = {30,31};
const byte PGM1 = 30;
const byte PGM2 = 31;

// Push Buttons  
const byte P4 = 32;
const byte P3 = 33;     
const byte P2 = 34;
const byte P1 = 35; 

// RTC variables
int hourupg;
int minupg;
int yearupg = 2000;
int monthupg;
int dayupg;
int menu =0;

// Debounce button variables
long lastDebounceTime = 0;  // the last time the output pin was toggled
long debounceDelay = 200;    // the debounce time; increase if the output flickers
boolean firstTime = true;

//Train Functions
volatile bool trainDetected = false; 
boolean trainMessage = false;

//Timer variables
unsigned long time_1 = 0;
unsigned long time_2 = 0;
int DISPLAY_TIME = 1300;

// Station Display Strings
char routeTypes[][11] = {"","Connector","Limited","Short Turn","Only to...","To","Via","Special","Express","On Detour","Dwtn Loop","Winter","Depot via","KCDepot v/","MKDepot v/"};
char routeNames[][11] = {"","Service","Downtown","Tri-Cities","Market","Sunrise","Pier 39","Hong Kong","Kelvin Cty","KC Zoo","Dub/Pleasn","RT Airport","Lego City","Wonderland","North Pole"};
char train1Message[][21] = {"    Pier 39     ",
                            "   RT Airport   ",
                            "    Lego Cty    ",
                            "    Sunrise     "};

char train2Message[][21] = {"Express Service ",
                            "  To Sunrise    "};
                           
char train5Message[][21] = {"   RT Airport   ",
                            "    KC Zoo      "};

char months[][4] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
                             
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

  lcd.init();                   // Initialize LCD display
  lcd.backlight();
  lcd.clear();                  // Clears the LCD display
  SPI.begin();                  // SPI communication initialization

  pinMode(keyPin,INPUT);//initialize the key pin as input (IR Sensor)
  pinMode(P2,INPUT);
  pinMode(P3,INPUT);
  pinMode(SW301,OUTPUT); //initialize servo pin 
  pinMode(SW302,OUTPUT);

  for(i = 0; i <= 1; i++) {
    pinMode(dipPins[1],INPUT);     // set the digital pins as input
    digitalWrite(dipPins[i],HIGH); // set internal pullup resister on
  }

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

  radio.setPALevel(RF24_PA_LOW);  // "short range setting" - increase if you want more range AND have a good power supply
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
  byte pgm = address();

  // Operations Mode
  if(pgm == 0) { 
    // reset program mode
    mode = 0;
    count = 0;
    firstTime = true;
    if(digitalRead(P1)) {
      if (SW301Points == TURN) {
        SW301Points = switchTrack(SW301,STRAIGHT);
      } else {
        SW301Points = switchTrack(SW301,TURN);
      }  
    }

    if(digitalRead(P2)) {
      if (SW302Points == TURN_302) {
        SW302Points = switchTrack302(SW302,STRAIGHT_302);
      } else {
        SW302Points = switchTrack302(SW302,TURN_302);
      }  
    }

    DisplayDateTime();

    if (digitalRead(keyPin) == LOW) {
      switchTrains();
    }

    if (digitalRead(keyPin2) == LOW) {
      switchTrains2();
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

byte address(){
  int i,j=0;

  //Get the switches state
  for(i=0; i<=1; i++){
    j = (j << 1) | digitalRead(dipPins[i]);
  }
  return j; // return address
}

boolean switchTrains() {
  boolean success = 0;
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
        detectTrains(engine.routeNum);
        //displaySign();
      }
    }
  }
  return success;
}

boolean switchTrains2() {
  boolean success = 0;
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
        detectTrains2(engine.routeNum);
        displaySign();
      }
    }
  }
  return success;
}

void getDestination() {

  if (strcmp(engine.routeType,"MKDepot v/") == 0) {
    engine.routeNum = 0;
  } else if (engine.routeNum == 1) {
    strlcpy(engine.routeName,"Sunrise",11);
  } else if (engine.routeNum == 2) {
    strlcpy(engine.routeType,"Express",11);
    strlcpy(engine.routeName,"Sunrise",11);
  } else if (engine.routeNum == 3) {
    strlcpy(engine.routeName,"KC Zoo",11);
  } else if (engine.routeNum == 4) {
    strlcpy(engine.routeType,"Dwtn Loop",11);
    strlcpy(engine.routeName,"Lego City",11);
  } else if (engine.routeNum == 5) {
    if (strcmp(engine.routeType,"Express") == 0) {
      strlcpy(engine.routeType,"Express",11);
    }
    strlcpy(engine.routeName,"KC Zoo",11);
  } else if (engine.routeNum == 6) {
    strlcpy(engine.routeType,"Winter",11);
    strlcpy(engine.routeName,"Wonderland",11);
  }
  
  if (strcmp(engine.routeType,"Special") == 0) {
    strlcpy(engine.routeName,"Service",11);
  } 
}

void displaySign() {
  byte train1MessageLen = *(&train1Message + 1) - train1Message;
  byte train2MessageLen = *(&train2Message + 1) - train2Message;
  byte train5MessageLen = *(&train5Message + 1) - train5Message;
  int waitTime=1500;
  lcd.clear();

  time_1 = millis();
  if (engine.routeNum == 0) {
    while (millis() < time_1 + waitTime) {
      lcd.setCursor(0,0);
      lcd.print(F(" Not In Service "));
      lcd.setCursor(0,1);
      lcd.print(F("will not stop..."));
    }
  } else  if (engine.routeNum == 6) {
    while (millis() < time_1 + waitTime) {
      lcd.setCursor(0,0);
      lcd.print(F("6-Wtr Wonderland"));
      lcd.setCursor(0,1);
      lcd.print(F("won't stop here "));
    }
  } else if (strcmp(engine.routeType,"")==0)  {
    if (engine.routeNum == 1) {
      displayTrainMessageHeader();
      displayTrainMessage(train1Message, train1MessageLen, waitTime);
    }
  
  
    if (engine.routeNum == 2) {
      displayTrainMessageHeader();
      displayTrainMessage(train2Message, train2MessageLen, waitTime);
    }
    
  
    if (engine.routeNum == 5) {
      displayTrainMessageHeader();
      displayTrainMessage(train5Message, train5MessageLen, waitTime);
    }
  } else {
    displayTrainMessageHeader();
    time_2 = millis();
    lcd.clear();
    while (millis() < time_2 + DISPLAY_TIME) {
      lcd.setCursor(0,0);
      lcd.print(">> ");
      lcd.setCursor(3,0);
      lcd.print(engine.routeType);
      lcd.setCursor(1,1);
      lcd.print("to:");
      lcd.setCursor(4,1);
      lcd.print(engine.routeName);
      //delay(DISPLAY_TIME);
    }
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

void detectTrains(byte routeID) {
  // Cargo/Passenger Switch
 
  if (routeID == 1 || routeID == 2 || routeID == 5) {
    SW301Points=switchTrack(SW301,STRAIGHT);
  } else if (routeID == 0 && engine.locoID == 5) {
    SW301Points=switchTrack(SW301,STRAIGHT);
  } else {
    SW301Points=switchTrack(SW301,TURN);
  } 
}

void detectTrains2(byte routeID) {
  if (strcmp(engine.routeType,"Express")==0)  {
    SW302Points=switchTrack302(SW302,STRAIGHT_302);
  } else if (routeID == 1 || routeID == 5) {
    SW302Points=switchTrack302(SW302,TURN_302);
  } else if (routeID == 0 && engine.locoID == 5) {
    SW302Points=switchTrack302(SW302,STRAIGHT_302);
  } else if (routeID == 2) {
    SW302Points=switchTrack302(SW302,STRAIGHT_302);
  } else {
    SW302Points=switchTrack302(SW302,TURN_302);
  }
}

byte switchTrack (byte switchID, byte direction){
  //Serial.println("switchTrack");
  //Serial.println(direction);
  if (SW301Points != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW301Points = direction;
  }
  return SW301Points;
}


byte switchTrack302 (byte switchID, byte direction){
  //Serial.println("switchTrack");
  //Serial.println(direction);
  if (SW302Points != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW302Points = direction;
  }
  return SW302Points;
}

// Display destination of arriving train
void displayTrainMessageHeader (){
  //String platform;
  //if (SW301Points == STRAIGHT) {
  //  platform = 1;
  //} else {
  //  platform = 2;
  //}

  time_2 = millis();
  while(millis() < time_2 + DISPLAY_TIME) {
    lcd.setCursor(2,0);
    lcd.print(engine.routeNum);
    lcd.setCursor(3,0);
    lcd.print("-");
    lcd.setCursor(4,0);
    lcd.print(engine.routeName);
  }
  //lcd.setCursor(0,1);
  //lcd.print("arriving track: ");
  //lcd.setCursor(16,1);
  //lcd.print(platform);
  //lcd.setCursor(0,2);
  //lcd.print("                    ");
}

void displayTrainMessage (char Message[][21], byte n, int wait) {
  time_1 = millis();
  while(millis() < time_1 + wait) {
    lcd.setCursor(0,1);
    lcd.print("   Service to...    ");
  }
  //delay(1000);
  for (int i = 0; i< n; i++) {
    time_2 = millis();
    while(millis() < time_2 + wait) {
      lcd.setCursor(0,1);
      lcd.print(Message[i]);
      //delay(wait);
    }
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
  lcd.print(" MARKET STATION ");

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
