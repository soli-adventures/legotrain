 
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

#include <LiquidCrystal_I2C.h>
#include <RTClib.h>


//Variables and Definitions
//LiquidCrystal_I2C lcd(0x27,20,4); // Display  I2C 20 x 4
//LiquidCrystal_I2C lcd(0x3F,16,2); // Display  I2C 16 x 2
LiquidCrystal_I2C lcd(0x27,16,2);

RTC_DS1307 RTC;

char months[][4] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};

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

// Track Sensors
const byte track1 = 22;
const byte track2 = 23;

// Dip Switch
const byte P4 = 33;

byte dipPins[] = {34,35,36};
const byte SW0 = 34;
const byte SW1 = 35;
const byte SW2 = 36;

// Push Buttons  
const byte P3 = 32;     
const byte P2 = 31;
const byte P1 = 30; 

// Track Status
boolean train1_present = false;
boolean train2_present = false;
int high1 = 0;
int high2 = 0;
int STATE_WAIT_MAX = 30;
boolean show_platfrom = false;

void setup() {
  Serial.begin(9600);
  Serial.println("Switch Station Module");

  lcd.init();                   // Initialize LCD display
  lcd.backlight();
  lcd.clear();                  // Clears the LCD display


  for(byte i = 0; i <= 2; i++) {
    pinMode(dipPins[1],INPUT);     // set the digital pins as input
    digitalWrite(dipPins[i],HIGH); // set internal pullup resister on
  }
  pinMode(P1,INPUT);
  pinMode(P2,INPUT);
  pinMode(P3,INPUT);
  pinMode(P4,INPUT);

  pinMode(track1,INPUT);
  pinMode(track2,INPUT);

  //Clock Setup
  RTC.begin();

  if (! RTC.isrunning()) {
    Serial.println("RTC is NOT running!");
    // Set the date and time at compile time
    RTC.adjust(DateTime(__DATE__, __TIME__));
  }
  // RTC.adjust(DateTime(__DATE__, __TIME__)); //removing "//" to adjust the time
  // The default display shows the date and time
}

void loop() {

  if (digitalRead(P4) == HIGH) {
    setTime();
  } else {
    if(train1_present || train2_present) {
      displayPlatform();
    } else {
      DisplayDateTime();
    }
  }

  if (digitalRead(track1) == LOW) {
    train1_present = true;
    high1 = 0;
  } else {
    high1++;
    if (high1 > STATE_WAIT_MAX) {
      train1_present = false;
    }
  }

  if (digitalRead(track2) == LOW) {
    train2_present = true;
    high2 = 0;
  } else {
    high2++;
    if (high2 > STATE_WAIT_MAX) {
      train2_present = false;
    }
  }
 
}

/*
 * Methods
 */
byte address(){
  int i,j=0;

  //Get the switches state
  for(i=0; i<=2; i++){
    j = (j << 1) | digitalRead(dipPins[i]);
  }
  return j; // return address
}
 
void displayPlatform() {
  byte mode = address();
  lcd.setCursor(0,0);
  lcd.print("P1:");
  lcd.setCursor(3,0);
  if (train1_present) {
    lcd.print("6-Sunrise    ");
  } else {
    lcd.print("             ");
  }
  
  lcd.setCursor(0,1);
  lcd.print("P2:");
  lcd.setCursor(3,1);
  if (train2_present) {
    if (mode == 0) {
      lcd.print("             ");
    } else if (mode == 1) {
      lcd.print("Sunrise  PEXP");
    } else if (mode == 2) {
      lcd.print("Sunrise  THOM");
    } else if (mode == 4) {
      lcd.print("Sunrise  TRAM");
    }
  } else {
    lcd.print("             ");
  }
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
  lcd.print("WINTER WONDERLND");
 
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
