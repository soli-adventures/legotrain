 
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

// Define Slave I2C Address
#define DEFAULT_PLATFORM 4
#define MAX_PLATFORM 5

Servo servo;

//Variables and Definitions
const int pinCE = 48; //This pin is used to set the nRF24 to standby (0) or active mode (1)
const int pinCSN = 53; //This pin is used to tell the nRF24 whether the SPI communication is a command or message to send out
RF24 radio(pinCE, pinCSN); // Declare object from nRF24 library (Create your wireless SPI)
LiquidCrystal_I2C lcd(0x27,20,4); // Display  I2C 20 x 4
//LiquidCrystal_I2C lcd(0x3F,16,2); // Display  I2C 16 x 2
RTC_DS1307 RTC;


//Create up to 6 pipe addresses P0 - P5;  the "LL" is for LongLong type
const uint64_t rAddress[] = {0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL };

// Station Variables
byte stationID = 55; //1 = Sunrise Station
byte p_stationID = 251; //Sunrise Program Station ID
const byte MAX_ROUTES = 6; //Maximum number of lines

// Sunrise Switches
const byte SW55A = 47;
const byte SW55B = 46;
const byte SW55C = 45;
const byte SW55D = 44;

// Platform Sensor
const byte detect_platform1 = 36;
const byte detect_platform2 = 37;
const byte detect_platform3 = 38;

// Switch Angles
const byte STRAIGHT55A = 25;
const byte TURN55A = 105;
const byte STRAIGHT55B = 105;
const byte TURN55B = 25;
const byte STRAIGHT55C = 105;
const byte TURN55C = 25;
const byte STRAIGHT55D = 105;
const byte TURN55D = 25;

// DIP Switches
byte dipPins[] = {26,25};
const byte PGM1 = 26;
const byte PGM2 = 25;

// Switch Point Values
byte SW55APoints;
byte SW55BPoints;
byte SW55CPoints;
byte SW55DPoints;

// Push Buttons
const byte P0 = 31;
const byte P1 = 30;
const byte P2 = 29;
const byte P3 = 28;
const byte P4 = 27;

// IR Sensor
const byte IRSensor = 23;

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


//Timer variables
unsigned long time_1 = 0;
unsigned long time_2 = 0;
unsigned long time_3 = 0;
int DISPLAY_TIME_1500 = 1500;
int DISPLAY_TIME_1800 = 1800;
int DISPLAY_TIME_2000 = 2000;
int DISPLAY_TIME_5000 = 5000;

//State Variables
int low1 = 0;
int low2 = 0;
int low3 = 0;
int STATE_WAIT_MAX = 300;

boolean at_platform1 = false;
boolean at_platform2 = false;
boolean at_platform3 = false;

boolean clear_display = true;
boolean display_platform = false;

boolean platformStatus[] = {1,1,1,1,1};
byte rn1PlatformPref[] = {3,2,3,4,5};
byte rn2PlatformPref[] = {2,3,1,4,5};
byte rn3PlatformPref[] = {1,2,3,4,5};
byte rn4PlatformPref[] = {3,2,1,4,5};
byte rn5PlatformPref[] = {2,1,2,4,5};
byte rn6PlatformPref[] = {3,1,2,4,5};

// Destination Sign Options
// Station Display Strings
char routeTypes[][11] = {"","Connector","Limited","Short Turn","Only to...","To","Via","Special","Express","On Detour","Dwtn Loop","Depot via","KCDepot v/","MKDepot v/","SUDepot v/"};
char routeNames[][11] = {"","Service","Downtown","Tri-Cities","Market","Sunrise","Pier 39","Hong Kong","Kelvin Cty","KC Zoo","Dub/Pleasn","Airport","Lego City","RT Airport"};

char train1Message[][21] = {" Race Track Airport ",
                            "  Pier 39 & Market  "};

char train2Message[][21] = {"  Market (EXPRESS)  "};

char train3Message[][21] = {" Race Track Airport ",
                            "  KC Zoo/Hong Kong  "};

