// IoT PBL - Smart Study Room Station
// By: Jason and Julia 

// ==================================================
//                    LIBRARIES
// ==================================================
#include <Arduino.h>
// From Lab 9
#include <SPI.h>
#include <MFRC522.h>
// From Lab 5
#include <SD.h>
// From Lab 7
#include <WiFi.h>
#include <WebServer.h>
// From Lab 11
#include <ArduinoJson.h>

// ==================================================
//                  PIN DEFINITIONS
// ==================================================
// Shared SPI bus: SCK: GPIO 18, MOSI: GPIO 23, MISO: GPIO 19
#define RFID_SS 5
#define RFID_RST 27

#define GREEN_LED 25 // Green LED: ON = room occupied, OFF = room free
#define RED_LED 26 // Red LED


#define SD_CS 13
#define OLED_CS 4

#define HELP_BUTTON 32


// ==================================================
//                     OBJECTS
// ==================================================
MFRC522 rfid(RFID_SS, RFID_RST); // [1] Lab 9 

File dataFile; // [2] Lab 5 - File object for SD card

// ==================================================
//                 AUTHORIZED CARDS
// ==================================================
// Lists the cards that are allowed (white cards)
String authorizedUIDs[] = {"FB 97 50 05", "53 52 A4 56"}; // [1] Lab 9 - Add authorized UIDs here
int numAuthorized = 2; // [1] Lab 9 

// Stores the room state. "False" is free & "True" is Occupied
// Starts as free, but will be set to occupied when the first card is scanned
bool occupied = false; // [1] Lab 9 - Room state: false = free, true = occupied

// ==================================================
//               TIMER AND SCAN VARIABLES
// ==================================================
unsigned long indicatorStart = 0; // [1] Lab 9 - Timer for the indicator LEDs
unsigned long indicatorTime = 0; // [1] Lab 9 
bool indicatorOn = false; // [1] Lab 9 

String lastUID = ""; // [1] Lab 9 - Store the last scanned UID to prevent repeated scans
unsigned long lastScanTime = 0; // [1] Lab 9 - Store the time of the last scan

String occupiedBy = "";   // [1] Lab 9 - UID of the card that checked in


// ==================================================
//                HELP BUTTON VARIABLES
// ==================================================
volatile bool helpButtonPressed = false; // [4] Lab 10 - Set by the interrupt when the help button is pressed
unsigned long lastHelpButtonPressTime = 0; // [4] Lab 10 - Store the time of the last help button press

void IRAM_ATTR helpButtonISR() { // [4] Lab 10
  helpButtonPressed = true; // [4] Lab 10
}


// ==================================================
//  AUTOMATIC CHECK-OUT VARIABLES (Enhanced Feature)
// ==================================================

const unsigned long CHECKOUT_TIME = 45000; // [5] Arduino Source 45 seconds
const unsigned long WARNING_TIME = 30000; // [5] Arduino Source - 30 seconds
unsigned long checkInTime = 0; // [4] Lab 10 - Store the time when the card checked in
bool warningSent = false; // Flag to indicate if the warning has been sent


//=================================================
//             STAFF DATA PAGE VARIABLES
//=================================================
const char* ssid = "Julia & Jason"; // [3] Lab 7 - Wi-Fi name
const char* password = "password123"; // [3] Lab 7 - Wi-Fi password
WebServer server(80); // [3] Lab 7

float average = 0; // [6] Lab 12 - Average temperature
int fanDuty = 0; // [6] Lab 12 -Fan PWM, 0 to 255
byte statusByte = 0; // bit 0 = occupied, bit 1 = too hot, bit2 = help



// ==================================================
//                     FUNCTIONS
// ==================================================

// ---------- SD Card Functions ----------
// ---------- Write one event to the CSV file ----------
void logEvent(String event, String uid) {
  unsigned long currentTime = millis() / 1000; // [2] Lab 5 - Get the current time in seconds

  dataFile = SD.open("/room_history.csv", FILE_APPEND); // [2] Lab 5 -  Open the file for writing
  if (dataFile) { // [2] Lab 5
    dataFile.print(currentTime); // [2] Lab 5
    dataFile.print(","); // [2] Lab 5
    dataFile.print(event); // [2] Lab 5
    dataFile.print(","); // [2] Lab 5
    dataFile.println(uid); // [2] Lab 5
    dataFile.close(); // [2] Lab 5 - Close the file
  } else { // For Troubleshooting purposes
    Serial.println("Error opening room_history.csv");
  }

  Serial.print(currentTime); // [2] Lab 5
  Serial.print(" s, "); // [2] Lab 5
  Serial.print(event); // [2] Lab 5
  Serial.print(", "); // [2] Lab 5
  Serial.println(uid); // [2] Lab 5
}


