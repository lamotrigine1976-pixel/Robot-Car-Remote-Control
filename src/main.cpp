#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

#define LEFT_JOY_X 37   
#define LEFT_JOY_Y 32   
#define RIGHT_JOY_X 38  
#define RIGHT_JOY_Y 33  
#define MODE_BUTTON 25
#define SECOND_BUTTON 26

uint8_t receiverMacAddress[] = {0xD4, 0x8C, 0x49, 0xE3, 0xAD, 0x74};
esp_now_peer_info_t peerInfo;

struct ServoData {
    int8_t base;
    int8_t shoulder;
    int8_t elbow;
    int8_t gripper;
};

struct MotorData {
    int8_t leftMotors;    
    int8_t rightMotors;   
    bool centerButton;    // Autonomous mode
    bool secondButton;    // Arm mode
    ServoData servos;
};

// Button debouncing variables
bool lastButtonState = false;
bool lastValidButtonState = false;
bool toggleState = false;
unsigned long lastDebounceTime = 0;

// Second button debouncing variables
bool lastButton2State = false;
bool lastValidButton2State = false;
bool toggle2State = false;
unsigned long lastDebounce2Time = 0;

const unsigned long debounceDelay = 50;

int leftXOffset = 0;
int leftYOffset = 0;
int rightXOffset = 0;
int rightYOffset = 0;

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
    Serial.print("Last Packet Send Status: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

void calibrateJoysticks() {
    Serial.println("Calibrating joysticks... Keep joysticks in neutral position.");
    delay(2000);

    leftXOffset = analogRead(LEFT_JOY_X);
    leftYOffset = analogRead(LEFT_JOY_Y);
    rightXOffset = analogRead(RIGHT_JOY_X);
    rightYOffset = analogRead(RIGHT_JOY_Y);

    Serial.println("Calibration complete.");
    Serial.print("Left X Offset: ");
    Serial.println(leftXOffset);
    Serial.print("Left Y Offset: ");
    Serial.println(leftYOffset);
    Serial.print("Right X Offset: ");
    Serial.println(rightXOffset);
    Serial.print("Right Y Offset: ");
    Serial.println(rightYOffset);
}

int8_t readJoystick(uint8_t pin, int offset) {
    int rawValue = analogRead(pin);
    int correctedValue = rawValue - offset;
    correctedValue = constrain(correctedValue, -2048, 2048);
    int8_t mapped = map(correctedValue, -2048, 2048, -127, 127);
    const int8_t DEADZONE = 5;
    if (abs(mapped) < DEADZONE) mapped = 0;
    return mapped;
}

bool readButton(int pin, bool &lastState, bool &lastValid, bool &toggle, unsigned long &lastTime) {
    bool currentState = !digitalRead(pin);
    
    if (currentState != lastState) {
        lastTime = millis();
    }
    
    if ((millis() - lastTime) > debounceDelay) {
        if (currentState != lastValid) {
            lastValid = currentState;
            if (currentState) {
                toggle = !toggle;
            }
        }
    }
    
    lastState = currentState;
    return toggle;
}

void updateDisplay(int leftX, int leftY, int rightX, int rightY, bool connected) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(2);  // Changed from 2 to 1 for smaller text

    tft.setCursor(0, 10);
    tft.print("Left X: ");
    tft.println(leftX);
    tft.print("Left Y: ");
    tft.println(leftY);

    tft.setCursor(0, 50);  // Adjusted vertical spacing for smaller text
    tft.print("Right X: ");
    tft.println(rightX);
    tft.print("Right Y: ");
    tft.println(rightY);

    tft.setCursor(0, 90);  // Adjusted vertical spacing for smaller text
    tft.print("ESP-NOW: ");
    tft.println(connected ? "Connected" : "Disconnected");
}

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    
    pinMode(MODE_BUTTON, INPUT_PULLUP);
    pinMode(SECOND_BUTTON, INPUT_PULLUP);

    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(2);

    calibrateJoysticks();

    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return;
    }

    esp_now_register_send_cb(OnDataSent);

    memcpy(peerInfo.peer_addr, receiverMacAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer");
        return;
    }
}

void loop() {
    MotorData motorData;
    
    int leftX = readJoystick(LEFT_JOY_X, leftXOffset);
    int leftY = readJoystick(LEFT_JOY_Y, leftYOffset);
    int rightX = readJoystick(RIGHT_JOY_X, rightXOffset);
    int rightY = readJoystick(RIGHT_JOY_Y, rightYOffset);

    motorData.secondButton = readButton(SECOND_BUTTON, lastButton2State, lastValidButton2State,
                                      toggle2State, lastDebounce2Time);
    motorData.centerButton = readButton(MODE_BUTTON, lastButtonState, lastValidButtonState, 
                                      toggleState, lastDebounceTime);

    if (motorData.secondButton) {
        // Arm mode
        motorData.servos.base = leftX;
        motorData.servos.shoulder = leftY;
        motorData.servos.elbow = rightY;
        motorData.servos.gripper = rightX;
        motorData.leftMotors = 0;
        motorData.rightMotors = 0;
    } else {
        // Drive mode
        motorData.leftMotors = leftX;
        motorData.rightMotors = rightX;
        motorData.servos.base = 0;
        motorData.servos.shoulder = 0;
        motorData.servos.elbow = 0;
        motorData.servos.gripper = 0;
    }

    Serial.printf("Mode: %s, Buttons: %d,%d\n", 
                 motorData.secondButton ? "ARM" : "DRIVE",
                 motorData.centerButton,
                 motorData.secondButton);

    if (motorData.secondButton) {
        Serial.printf("Arm - Base: %d, Shoulder: %d, Elbow: %d, Gripper: %d\n",
                     motorData.servos.base,
                     motorData.servos.shoulder,
                     motorData.servos.elbow,
                     motorData.servos.gripper);
    }

    bool isConnected = esp_now_is_peer_exist(receiverMacAddress);
    updateDisplay(leftX, leftY, rightX, rightY, isConnected);

    esp_err_t result = esp_now_send(receiverMacAddress, 
                                   (uint8_t*)&motorData, 
                                   sizeof(MotorData));

    if (result != ESP_OK) {
        Serial.println("Error sending the data");
    }

    delay(50);
}