char train4Message[][21] = {"  Downtown Loop:    ",
                            " Race Track Airport ",
                            "     Lego City      ",
                            "then back to Sunrise"};

char train6Message[][21] = {" Winter Wonderland  ",
                            "    North Pole      ",
                            " Airport/Lego City  ",
                            "then back to Sunrise"};
                                                         
byte count = 0;
byte mode = 0;

struct SIGN_t {
  byte locoID;
  byte stationID;
  byte routeNum;
  char routeType[11];
  char routeName[11];
}; SIGN_t engine;

SIGN_t platform1;
SIGN_t platform2;
SIGN_t platform3;

void setup() {
  byte i;
  Serial.begin(9600);
  Serial.println("Switch Station Module");

  lcd.init();                   // Initialize LCD display
  lcd.backlight();
  lcd.clear();                  // Clears the LCD display
  SPI.begin();                  // SPI communication initialization

  pinMode(IRSensor,INPUT);//initialize the key pin as input (IR Sensor)
  pinMode(detect_platform1,INPUT);
  pinMode(detect_platform2,INPUT);
  pinMode(detect_platform3,INPUT);

  pinMode(P0,INPUT);
  pinMode(P1,INPUT);
  pinMode(P2,INPUT);
  pinMode(P3,INPUT);
  pinMode(P4,INPUT);
  pinMode(PGM1,INPUT);
  pinMode(PGM2,INPUT);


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
  boolean action;
  uint64_t pipe;

  byte locoID;
  byte platform;
  
  byte pgm = address();

  // Operations Mode
  if(pgm == 0) { 
    // reset program mode
    mode = 0;
    count = 0;
    firstTime = true;

    if(digitalRead(P0)) {
      switchPlatform(1);
    }

    if(digitalRead(P1)) {
      switchPlatform(2);
    }
  
    if(digitalRead(P2)) {
      switchPlatform(3);  
    }
  
    if(digitalRead(P3)) {
      switchPlatform(4); 
    }
  
    if(digitalRead(P4)) {
      switchPlatform(5); 
    }

    if (digitalRead(IRSensor) == LOW) {
      platform = switchTrains();
      if (engine.stationID == stationID && engine.locoID > 0) {
        serialPiTrainArriving(platform);
        populatePlatform(platform);
        displaySign(platform);
        clear_display = true;
        display_platform = true;
      }
    } else {
      engine.locoID = 0;
    }

    if (digitalRead(detect_platform1) == LOW) {
      //Serial.println("On Track 1");
      at_platform1 = true;
      platformStatus[0] = 0;
      low1 = 0;
    } else {
      low1++;
      at_platform1 = false;
      platformStatus[0] = 1;
      if (low1 > STATE_WAIT_MAX) {
        if (display_platform == false) {
          platform1.locoID = 0;
        }
      }
    }

    if (digitalRead(detect_platform2) == LOW) {
      //Serial.println("On Track 2");
      at_platform2 = true;
      platformStatus[1] = 0;
      low2 = 0;
    } else {
      low2++;
      at_platform2 = false;
      platformStatus[1] = 1;
      if (low2 > STATE_WAIT_MAX) {
        if (display_platform == false) {
          platform2.locoID = 0;
        }
      }
    }

    if (digitalRead(detect_platform3) == LOW) {
      //Serial.println("On Track 3");
      at_platform3 = true;
      platformStatus[2] = 0;
      low3 = 0;
    } else {
      low3++;
      at_platform3 = false;
      platformStatus[2] = 1;
      if (low3 > STATE_WAIT_MAX) {
        if (display_platform == false) {
          platform3.locoID = 0;
        }
      }
    }
    
    if ((at_platform1 == true && platform1.locoID > 0) || (at_platform2 == true && platform2.locoID > 0) || (at_platform3 == true && platform3.locoID > 0)) {
      //Serial.println("Display Platform");
      if (clear_display) {
        lcd.clear();
      }
      displayPlatform();
      clear_display = false;
      display_platform = false;
    } else {
      clear_display = true;
      DisplayDateTime();
    }

  // Program Mode
  } else if(pgm == 1) { 
    if (firstTime) {
      lcd.setCursor(0,0);
      lcd.print(F("   Program Mode     "));
      lcd.setCursor(0,1);
      lcd.print(F("                    "));
      lcd.setCursor(0,2);
      lcd.print(F("                    "));
      lcd.setCursor(0,3);
      lcd.print(F("                    "));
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
 * FIND ADDRESS
 */
byte address(){
  int i,j=0;

  //Get the switches state
  for(i=0; i<=1; i++){
    j = (j << 1) | digitalRead(dipPins[i]);
  }
  return j; // return address
}



/*
 * SWITCH TRAINS
 */
byte switchTrains() {
  boolean success;
  byte platform;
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
        platform = whichPlatform(engine.routeNum);
        if (platform > 0 && platform <= MAX_PLATFORM) {
          switchPlatform(platform);
        } else {
          platform = defaultPlatform(engine.routeNum);
        }
      }
    }
  } else {
    //platform = DEFAULT_PLATFORM;
    //switchPlatform(platform);
  }
  return platform;
}