// ---------- Help Request --------------
void checkHelp() {
  if (!helpButtonPressed) {
    return; // No help request
  }
  helpButtonPressed = false; // Reset the flag
  if (millis() - lastHelpButtonPressTime < 500) { // [4] Lab 10 
    return; // Ignore if pressed again within 0.5 seconds
  }
  lastHelpButtonPressTime = millis(); // [4] Lab 10 - Update the last help button press time
  logEvent("HELP REQUEST", occupiedBy); // Log the help request
}

// ---------- Reading the Card ----------
// getUID() turns the card's UID bytes into text
String getUID() { // [1] Lab 9 
  String uid = ""; // [1] Lab 9 
    // Go thru every byte of the UID (4 bytes) 
    for (byte i = 0; i < rfid.uid.size; i++) { // [1] Lab 9 
      // If the byte is less than 0x20, add a "0" so it always has 2 digits (05 not 5)
      if (rfid.uid.uidByte[i] < 0x10) { // [1] Lab 9 
        uid = uid + "0"; // [1] Lab 9 
    }
   
    uid = uid + String(rfid.uid.uidByte[i], HEX); // [1] Lab 9 
      if (i < rfid.uid.size - 1) { // [1] Lab 9 
        uid = uid + " "; // [1] Lab 9 
    }
  }

    uid.toUpperCase(); // [1] Lab 9 - Makes the letters capitals so it matches the list
    return uid; // [1] Lab 9 
}

// ---------- Checking the Card ----------
// isAuthorized() checks if the card's UID is in the list of authorized UIDs
  bool isAuthorized(String uid) { // [1] Lab 9
    for (int i = 0; i < numAuthorized; i++) { // [1] Lab 9 - Compares the scanned UID with every UID in the list
      if (uid == authorizedUIDs[i]) { // [1] Lab 9 
        return true; // [1] Lab 9 
      }
    }
    return false; // Checked the whole list with no match, so the card is not authorized
  }


// ---------- Indicator Timer ----------
  void startIndicatorTimer(unsigned long duration) { // [1] Lab 9 - Start the timer for the indicator LEDs
    indicatorStart = millis(); // [1] Lab 9 
    indicatorTime = duration; // [1] Lab 9 
    indicatorOn = true; // [1] Lab 9 
  }

 // ---------- Event: Unknown Card (Denied) ----------
// Unknown card: RED LED lights up for 3 seconds
    void onAccessDenied() // [1] Lab 9 - Handle access denied event
    { 
      Serial.println("ACCESS DENIED");
      digitalWrite(RED_LED, HIGH);
      startIndicatorTimer(3000);
      }
    

// ---------- Event: Authorized Card (Granted) ----------
// Authorized card: toggle the room between Free and Occupied
  void onAccessGranted(String uid) { // [1] Lab 9 - Handle access granted event
    if (occupied == false) { // [1] Lab 9 
    // Room is free: this card checks in
    occupied = true;
    occupiedBy = uid; // [1] Lab 9 -Remember which card checked in
    digitalWrite(GREEN_LED, HIGH);
    Serial.println("Room is now Occupied");
    logEvent("CHECK-IN", uid); // Log the check-in event

    checkInTime = millis(); // [1] Lab 9 -Record the check-in time
    warningSent = false; // Reset the warning flag
  }
  else {
    logEvent("CHECK-OUT", uid); // Log the check-out event
    occupied = false;
    occupiedBy = ""; // [1] Lab 9 - Clear the occupiedBy variable
    digitalWrite(GREEN_LED, LOW);
    Serial.println("Room is now Free");
  }
}

// ---------- Event: Timer Expired ----------
// Timer expired: turn off the red LED only (the green LED shows the room state)
    void onTimerExpired() { // [1] Lab 9 
      digitalWrite(RED_LED, LOW);
      indicatorOn = false;
    }

    void updateIndicator() {
      if (indicatorOn && millis() - indicatorStart >= indicatorTime) { // [1] Lab 9 
        onTimerExpired(); // [1] Lab 9 
      }
    }

    // Warning first, then automatic check-out if the user doesn't check out in time
    void checkAutoCheckout() {
      if (occupied && !warningSent && millis() - checkInTime >= WARNING_TIME) { // [1] Lab 9 
        digitalWrite(RED_LED, HIGH);
        startIndicatorTimer(1000);
        warningSent = true;
      }

      if (occupied && millis() - checkInTime >= CHECKOUT_TIME) { // [1] Lab 9 
        occupied = false;
        digitalWrite(GREEN_LED, LOW);
        logEvent("AUTO CHECK-OUT", occupiedBy);
        Serial.println("AUTO CHECK-OUT: Room is now Free");
        occupiedBy = ""; // [1] Lab 9 
      }
}


