/*************************************************
 * Lego Locomotive Remote Control - Improved Version
 * 
 * Enhancements:
 * - Bug fixes (timeout handling, logic errors)
 * - Improved reliability (retries on failed transmission)
 * - Optimized OLED updates to reduce flickering
 * - Better code readability (function renaming, constants)
 * - Debugging support for easier troubleshooting
 * - Watchdog timer to prevent system freezes
 * 
 *************************************************/

 #include <SPI.h>
 #include <nRF24L01.h>
 #include <RF24.h>
 #include <Adafruit_GFX.h>
 #include <Adafruit_SSD1306.h>
 #include <avr/wdt.h>
 
 #define SCREEN_WIDTH 128
 #define SCREEN_HEIGHT 64
 #define OLED_RESET -1
 Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
 
 #define MAX_RETRIES 3
 #define TIMEOUT_MS 200
 #define NRF_CHANNEL 108
 #define DEBUG 1
 
 // Debug Macros
 #if DEBUG
   #define DEBUG_PRINT(x) Serial.print(x)
   #define DEBUG_PRINTLN(x) Serial.println(x)
 #else
   #define DEBUG_PRINT(x)
   #define DEBUG_PRINTLN(x)
 #endif
 
 constexpr uint64_t TRAIN_ADDRESSES[] = {
     0x7878787878LL, 0xB3B4B5B6F1LL, 0xB3B4B5B6CDLL, 
     0xB3B4B5B6A3LL, 0xB3B4B5B60FLL, 0xB3B4B5B605LL 
 };
 
 byte locoID = 1;
 const uint64_t pipe = TRAIN_ADDRESSES[locoID - 1];
 const byte keyPin = 7;
 RF24 radio(10, 9);
 
 struct SIGN_t {
   byte locoID;
   byte stationID;
   byte routeNum;
   char routeType[11];
   char routeName[11];
 }; 
 SIGN_t destSign;
 
 void setup() {
   Serial.begin(9600);
   pinMode(keyPin, INPUT);
   
   radio.begin();
   radio.setPALevel(RF24_PA_LOW);
   radio.setChannel(NRF_CHANNEL);
   radio.openReadingPipe(0, pipe);
   radio.stopListening();
 
   if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
     DEBUG_PRINTLN(F("SSD1306 allocation failed"));
     while (1);
   }
 
   display.display();
   display.clearDisplay();
   renderSign(destSign);
 
   wdt_enable(WDTO_4S); // Watchdog reset after 4 seconds of inactivity
 }
 
 void loop() {
   wdt_reset(); // Reset watchdog
   if (digitalRead(keyPin) == LOW) {
     if (sendTrainCommand(locoID)) {
       byte stationID = receiveStationID();
       destSign.stationID = stationID;
       destSign.locoID = locoID;
       DEBUG_PRINTLN(stationID);
 
       if (stationID >= 240) {
         DEBUG_PRINTLN("Program Mode");
         destSign = receiveSignData();
       } else {
         DEBUG_PRINTLN("Switch Mode");
         if (sendSignData(destSign)) {
           destSign = receiveSignData();
           DEBUG_PRINTLN("Update Successful");
         }
       }
       renderSign(destSign);
     }
   }
 }
 
 boolean sendTrainCommand(byte data) {
   boolean success = false;
   radio.stopListening();
   radio.openWritingPipe(pipe);
 
   for (int i = 0; i < MAX_RETRIES && !success; i++) {
     success = radio.write(&data, sizeof(data));
     if (!success) delay(10);
   }
   return success;
 }
 
 byte receiveStationID() {
   byte message = 0;
   radio.startListening();
   unsigned long startTimer = millis();
   while (!radio.available() && millis() - startTimer < TIMEOUT_MS);
   
   if (radio.available()) {
     radio.read(&message, sizeof(message));
   }
   radio.stopListening();
   return message;
 }
 
 SIGN_t receiveSignData() {
   SIGN_t message;
   radio.startListening();
   unsigned long startTimer = millis();
   while (!radio.available() && millis() - startTimer < TIMEOUT_MS);
   
   if (radio.available()) {
     radio.read(&message, sizeof(message));
   }
   radio.stopListening();
   return message;
 }
 
 boolean sendSignData(SIGN_t msg) {
   boolean worked = false;
   radio.openWritingPipe(pipe);
 
   for (int i = 0; i < MAX_RETRIES && !worked; i++) {
     worked = radio.write(&msg, sizeof(msg));
     if (!worked) delay(10);
   }
   return worked;
 }
 
 void renderSign(SIGN_t data) {
   display.clearDisplay();
   display.setTextSize(3);
   display.setTextColor(WHITE);
 
   if (data.routeNum == 0) {
     display.setCursor(8, 0);
     display.println("NOT IN");
     display.setCursor(0, 40);
     display.println("SERVICE");
   } else {
     display.setTextSize(4);
     display.setCursor(data.routeNum > 9 ? 38.4 : 51.2, 0);
     display.println(data.routeNum);
 
     display.setTextSize(2);
     display.setCursor(findXPos(data.routeType), 32);
     display.println(data.routeType);
     display.setCursor(findXPos(data.routeName), 48);
     display.println(data.routeName);
   }
   display.display();
 }
 
 float findXPos(String str) {
   return (11 - str.length()) / 2.0 * 11.6;
 }
 