/*
 * CHECK PLATFORM
 */
boolean checkPlatform(byte platform) {
  int index;
  boolean free = 0;
  index = platform - 1;
  free = platformStatus[index];
  //Serial.print("DEBUG: Platform ");
  //Serial.print(platform);
  //Serial.print("   ");
  //Serial.print(platformStatus[index]);
  
  return free;
}

/*
 * WHICH PLATFORM
 */
byte whichPlatform(byte routeNum) {
  boolean free = 0;
  if (routeNum == 1) {
   for (int i=0; i < MAX_PLATFORM; i ++) {
    free = checkPlatform(rn1PlatformPref[i]);
    if (free) {
      return (rn1PlatformPref[i]);
    } else {
      return 0;
    }
   } 
  } else if (routeNum == 2) {
   for (int i=0; i < MAX_PLATFORM; i ++) {
    free = checkPlatform(rn2PlatformPref[i]);
    if (free) {
      return (rn2PlatformPref[i]);
    } else {
      return 0;
    }
   } 
  } else if (routeNum == 3) {
   for (int i=0; i < MAX_PLATFORM; i ++) {
    free = checkPlatform(rn3PlatformPref[i]);
    if (free) {
      return (rn3PlatformPref[i]);
    } else {
      return 0;
    }
   } 
  } else if (routeNum == 4) {
   for (int i=0; i < MAX_PLATFORM; i ++) {
    free = checkPlatform(rn4PlatformPref[i]);
    if (free) {
      return (rn4PlatformPref[i]);
    } else {
      return 0;
    }
   } 
  } else if (routeNum == 5) {
   for (int i=0; i < MAX_PLATFORM; i ++) {
    free = checkPlatform(rn5PlatformPref[i]);
    if (free) {
      return (rn5PlatformPref[i]);
    } else {
      return 0;
    }
   } 
  } else if (routeNum == 6) {
   for (int i=0; i < MAX_PLATFORM; i ++) {
    free = checkPlatform(rn6PlatformPref[i]);
    if (free) {
      return (rn6PlatformPref[i]);
    } else {
      return 0;
    }
   } 
  } else if (routeNum == 0) {
    return 4;
  } else if (strcmp(engine.routeType,"SUDepot v/") == 0) {
    return 5;
  }
}

/*
 * DEFAULT PLATFORM
 */
byte defaultPlatform(byte routeID) {
  byte platform;
  
  if (routeID == 0) {
    platform = 4;
    switchPlatform(platform);
  } 
  if (strcmp(engine.routeType,"SUDepot /v") == 0) {
    platform = 5;
    switchPlatform(platform);
  }

  if (routeID == 1 || routeID == 2) {
    platform = 2;
    switchPlatform(platform);
  } else if (routeID == 3 || routeID == 5) {
    platform = 1;
    switchPlatform(platform);
  } else if (routeID == 4 || routeID == 6) {
    platform = 3;
    switchPlatform(platform);
  } else {
    platform = 4;
    switchPlatform(platform);
  }
  return platform;
}

