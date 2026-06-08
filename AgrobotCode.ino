#include "WiFiEsp.h"        // Library for using ESP8266 via AT commands
#include "ThingSpeak.h"     // Library for sending data to ThingSpeak
// WiFi Credentials
char ssid[] = "(Your Network)";   // Replace with your WiFi SSID
char pass[] = "(Your Passowrd)";       // Replace with your WiFi password
WiFiEspClient client;             // ESP8266 client object
#ifndef HAVE_HWSERIAL1
#include "SoftwareSerial.h"       // Use SoftwareSerial for ESP8266 communication
SoftwareSerial Serial1(6, 7);     // Connect ESP8266 TX to D6, RX to D7
#define ESP_BAUDRATE  19200       // Use 19200 baud rate for communication
#else
#define ESP_BAUDRATE  115200
#endif
// ThingSpeak Channel Info
unsigned long myChannelNumber = - ;                // Your ThingSpeak channel number
const char * myWriteAPIKey = "-";         // Your ThingSpeak Write API key
// Hardware Pin Definitions
#define SOIL_MOISTURE_PIN A0     // Soil moisture sensor connected to Analog pin A0
#define PUMP_PIN 13              // Relay to control water pump connected to Digital pin 13
// Set the baud rate of the ESP8266 using AT command
void setEspBaudRate(unsigned long baudrate) {
  long rates[6] = {115200, 74880, 57600, 38400, 19200, 9600};
  Serial.print("Setting ESP8266 baudrate to ");
  Serial.println(baudrate);
  for (int i = 0; i < 6; i++) {
    Serial1.begin(rates[i]);
    delay(100);
    Serial1.print("AT+UART_DEF=");
    Serial1.print(baudrate);
    Serial1.print(",8,1,0,0\r\n");
    delay(100);
  }
  Serial1.begin(baudrate); // Finalize ESP baud rate
}
void setup() {
  Serial.begin(115200);         // Initialize Serial Monitor
  while (!Serial);              // Wait for Serial to be ready
  setEspBaudRate(ESP_BAUDRATE); // Set up ESP8266 baud rate
  Serial.print("Searching for ESP8266...");
  WiFi.init(&Serial1);          // Initialize WiFi with SoftwareSerial
  if (WiFi.status() == WL_NO_SHIELD) {
    Serial.println("WiFi shield not present");
    while (true);               // Halt program if WiFi module is not found
  }
  Serial.println("found it!");
  ThingSpeak.begin(client);     // Initialize ThingSpeak connection
  pinMode(PUMP_PIN, OUTPUT);    // Set pump relay pin as OUTPUT
  digitalWrite(PUMP_PIN, LOW); // Start with pump OFF
}
void loop() {
  // Ensure WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("Connecting to SSID: ");
    Serial.println(ssid);
    while (WiFi.status() != WL_CONNECTED) {
      WiFi.begin(ssid, pass);   // Attempt to connect
      Serial.print(".");
      delay(5000);              // Wait before retrying
    }
    Serial.println("\nConnected to WiFi.");
  }
  // Read soil moisture level (analog value between 0 - 1023)
  int soilMoisture = analogRead(SOIL_MOISTURE_PIN);
  Serial.print("Soil Moisture Level: ");
  Serial.println(soilMoisture);
  // Set the ThingSpeak field
  ThingSpeak.setField(1, soilMoisture);
  // Control pump based on moisture level (you can adjust threshold)
  if (soilMoisture > 700) { // Higher value = drier soil
    Serial.println("Soil is dry, turning ON the pump.");
    digitalWrite(PUMP_PIN, HIGH); // Turn ON water pump
  } else {
    Serial.println("Soil moisture is sufficient, turning OFF the pump.");
    digitalWrite(PUMP_PIN, LOW);  // Turn OFF water pump
  }
  // Send data to ThingSpeak
  int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
  if (x == 200) {
    Serial.println("Channel update successful.");
  } else {
    Serial.println("Problem updating channel. HTTP error code: " + String(x));
  }
  delay(20000); // Wait 20 seconds before next reading (ThingSpeak rate limit)
}