#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// Standard Bluetooth SIG UUIDs for Heart Rate
#define HEART_RATE_SERVICE_UUID                "180D"
#define HEART_RATE_CHARACTERISTIC_UUID         "2A37"

BLEServer* pServer = nullptr;
BLECharacteristic* pHeartRateChar = nullptr;
bool deviceConnected = false;
uint8_t currentBPM = 70; // Starting baseline heart rate

// Array to hold the official Bluetooth SIG Heart Rate measurement format
uint8_t hrmBuffer[2];

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) override {
      deviceConnected = true;
      Serial.println(">>> App/Device Connected to ESP32-HRM! <<<");
    };

    void onDisconnect(BLEServer* pServer) override {
      deviceConnected = false;
      Serial.println("!!! App/Device Disconnected. Restarting Advertising... !!!");
      // Restart advertising so other devices can find it again
      delay(500); 
      BLEDevice::startAdvertising();
    }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting ESP32-C3 Heart Rate Device Simulation...");

  // Initialize BLE and name your device (this is what shows up on your phone)
  BLEDevice::init("ESP32-Pulse-Mimic");

  // Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the Heart Rate Service
  BLEService *pHRService = pServer->createService(HEART_RATE_SERVICE_UUID);

  // Create the Heart Rate Measurement Characteristic with NOTIFY permission
  pHeartRateChar = pHRService->createCharacteristic(
                      HEART_RATE_CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  // Add the required CCCD descriptor so apps can turn on notifications
  pHeartRateChar->addDescriptor(new BLE2902());

  // Start the service
  pHRService->start();

  // Configure Advertising so phones can scan and find this service
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(HEART_RATE_SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // Helps with iOS connection speed
  pAdvertising->setMinPreferred(0x12);
  
  // Start advertising
  BLEDevice::startAdvertising();
  Serial.println("Advertising started. Open a fitness app to scan for 'ESP32-Pulse-Mimic'...");
}

void loop() {
  if (deviceConnected) {
    // Mimic a fluctuating heart rate (drifts up and down between 65 and 140)
    static int direction = 1;
    currentBPM += direction * random(1, 4);
    
    if (currentBPM > 140) direction = -1;
    if (currentBPM < 65) direction = 1;

    // Build the mandatory Bluetooth SIG HRM data structure
    // Byte 0: Flags (0x00 means: Format is 8-bit BPM, Sensor Contact status not supported)
    hrmBuffer[0] = 0x00; 
    // Byte 1: The actual Heart Rate value
    hrmBuffer[1] = currentBPM;

    // Update the characteristic value and broadcast it to the connected app
    pHeartRateChar->setValue(hrmBuffer, 2);
    pHeartRateChar->notify();

    Serial.print("Simulating and Broadcasting Heart Rate: ");
    Serial.print(currentBPM);
    Serial.println(" BPM");

    delay(1000); // Send data exactly once per second
  }
}