/*
 * POPLUATE PLATFORM
 */
void populatePlatform(byte platform) {
  switch (platform) {
    case 1:
      //Serial.println("Populating Platform 1 Struct");
      platform1.locoID=engine.locoID;
      platform1.routeNum=engine.routeNum;
      strcpy(platform1.routeType,engine.routeType);
      strcpy(platform1.routeName,engine.routeName);
      break;
    case 2:
      //Serial.println("Populating Platform 2 Struct");
      platform2.locoID=engine.locoID;
      platform2.routeNum=engine.routeNum;
      strcpy(platform2.routeType,engine.routeType);
      strcpy(platform2.routeName,engine.routeName);
      break;
    case 3:
      //Serial.println("Populating Platform 3 Struct");
      platform3.locoID=engine.locoID;
      platform3.routeNum=engine.routeNum;
      strcpy(platform3.routeType,engine.routeType);
      strcpy(platform3.routeName,engine.routeName);
      break;
  }
}

/*
 * SWITCH PLATFORM
 */
void switchPlatform(byte platform) {
  switch (platform) {
    case 1:
      Serial.println("Switch to Platform 1");
      SW55APoints = switchTrack55A(SW55A,STRAIGHT55A);
      SW55BPoints = switchTrack55B(SW55B,TURN55B);
      SW55CPoints = switchTrack55C(SW55C,TURN55C);
      break;
    case 2:
      Serial.println("Switch to Platform 2");
      SW55APoints = switchTrack55A(SW55A,STRAIGHT55A);
      SW55BPoints = switchTrack55B(SW55B,TURN55B);
      SW55CPoints = switchTrack55C(SW55C,STRAIGHT55C);
      break;
    case 3:
      Serial.println("Switch to Platform 3");
      SW55APoints = switchTrack55A(SW55A,STRAIGHT55A);
      SW55BPoints = switchTrack55B(SW55B,STRAIGHT55B);
      break;
    case 4:
      Serial.println("Switch to Platform 4");
      SW55APoints = switchTrack55A(SW55A,TURN55A);
      SW55DPoints = switchTrack55D(SW55D,TURN55D);
      break;
    case 5:
      Serial.println("Switch to Platform 5");
      SW55APoints = switchTrack55A(SW55A,TURN55A);
      SW55DPoints = switchTrack55D(SW55D,STRAIGHT55D);
      break;
    default:
      Serial.println("Switch to Platform 4 - Default");
      SW55APoints = switchTrack55A(SW55A,TURN55A);
      SW55DPoints = switchTrack55C(SW55D,TURN55D);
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


/*
 * SWITCH TRACK 55A
 */
byte switchTrack55A (byte switchID, byte direction){
  Serial.println("switchTrack55A");
  Serial.println(direction);
  if (SW55APoints != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW55APoints = direction;
  }
  return SW55APoints;
}

/*
 * SWITCH TRACK 55B
 */
byte switchTrack55B (byte switchID, byte direction){
  Serial.println("switchTrack55B");
  Serial.println(direction);
  if (SW55BPoints != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW55BPoints = direction;
  }
  return SW55BPoints;
}

/*
 * SWITCH TRACK 55C
 */
byte switchTrack55C (byte switchID, byte direction){
  Serial.println("switchTrack55C");
  Serial.println(direction);
  if (SW55CPoints != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW55CPoints = direction;
  }
  return SW55CPoints;
}

/*
 * SWITCH TRACK 55D
 */
byte switchTrack55D (byte switchID, byte direction){
  Serial.println("switchTrack55D");
  Serial.println(direction);
  if (SW55DPoints != direction) {
    servo.attach(switchID);
    servo.write(direction);
    delay(400);
    servo.write(direction - 3);
    delay(50);
    servo.detach();
    SW55DPoints = direction;
  }
  return SW55DPoints;
}

/*
 * DISPLAY PLATFORMS
 */
void displayPlatform() {
  lcd.setCursor(0,0);
  displayHeader();

  lcd.setCursor(0,1);
  lcd.print("P1:");
  if (at_platform1 && platform1.routeNum > 0 && platform1.locoID > 0) {
    printDisplayLine(platform1);
    lcd.setCursor(17,1);
    printLineCodes(platform1);
  } else if (at_platform1 && platform1.routeNum == 0 && platform1.locoID > 0) {
    lcd.print("Not In Service   ");
  } else if (at_platform1) {
    lcd.print("KCE Train        ");
  } else {
    lcd.print("                 ");
  }

  lcd.setCursor(0,2);
  lcd.print("P2:");
  if (at_platform2 && platform2.routeNum > 0 && platform2.locoID > 0) {
    printDisplayLine(platform2);
    lcd.setCursor(17,2);
    printLineCodes(platform2);
  } else if (at_platform2 && platform2.routeNum == 0 && platform2.locoID > 0) {
    lcd.print("Not In Service   ");
  } else if (at_platform2) {
    lcd.print("KCE Train        ");
  } else {
    lcd.print("                 ");
  }

  lcd.setCursor(0,3);
  lcd.print("P3:");
  if (at_platform3 && platform3.routeNum > 0 && platform3.locoID > 0) {
    printDisplayLine(platform3);
    lcd.setCursor(17,3);
    printLineCodes(platform3);
  } else if (at_platform3 && platform3.routeNum == 0 && platform3.locoID > 0) {
    lcd.print("Not In Service   ");
  } else if (at_platform3) {
    lcd.print("KCE Train        ");
  } else {
    lcd.print("                 ");
  }
}

/*
 * DISPLAY HEADER
 */
void displayHeader() {
  DateTime now = RTC.now();
  lcd.print(" SUNRISE STN  ");
  lcd.print(now.hour(), DEC);
  lcd.print(":");
  if (now.minute()<=9){
    lcd.print("0");
  }
  lcd.print(now.minute(), DEC);
}

/*
 * PRINT DISPLAY LINE
 */
void printDisplayLine (struct SIGN_t platform) {
  String routeName = platform.routeName;
  int nameLen = routeName.length();
  byte filler = 12 - nameLen;
  if(strcmp(platform.routeType,"Dwtn Loop") == 0) {
    lcd.print(platform.routeNum);
    lcd.print("-");
             //678901234567
    lcd.print("Dwtn Loop   ");
  } else if (strcmp(platform.routeType,"Winter") == 0 && strcmp(platform.routeName,"Wonderland") == 0) {
    lcd.print(platform.routeNum);
    lcd.print("-");
             //678901234567890
    lcd.print("Wintr Wonderlnd");
  } else {
    lcd.print(platform.routeNum);
    lcd.print("-");
    lcd.print(platform.routeName);
    for (byte i; i >= filler; i++) {
      lcd.print(" ");
    }
  }
}

/*
 * PRINT LINE CODES
 */
void printLineCodes (struct SIGN_t platform) {
  if (strcmp(platform.routeType,"Express") == 0 || strcmp(platform.routeType,"Express To:") == 0) {
    lcd.print("EXP");
  } else if (strcmp(platform.routeType,"Express") == 0) {
    lcd.print(" ST");
  } else if (strcmp(platform.routeType,"Only to...") == 0 || strcmp(platform.routeType,"To:") == 0 || strcmp(platform.routeType,"To") == 0) {
    lcd.print(" SR");
  } else if (strcmp(platform.routeType,"Limited") == 0) {
    lcd.print("LTD");
  } else if (strcmp(platform.routeType,"Special") == 0) {
    lcd.print("SPC");
  } else if (strcmp(platform.routeType,"Winter") == 0) {
    //lcd.print("");
  } else {
    lcd.print("LOC");
  }
}

/*
 * POPULATE DESTINATION SIGN
 */
void getDestination() {
  if (strcmp(engine.routeType,"Depot via") == 0) {
     // No action for now
  } else if (strcmp(engine.routeType,"KCDepot v/") == 0) {
      strcmp(engine.routeName,"RT Airport");
  } else if (strcmp(engine.routeType,"MKDepot v/") == 0) {
      strcmp(engine.routeName,"Market");
  } else if (engine.routeNum == 1) {
    if (strcmp(engine.routeType,"Short Turn") == 0) {
      strlcpy(engine.routeName,"Pier 39",11);
    } else if (strcmp(engine.routeType,"Only to...") == 0 || strcmp(engine.routeType,"To:") == 0) {
      strlcpy(engine.routeType,"Only to...",11);
      strlcpy(engine.routeName,"RT Airport",11);
    } else if (strcmp(engine.routeType,"Local To") == 0 && strcmp(engine.routeName,"Sunrise") == 0) {
      strlcpy(engine.routeType,"Short Turn",11);
      strlcpy(engine.routeName,"Pier 39",11);
    } else {
      strlcpy(engine.routeName,"Market",11);
    }
  } else if (engine.routeNum == 2) {
    if (strcmp(engine.routeType,"Short Turn") == 0) {
      strlcpy(engine.routeName,"Pier 39",11);
    } else if (strcmp(engine.routeType,"Only to...") == 0 || strcmp(engine.routeType,"To:") == 0) {
      strlcpy(engine.routeType,"Only to...",11);
      strlcpy(engine.routeName,"RT Airport",11);
    } else if (strcmp(engine.routeType,"Express To") == 0 && strcmp(engine.routeName,"Sunrise") == 0) {
      strlcpy(engine.routeType,"Express To",11);
      strlcpy(engine.routeName,"Pier 39",11);
    } else {
      strlcpy(engine.routeType,"Express",11);
      strlcpy(engine.routeName,"Market",11);
    }
  } else if (engine.routeNum == 3 && strcmp(engine.routeType,"Express") == 0) {
    strlcpy(engine.routeType,"Express",11);
    strlcpy(engine.routeName,"KC Zoo",11);
  } else if (engine.routeNum == 3) {
    strlcpy(engine.routeName,"KC Zoo",11);
  } else if (engine.routeNum == 4) {
    strlcpy(engine.routeType,"Dwtn Loop",11);
    strlcpy(engine.routeName,"RT Airport",11);
  } else if (engine.routeNum == 6) {
    strlcpy(engine.routeType,"Winter",11);
    strlcpy(engine.routeName,"Wonderland",11);
  } else if (strcmp(engine.routeType,"Special") == 0) {
    strlcpy(engine.routeName,"Service",11);
  }
}

/*
 * DISPLAY HEADER INFORMATION OF ARRIVING TRAIN
 */
void displayTrainMessageHeader (byte platform){
  time_2 = millis();
  while(millis() < time_2 + DISPLAY_TIME_1800) {
    lcd.setCursor(2,0);
    lcd.print(engine.routeNum);
    lcd.setCursor(3,0);
    lcd.print("-");
    lcd.setCursor(4,0);
    lcd.print(engine.routeName);
    lcd.setCursor(0,1);
    lcd.print("arriving track: ");
    lcd.setCursor(16,1);
    lcd.print(platform);
    lcd.setCursor(0,2);
    lcd.print("                    ");
  }
}

/*
 * DISPLAY TRAIN MESSAGE OF ARRIVING TRAIN (Where it is serving)
 */
void displayTrainMessage (char Message[][21], byte n, int wait) {
  time_1 = millis();
  while(millis() < time_1 + DISPLAY_TIME_1500) {
    lcd.setCursor(0,2);
    lcd.print("   Service to...    ");
  }
  for (int i = 0; i< n; i++) {
    time_2 = millis();
    while(millis() < time_2 + wait) {
      lcd.setCursor(0,3);
      lcd.print(Message[i]);
    }
  }
}


/*
 * DISPLAY ARRIVING TRAIN INFORMATION (header and message)
 */
void displaySign(byte platform) {
  byte train1MessageLen = *(&train1Message + 1) - train1Message;
  byte train2MessageLen = *(&train2Message + 1) - train2Message;
  byte train3MessageLen = *(&train3Message + 1) - train3Message;
  byte train4MessageLen = *(&train4Message + 1) - train4Message;
  byte train6MessageLen = *(&train6Message + 1) - train6Message;
  int waitTime=DISPLAY_TIME_1800;
  lcd.clear();

  time_1 = millis();
  if (engine.routeNum == 0) {
    while (millis() < time_1 + waitTime) {
      lcd.setCursor(0,0);
      lcd.print(F(" Not In Service "));
      lcd.setCursor(0,1);
      lcd.print(F("will not stop..."));
    }
  } else if (strcmp(engine.routeType,"")==0)  {
    if (engine.routeNum == 1) {
      displayTrainMessageHeader(platform);
      displayTrainMessage(train1Message, train1MessageLen, waitTime);
    }
  
  
    if (engine.routeNum == 2) {
      displayTrainMessageHeader(platform);
      displayTrainMessage(train2Message, train2MessageLen, waitTime);
    }
    
  
    if (engine.routeNum == 3) {
      displayTrainMessageHeader(platform);
      displayTrainMessage(train3Message, train3MessageLen, waitTime);
    }

    if (engine.routeNum == 4) {
      displayTrainMessageHeader(platform);
      displayTrainMessage(train4Message, train4MessageLen, waitTime);
    }

    if (engine.routeNum == 6) {
      displayTrainMessageHeader(platform);
      displayTrainMessage(train6Message, train6MessageLen, waitTime);
    }
  } else {
    displayTrainMessageHeader(platform);
    time_2 = millis();
    lcd.clear();
    while (millis() < time_2 + DISPLAY_TIME_1800) {
      lcd.setCursor(0,0);
      lcd.print(">> ");
      lcd.setCursor(3,0);
      lcd.print(engine.routeType);
      lcd.setCursor(1,1);
      lcd.print("to:");
      lcd.setCursor(4,1);
      lcd.print(engine.routeName);
    }
  }
}

/*
 * GET BYTE
 */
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

/*
 * GET PAYLOAD
 */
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

/*
 * ENTER PROGRAM MODE (set destination sign on train)
 */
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
 * SET TIME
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

/*
 * DISPLAY TIME
 */
void DisplayDateTime (){
// We show the current date and time

  DateTime now = RTC.now();
  lcd.setCursor(0, 0);
  lcd.print(F("  SUNRISE STATION   "));
  lcd.setCursor(0, 1);
  lcd.print(F("                    "));

  lcd.setCursor(0, 3);
  lcd.print("  Time: ");
  if (now.hour()<=9){
    lcd.print("0");
  }
  lcd.print(now.hour(), DEC);
  hourupg=now.hour();
  lcd.print(":");
  if (now.minute()<=9){
    lcd.print("0");
  }
  lcd.print(now.minute(), DEC);
  minupg=now.minute();
  lcd.print(":");
  if (now.second()<=9){
    lcd.print("0");
  }
  lcd.print(now.second(), DEC);
  lcd.print(F("    "));

  lcd.setCursor(0, 2);
  lcd.print(" Date: ");
  if (now.month()<=9){
    lcd.print("0");
  }
  lcd.print(now.month(), DEC);
  monthupg=now.month();
  lcd.print("/");
  if (now.day()<=9){
    lcd.print("0");
  }
  lcd.print(now.day(), DEC);
  dayupg=now.day();
  lcd.print("/");
  lcd.print(now.year(), DEC);
  yearupg=now.year();
  lcd.print(F("     "));
}

/*
 * SET HOUR
 */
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

/* 
 *  SET MINUTES
 */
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

/*
 * SET YEAR
 */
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

/*
 * SET MONTH
 */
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

/*
 * SET DATE
 */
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

/*
 * SAVE TIME
 */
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
