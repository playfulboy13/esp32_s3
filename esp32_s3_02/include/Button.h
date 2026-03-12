#ifndef BUTTON_CONTROL_H
#define BUTTON_CONTROL_H

#include <Arduino.h>
#include "config.h"

class ButtonControl {
private:
    uint8_t pin;
    unsigned long pressStartTime;
    bool wasPressed;
    bool isHolding;
    
public:
    ButtonControl(uint8_t buttonPin = BUTTON_PIN) : pin(buttonPin) {
        pressStartTime = 0;
        wasPressed = false;
        isHolding = false;
    }
    
    void begin() {
        pinMode(pin, INPUT_PULLUP);  // Nút nhấn chân kéo lên
        Serial.println("✓ Button initialized on GPIO" + String(pin));
    }
    
    // Kiểm tra nút nhấn giữ 5 giây
    bool checkLongPress() {
        bool currentState = digitalRead(pin) == LOW;  // LOW = đang nhấn (pullup)
        unsigned long now = millis();
        
        // Bắt đầu nhấn
        if (currentState && !wasPressed) {
            wasPressed = true;
            pressStartTime = now;
            isHolding = false;
            Serial.println("Button pressed...");
        }
        
        // Đang giữ
        if (currentState && wasPressed) {
            unsigned long holdTime = now - pressStartTime;
            
            // Báo tiến trình mỗi giây
            if (holdTime % 1000 < 50 && holdTime > 0) {
                Serial.println("Holding: " + String(holdTime / 1000) + "s / 5s");
            }
            
            // Đạt 5 giây
            if (holdTime >= BUTTON_HOLD_TIME && !isHolding) {
                isHolding = true;
                Serial.println("✓ Button held for 5 seconds!");
                return true;
            }
        }
        
        // Thả nút
        if (!currentState && wasPressed) {
            unsigned long holdTime = now - pressStartTime;
            Serial.println("Button released after " + String(holdTime) + "ms");
            wasPressed = false;
            isHolding = false;
        }
        
        return false;
    }
    
    // Kiểm tra nút nhấn đơn
    bool isPressed() {
        return digitalRead(pin) == LOW;
    }
    
    // Reset state
    void reset() {
        wasPressed = false;
        isHolding = false;
        pressStartTime = 0;
    }
};

#endif