// ---------- Event: Card Scanned ----------
// Runs every time a card is read: ignores repeats, then checks the list
    void onCardScanned(String uid) { // [1] Lab 9 
      // Same card as last time AND less than 2 seconds ago = same tap, so ignored
      if (uid == lastUID && millis() - lastScanTime < 2000) { // [1] Lab 9 
        Serial.println("Repeat ignored"); // [1] Lab 9 
        return; // Ignore repeated scans within 2 seconds
      }

      // Remember this card and the time for the next check
      lastUID = uid; // [1] Lab 9 
      lastScanTime = millis(); // [1] Lab 9

      Serial.print("Card UID: "); // [1] Lab 9
      Serial.println(uid); // [1] Lab 9
 
      // On the list = toggle the room, not on the list = flash red
      if (isAuthorized(uid) == true) { // [1] Lab 9 
        onAccessGranted(uid); // [1] Lab 9 
      }
      else {
        onAccessDenied(); // [1] Lab 9
      }
    }

// ---------- Staff Data Page ----------
// Sends the room data as JSON
void handleDataPage() { // [3] Lab 11
  JsonDocument report; // [3] Lab 1
  report["roomStatus"] = occupied ? "Occupied" : "Free"; // [3] Lab 11
  report["averageTemp"] = average; // [3] Lab 11
  report["fanLevel"] = fanDuty * 100 / 255; // [3] Lab 11 - percent
  report["statusByte"] = statusByte;

  String text; // [3] Lab 11
  serializeJsonPretty(report, text); // [3] Lab 11
  server.send(200, "application/json", text); // [3] Lab 11
}

// ==================================================
//                      SETUP
// ==================================================
void setup() {
  Serial.begin(115200);
  Serial.println("Program Started");

  // ---------- Shared SPI bus ----------
  // Turn off all SPI devices before starting the bus
  pinMode(RFID_SS, OUTPUT);
  pinMode(SD_CS, OUTPUT);
  pinMode(OLED_CS, OUTPUT);
  digitalWrite(RFID_SS, HIGH);
  digitalWrite(SD_CS, HIGH);
  digitalWrite(OLED_CS, HIGH);

  SPI.begin(); // Start SCK, MOSI, MISO

  // ---------- RFID code ----------
  rfid.PCD_Init(); // [1] Lab 9 - Init MFRC522
  delay(10); 
  rfid.PCD_DumpVersionToSerial(); // [1] Lab 9 
  Serial.println("Room is FREE. Tap a card...");

  // ---------- LED code ----------
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
 

  // ---------- Help Button code ----------
  pinMode(HELP_BUTTON, INPUT_PULLUP); // [2] Lab 5 -Set the help button pin as input with pull-up resistor
  attachInterrupt(digitalPinToInterrupt(HELP_BUTTON), helpButtonISR, FALLING); // [2] Lab 5

  // ---------- SD card code ----------

  Serial.println("Initializing SD Card..."); // [2] Lab 5 - Initialize the SD card
  if (SD.begin(SD_CS)) { // [2] Lab 5
    Serial.println("SD Card Found"); // [2] Lab 5
  }
  else {
    Serial.println("SD Card Not Found"); // [2] Lab 5
  }

  if (!SD.exists("/room_history.csv")) { // [2] Lab 5
    dataFile = SD.open("/room_history.csv", FILE_WRITE); // [2] Lab 5
    if (dataFile) { // [2] Lab 5
      dataFile.println("Time,Event,UID"); // [2] Lab 5
      dataFile.close(); // [2] Lab 5
    }
    else {
      Serial.println("Error creating room_history.csv"); // Troubleshooting
    }
  }

  // ---------- Wi-Fi code ----------
  WiFi.softAP(ssid, password); // [7] Lab 7
  Serial.print("IP Address: "); // [7] Lab 7
  Serial.println(WiFi.softAPIP()); // [7] Lab 7

  server.on("/data", handleDataPage); // [7] Lab 7

  server.begin(); // [7] Lab 7
  Serial.println("Web Server Started"); // [7] Lab 7
}

// ==================================================
//                       LOOP
// ==================================================
void loop() {

  // ---------- Web server ----------
  server.handleClient(); // [7] Lab 7 -Answer any web requests 
  
  // ---------- Card detection ----------
  if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true) { // [1] Lab 9 
    String uid = getUID(); // [1] Lab 9 
    onCardScanned(uid); // [1] Lab 9
    rfid.PICC_HaltA(); //[1] Lab 9 - Stop reading (puts the card to sleep so it is not read again and again)
  }

  checkHelp(); // Check if the help button was pressed again
  updateIndicator(); // Check if the indicator timer has expired
  checkAutoCheckout(); // Check if the user has exceeded the time limit
}


