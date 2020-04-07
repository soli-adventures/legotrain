 
 /*************************************************
 * Lego Switch RF module for track control
 * 
 * NRF24L01 2.4GHz Wireless XCVR Module
 * 9    - CE
 * 10   - CS(N)
 * 12   - MOSI
 * 11   - MISO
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

#include <LiquidCrystal_I2C.h>
#include <RTClib.h>


//Variables and Definitions
//LiquidCrystal_I2C lcd(0x27,20,4); // Display  I2C 20 x 4
//LiquidCrystal_I2C lcd(0x3F,16,2); // Display  I2C 16 x 2
LiquidCrystal_I2C lcd(0x27,16,2);

RTC_DS1307 RTC;

char months[][4] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};


// Track Sensors
const byte track1 = 2;
const byte track2 = 3;

byte dipPins[] = {4,5,6};
const byte SW0 = 4;
const byte SW1 = 5;
const byte SW2 = 6;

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

  if(train1_present || train2_present) {
    displayPlatform();
  } else {
    DisplayDateTime();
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
