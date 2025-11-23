#include <Arduino.h>
#include <functional>
#include "NeoLED.h"
#include "BluetoothModule/BleJsonBus.h"

// LED strip configuration
#define LED_PIN 3
#define LED_COUNT 101

// Create NeoController and NeoLoop
NeoController controller(LED_COUNT, LED_PIN, NEO_BGR + NEO_KHZ800);
NeoLoop neoLoop;

// Create BLE JSON Bus
BleJsonBus bleBus("NeoBackpack");

// Store wave animation handle
NeoAnimationHandle waveHandle;

// Test class with callback method
class TestCallback {
public:
    void onTestReceive(JsonDocument& doc) {
        Serial.println("TestCallback: Received JSON over BLE");
        
        // Log the received JSON
        if (!doc["test"].isNull()) {
            Serial.print("TestCallback: Found 'test' key with value: ");
            Serial.println(doc["test"].as<String>());
        }
    }
};

// Create test callback instance
TestCallback testCallback;

// BLE JSON receive callback
void onBleJsonReceive(JsonDocument& doc) {
    Serial.println("Received JSON over BLE");
    
    // Check if JSON contains wave color information
    if (doc[JsonKeys::Animation::Wave::COLOR].is<JsonObject>()) {
        JsonObject colorObj = doc[JsonKeys::Animation::Wave::COLOR];
        
        // Check if color object has RGB values
        if (!colorObj[JsonKeys::Color::RED].isNull() ||
            !colorObj[JsonKeys::Color::GREEN].isNull() ||
            !colorObj[JsonKeys::Color::BLUE].isNull()) {
            
            Serial.println("Updating wave RGB color");
            
            // Stop current wave animation if it's playing
            if (waveHandle.isValid()) {
                controller.stop(waveHandle);
            }
            
            // Create new wave data with updated colors
            JsonDocument waveData;
            
            // Get RGB values from JSON (default to current values if not provided)
            uint8_t r = !colorObj[JsonKeys::Color::RED].isNull() 
                ? colorObj[JsonKeys::Color::RED].as<uint8_t>() : 0;
            uint8_t g = !colorObj[JsonKeys::Color::GREEN].isNull() 
                ? colorObj[JsonKeys::Color::GREEN].as<uint8_t>() : 255;
            uint8_t b = !colorObj[JsonKeys::Color::BLUE].isNull() 
                ? colorObj[JsonKeys::Color::BLUE].as<uint8_t>() : 0;
            
            // Set color
            waveData[JsonKeys::Animation::Wave::COLOR][JsonKeys::Color::RED] = r;
            waveData[JsonKeys::Animation::Wave::COLOR][JsonKeys::Color::GREEN] = g;
            waveData[JsonKeys::Animation::Wave::COLOR][JsonKeys::Color::BLUE] = b;
            
            // Preserve other settings or use defaults
            if (!doc[JsonKeys::Animation::Wave::LENGTH].isNull()) {
                waveData[JsonKeys::Animation::Wave::LENGTH] = doc[JsonKeys::Animation::Wave::LENGTH];
            } else {
                waveData[JsonKeys::Animation::Wave::LENGTH] = 4; // Default
            }
            
            if (!doc[JsonKeys::Animation::Controls::LOOP].isNull()) {
                waveData[JsonKeys::Animation::Controls::LOOP] = doc[JsonKeys::Animation::Controls::LOOP];
            } else {
                waveData[JsonKeys::Animation::Controls::LOOP] = true; // Default
            }
            
            if (!doc[JsonKeys::Animation::Controls::PLAY_RATE].isNull()) {
                waveData[JsonKeys::Animation::Controls::PLAY_RATE] = doc[JsonKeys::Animation::Controls::PLAY_RATE];
            } else {
                waveData[JsonKeys::Animation::Controls::PLAY_RATE] = 0.25f; // Default
            }
            
            // Play new wave animation with updated colors
            waveHandle = controller.play(AnimationType::Wave, waveData);
            
            Serial.print("Wave color updated - R:");
            Serial.print(r);
            Serial.print(" G:");
            Serial.print(g);
            Serial.print(" B:");
            Serial.println(b);
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Initialize NeoLED
    neoLoop.registerController(&controller);
    neoLoop.begin();
    
    // Initialize BLE JSON Bus
    delay(1000);
    Serial.println("Initializing BLE JSON Bus");
    bleBus.start();
    bleBus.onReceive(onBleJsonReceive);
    
    // Register test callback (second callback) - using std::bind for direct member function binding
    bleBus.onReceive(std::bind(&TestCallback::onTestReceive, &testCallback, std::placeholders::_1));
    
    // Play wave animation and store handle
    // empty json
    JsonDocument data;
    waveHandle = controller.play(AnimationType::ColorFill , data);
}

void loop() {
    neoLoop.update();
    delay(5);
}