// ---------- Libraries ----------
  // Libraries from Lab 6
 #include <Arduino.h>
 #include <Wire.h>
 #include <Adafruit_Sensor.h> 
 #include <Adafruit_GFX.h> 
 #include <Adafruit_SSD1306.h> 
 #include <Adafruit_BMP280.h> 
  // Library from Lab 11
  #include <ArduinoJson.h>
// ---------- Pin Numbers ----------
 // add OLED Display Settings (From Lab6) - Sensing and Display
 #define SCREEN_WIDTH 128 
 #define SCREEN_HEIGHT 64 
 // add OLED GPIO pins (From Lab6) - Sensing and Display
 #define OLED_DIN 23
 #define OLED_CLK 18 
 #define OLED_CS 4
 #define OLED_DC 16
 #define OLED_RES 17
 // add BMP280 GPIO pins (From Lab6) - Sensing and Display
 #define BMP280_SDA 21
 #define BMP280_SCL 22
 //an array of 10 readings(From LAB11) - Sensing and Display
 const int NUM_READING = 10;
 int samples[NUM_READING];
   // add Fan-related pin control - Fan Control
   #define POT_PIN 34
   #define LED_PIN 2
   // LED_State_configuretions(From LAB12) - Fan Control
   const int ADC_BITS = 12;
   const int PWM_FREQ = 5000;     // PWM frequency (Hz)
   const int PWM_RES = 8;         // 8 bits: duty 0 – 255
     //UART-related GPIO Pins - Events and Status Byte Lab 2 and 3
     #define HELP_BUTTON 32
// ---------- Global Variables ---------- 
 Adafruit_SSD1306 display( 
  SCREEN_WIDTH, 
  SCREEN_HEIGHT, 
  OLED_DIN, 
  OLED_CLK, 
  OLED_DC, 
  OLED_RES, 
  OLED_CS 
  ); 
    //global variable for BMP driver (Lab6)
    Adafruit_BMP280 BMP; 
    float temperature = BMP.readTemperature(); 
    float average = average;
  // variable for sensor reading every 2 seconds
  unsigned long Time = 0 ;
  // From Lab 10
  volatile bool HELPbuttonFlag = false;
  volatile unsigned long lastInterruptHELP = 0;
   // initialize DIPSwitch (From Lab 2)
   uint8_t value; 
  
// Functions
  // Function that reads the sensor without delay (From Lab 5)
  void SensorRead(){
  if(millis() - Time >= 2000){
    Time = millis();
  }
 }
  // Function that collects and stores BMP280's readings into an array. (Max 10 readings) (from Lab 11)
  void getTemperature(){
   for (int i = 0; i < NUM_READING; i++)
   {
    samples[i] = BMP.readTemperature();
   }
  }
  // printSamples() – print every element of the array, one per line. (From Lab 11)
 void printSamples()
 {
  for (int i = 0; i < NUM_READING; i++)
  {
    Serial.print("samples[");
    Serial.print(i);
    Serial.print("] = ");
    Serial.println(samples[i]);
  }
 }
 // getAverage() – add up every element, then divide by the number of elements. (From Lab 11)
 float getAverage()
 {
  long sum = 0;                        // the total starts at 0
  for (int i = 0; i < NUM_READING; i++)
  {
    sum = sum + samples[i];          // add element i to the total
  }
  return (float)sum / NUM_READING; // (return) keeps the decimals
 }
 // SetRoomStatus() - Set the room status on the OLED based on the average temperature and the average temperature
 void SetRoomStatus(){

  average = getAverage();
  // Set the average temp on the OLED
   display.setCursor(0,0);
   display.println("Avg Temp:");
   display.print(average);
   display.print("C"); 
  // serial print of average
  Serial.println(average);
    // if conditions to determine the room status based on the average temp.
    if(average < 20){
      // the added spaces in the disp-lay.println's text are to make the text on the OLED more organized
     display.println("    RoomStatus: Cold");
     }
       else{
       display.println("    RoomStatus: Hot");
       }
 }
 // partPWM() - convert potentiometer value into temp set point for the LED - modified the function from Lab 12
 void partPWM()
 {
  int potValue = analogRead(POT_PIN);

  int duty = map(potValue, 0, 4095, 0, 255);     // 0 – 4095 → 0 – 255
  average = getAverage(); 
   
   if(potValue<1024 && average > 18 && average < 20 && uid == authorizedUIDs[i]){
   ledcWrite(LED_PIN, 64);  // set the LED duty-Led level 1
   }
     if(potValue<2048 && potValue>1025 && average >20 && uid == authorizedUIDs[i]){
     ledcWrite(LED_PIN, 128); // set the LED duty-Led level 2
     }
       if(potValue>2048 && average > 20 && uid == authorizedUIDs[i]){ 
       ledcWrite(LED_PIN, 255); // set the LED duty-Led level 3
       }
         Serial.print("duty = ");  Serial.print(potValue);
         Serial.print("   duty cycle = ");  Serial.print(duty * 100 / 255);  Serial.println(" %");
        }
     // Function from Lab 2 that reads the current state of the DIP switch and initially sets them to 0.
     byte readDIP(){

     byte value = 0;

      value |= (!digitalRead(14)) << 0;
      value |= (!digitalRead(15)) << 1;
      value |= (!digitalRead(28)) << 2;
       return value;
     }
  void printBinary4(byte value) // Function that prints the status byte from Lab 2
  {
    for(int s = 2; s >= 0; s--)
    {
        Serial.print((value >> s) & 1);
    }
   }

