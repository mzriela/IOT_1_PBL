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
MFRC522 rfid(RFID_SS, RFID_RST);

File dataFile; // File object for SD card

// ==================================================
//                 AUTHORIZED CARDS
// ==================================================
// Lists the cards that are allowed (white cards)
<<<<<<< HEAD
String authorizedUIDs[] = {"FB 97 50 05", "53 52 A4 56"}; // Add authorized UIDs here
int numAuthorized = 2;
=======
String authorizedUIDs[] = {"D0 68 C8 5F", "53 52 A4 56", "86 A2 F5 05"}; // Add authorized UIDs here
int numAuthorized = 3;
>>>>>>> 718c5619682525477c145234293d4da5a277c182

// Stores the room state. "False" is free & "True" is Occupied
// Starts as free, but will be set to occupied when the first card is scanned
bool occupied = false; 

// ==================================================
//               TIMER AND SCAN VARIABLES
// ==================================================
unsigned long indicatorStart = 0;
unsigned long indicatorTime = 0;
bool indicatorOn = false;

String lastUID = ""; // Store the last scanned UID to prevent repeated scans
unsigned long lastScanTime = 0; // Store the time of the last scan

String occupiedBy = "";   // UID of the card that checked in


// ==================================================
//                HELP BUTTON VARIABLES
// ==================================================
volatile bool helpButtonPressed = false; // Set by the interrupt when the help button is pressed
unsigned long lastHelpButtonPressTime = 0; // Store the time of the last help button press

void IRAM_ATTR helpButtonISR() {
  helpButtonPressed = true;
}


// ==================================================
//  AUTOMATIC CHECK-OUT VARIABLES (Enhanced Feature)
// ==================================================

const unsigned long CHECKOUT_TIME = 45000; // 45 seconds
const unsigned long WARNING_TIME = 30000; // 30 seconds
unsigned long checkInTime = 0; // Store the time when the card checked in
bool warningSent = false; // Flag to indicate if the warning has been sent

// ==================================================
//                     FUNCTIONS
// ==================================================

// ---------- SD Card Functions ----------
// ---------- Write one event to the CSV file ----------
void logEvent(String event, String uid) {
  unsigned long currentTime = millis() / 1000; // Get the current time in seconds

  dataFile = SD.open("/room_history.csv", FILE_APPEND); // Open the file for writing
  if (dataFile) {
    dataFile.print(currentTime);
    dataFile.print(",");
    dataFile.print(event);
    dataFile.print(",");
    dataFile.println(uid);
    dataFile.close(); // Close the file
  } else {
    Serial.println("Error opening room_history.csv");
  }

  Serial.print(currentTime);
  Serial.print(" s, ");
  Serial.print(event);
  Serial.print(", ");
  Serial.println(uid);
}


// ---------- Help Request --------------
void checkHelp() {
  if (!helpButtonPressed) {
    return; // No help request
  }
  helpButtonPressed = false; // Reset the flag
  if (millis() - lastHelpButtonPressTime < 500) { 
    return; // Ignore if pressed again within 0.5 seconds
  }
  lastHelpButtonPressTime = millis(); // Update the last help button press time
  logEvent("HELP REQUEST", occupiedBy); // Log the help request
}

// ---------- Reading the Card ----------
// getUID() turns the card's UID bytes into text
String getUID() { 
  String uid = ""; 
    // Go thru every byte of the UID (4 bytes)
    for (byte i = 0; i < rfid.uid.size; i++) {
      // If the byte is less than 0x20, add a "0" so it always has 2 digits (05 not 5)
      if (rfid.uid.uidByte[i] < 0x10) {
        uid = uid + "0";
    }
   
    uid = uid + String(rfid.uid.uidByte[i], HEX);
      if (i < rfid.uid.size - 1) {
        uid = uid + " ";
    }
  }

    uid.toUpperCase(); // Makes the letters capitals so it matches the list
    return uid;
}

// ---------- Checking the Card ----------
// isAuthorized() checks if the card's UID is in the list of authorized UIDs
  bool isAuthorized(String uid) {
    for (int i = 0; i < numAuthorized; i++) { // Compares the scanned UID with every UID in the list
      if (uid == authorizedUIDs[i]) {
        return true;
      }
    }
    return false; // Checked the whole list with no match, so the card is not authorized
  }

  // ---------- Logging the Event ----------
  // ---------- SD Card Functions ----------
  // ---------- Write one event to the CSV file ----------
  void logEvent(String event, String uid) {
  unsigned long currentTime = millis() / 1000; // Get the current time in seconds

  dataFile = SD.open("/log.csv", FILE_APPEND); // Open the file for writing
  if (dataFile) {
    dataFile.print(currentTime);
    dataFile.print(",");
    dataFile.print(event);
    dataFile.print(",");
    dataFile.println(uid);
    dataFile.close(); // Close the file
  } else {
    Serial.println("Error opening log.csv");
  }

  Serial.print(currentTime);
  Serial.print(" s, ");
  Serial.print(event);
  Serial.print(", ");
  Serial.println(uid);

}

// ---------- Indicator Timer ----------
  void startIndicatorTimer(unsigned long duration) {
    indicatorStart = millis();
    indicatorTime = duration; 
    indicatorOn = true;
  }

 // ---------- Event: Unknown Card (Denied) ----------
