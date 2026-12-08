// IoT PBL - Smart Study Room Station
// By: Jason and Julia 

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