// ---------- Interrupt Service Routines (ISRs) ----------
  void IRAM_ATTR HELPbuttonISR() //From Lab 10
  {
    if (millis() - lastInterruptHELP > 200)
    {
      lastInterruptHELP = millis();
     HELPbuttonFlag = true;
    }
  }


void setup() {
 Serial.begin(115200); 
 //Starts the BMP280, SPI comm and OLED (From Lab 6)
  Wire.begin(); 
  BMP.begin(0x76); 
  display.begin(SSD1306_SWITCHCAPVCC); 
  //LED and HELP_BUTTON's pinMode
  pinMode(LED_PIN,OUTPUT);
  pinMode(HELP_BUTTON, INPUT_PULLUP);
   // ADC settings from Lab 12
   analogReadResolution(12);            // 12 bits: values 0 – 4095
   analogSetAttenuation(ADC_11db);      // measure the full 0 – 3.3 V range
    // PWM settings
    ledcAttach(LED_PIN, PWM_FREQ,PWM_RES);
     // Clear Display 
     display.clearDisplay(); 
     // Set Text Size 
     display.setTextSize(2);
     // Set Text Color 
     display.setTextColor(SSD1306_WHITE); 
     // Update Display 
     display.display();
        // Attach the interrupt on the button
        attachInterrupt(digitalPinToInterrupt(HELP_BUTTON), HELPbuttonISR, FALLING);
            //inputpullup for the DIPswitches
            pinMode(14, INPUT_PULLUP);
            pinMode(15, INPUT_PULLUP);
            pinMode(35, INPUT_PULLUP);
}

void loop() {
  //call the functions
  SensorRead();
  getTemperature();
  SetRoomStatus();
  printSamples();
  partPWM();
  //update display
  display.display();
  // Display the avg. temperature on the Serial monitor
  Serial.print("average: ");
  Serial.println(average);
    //Change Bit 0's state if the room is occupied
    if(uid == authorizedUIDs[i]){
      byte value = readDIP(); // From Lab 2
      byte result = value | (1<<0); // From Lab 2
      Serial.println("BIT 0 activated!");
      Serial.print("\nResult Value : ");
      printBinary4(result);
    }
    else{ // clears the bit 0
     byte result =value &= ~(1 << 0); // From Lab 2
     Serial.println("BIT 0 cleared!");
     Serial.print("\nResult Value : ");
     printBinary4(result);
    }

    //Change Bit 1's state if it's too hot at the room
    if(average >20){
     byte result = value | (1<<1); // From Lab 2
     Serial.println("BIT 1 activated!");
     Serial.print("\nResult Value : ");
     printBinary4(result);
    }
    else{ // clears the bit 1
     byte result =value &= ~(1 << 1); // From Lab 2
     Serial.println("BIT 1 cleared!");
     Serial.print("\nResult Value : ");
     printBinary4(result);
    }

    //Change Bit 2's state depending if the HELP button is pressed
    if(HELPbuttonFlag == true){
     HELPbuttonFlag = false;  
     byte result = value | (1<<2); // From Lab 2
     Serial.println("BIT 2 activated!");
     Serial.print("\nResult Value : ");
     printBinary4(result);
    }
    else{ // clears the bit 2
     byte result =value &= ~(1 << 2); // From Lab 2
     Serial.println("BIT 2 cleared!");
     Serial.print("\nResult Value : ");
     printBinary4(result); 
    }
}