// Unknown card: RED LED lights up for 3 seconds
    void onAccessDenied() 
    { 
      Serial.println("ACCESS DENIED");
      digitalWrite(RED_LED, HIGH);
      startIndicatorTimer(3000);
      }
    

// ---------- Event: Authorized Card (Granted) ----------
// Authorized card: toggle the room between Free and Occupied
  void onAccessGranted(String uid) {
    if (occupied == false) {
    // Room is free: this card checks in
    occupied = true;
    occupiedBy = uid; // Remember which card checked in
    digitalWrite(GREEN_LED, HIGH);
    Serial.println("Room is now Occupied");
<<<<<<< HEAD
    logEvent("CHECK-IN", uid); // Log the check-in event

    checkInTime = millis(); // Record the check-in time
    warningSent = false; // Reset the warning flag
=======
    logEvent("Check-in", uid); // Log the check-in event (SD CARD CODE)
  }
  else if (uid == occupiedBy) {
    // Same card that checked in: check out
    occupied = false;
    occupiedBy = "";
    digitalWrite(GREEN_LED, LOW);
    Serial.println("Room is now Free");
    logEvent("Check-out", uid); // Log the check-out event (SD CARD CODE)
>>>>>>> 718c5619682525477c145234293d4da5a277c182
  }
  else {
    logEvent("CHECK-OUT", uid); // Log the check-out event
    occupied = false;
    occupiedBy = ""; // Clear the occupiedBy variable
    digitalWrite(GREEN_LED, LOW);
    Serial.println("Room is now Free");
  }
}

// ---------- Event: Timer Expired ----------
// Timer expired: turn off the red LED only (the green LED shows the room state)
    void onTimerExpired() {
      digitalWrite(RED_LED, LOW);
      indicatorOn = false;
    }

    void updateIndicator() {
      if (indicatorOn && millis() - indicatorStart >= indicatorTime) {
        onTimerExpired();
      }
    }

    // Warning first, then automatic check-out if the user doesn't check out in time
    void checkAutoCheckout() {
      if (occupied && !warningSent && millis() - checkInTime >= WARNING_TIME) {
        Serial.println("WARNING: 30 seconds left");
        digitalWrite(RED_LED, HIGH);
        startIndicatorTimer(1000);
        warningSent = true;
      }

      if (occupied && millis() - checkInTime >= CHECKOUT_TIME) {
        occupied = false;
        digitalWrite(GREEN_LED, LOW);
        logEvent("AUTO CHECK-OUT", occupiedBy);
        Serial.println("AUTO CHECK-OUT: Room is now Free");
        occupiedBy = "";
      }
}


// ---------- Event: Card Scanned ----------
// Runs every time a card is read: ignores repeats, then checks the list
    void onCardScanned(String uid) {
      // Same card as last time AND less than 2 seconds ago = same tap, so ignored
      if (uid == lastUID && millis() - lastScanTime < 2000) {
        Serial.println("Repeat ignored");
        return; // Ignore repeated scans within 2 seconds
      }

      // Remember this card and the time for the next check
      lastUID = uid;
      lastScanTime = millis();

      Serial.print("Card UID: ");
      Serial.println(uid);

      // On the list = toggle the room, not on the list = flash red
      if (isAuthorized(uid) == true) {
        onAccessGranted(uid);
      }
      else {
        onAccessDenied();
      }
    }

<<<<<<< HEAD
=======

>>>>>>> 718c5619682525477c145234293d4da5a277c182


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
  rfid.PCD_Init(); // Init MFRC522
  delay(10); // Show details of PCD - MFRC522 Card Reader details
  rfid.PCD_DumpVersionToSerial();
  Serial.println("Room is FREE. Tap a card...");

  // ---------- LED code ----------
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
 

  // ---------- Help Button code ----------
  pinMode(HELP_BUTTON, INPUT_PULLUP); // Set the help button pin as input with pull-up resistor
  attachInterrupt(digitalPinToInterrupt(HELP_BUTTON), helpButtonISR, FALLING);

  // ---------- SD card code ----------
<<<<<<< HEAD
=======
  pinMode(RFID_SS, OUTPUT);
  pinMode(SD_CS, OUTPUT);
  pinMode(OLED_CS, OUTPUT);
  digitalWrite(RFID_SS, HIGH); // Deselect RFID
  digitalWrite(SD_CS, HIGH); // Deselect SD card
  digitalWrite(OLED_CS, HIGH); // Deselect OLED
>>>>>>> 718c5619682525477c145234293d4da5a277c182

  Serial.println("Initializing SD Card...");
  if (SD.begin(SD_CS)) {
    Serial.println("SD Card Found");
  }
  else {
    Serial.println("SD Card Not Found");
  }

  if (!SD.exists("/log.csv")) {
    dataFile = SD.open("/log.csv", FILE_WRITE);
    if (dataFile) {
      dataFile.println("Time,Event,UID");
      dataFile.close();
    }
    else {
      Serial.println("Error creating log.csv");
    }
  }
}

// ==================================================
//                       LOOP
// ==================================================
void loop() {

  checkHelp(); // Check if the help button was pressed
  
  // ---------- Card detection ----------
  if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true) {
    String uid = getUID();
    onCardScanned(uid);
    rfid.PICC_HaltA(); // Stop reading (puts the card to sleep so it is not read again and again)
  }

  checkHelp(); // Check if the help button was pressed again
  updateIndicator(); // Check if the indicator timer has expired
  checkAutoCheckout(); // Check if the user has exceeded the time limit
}


