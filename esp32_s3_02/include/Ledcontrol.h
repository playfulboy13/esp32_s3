#ifndef LED_CONTROL_H
#define LED_CONTROL_H

#include <Arduino.h>
#include "config.h"
bool ioBlink = false;
unsigned long milOld;
int rndTemp = 0;
unsigned long lastTimePress = millis();
unsigned long blinkTime = millis();

#define ledPinWifi 6
#define ledPinRS485 7

void blinkLed(uint32_t t){
  if(millis() - blinkTime > t){
    digitalWrite(ledPinWifi, !digitalRead(ledPinWifi));
    blinkTime = millis();
  }
}

// Thêm tham số 'pin' (kiểu int hoặc uint8_t)

// -------------------------------------------------------------------
// Simple blinking function - Pestañeo para Alarmas tiempo variable
// -------------------------------------------------------------------
void blinkSingle(int speed, int _pin){
    if((milOld + speed) < millis()){
        milOld = millis();
        if(ioBlink == false){
            digitalWrite(_pin,HIGH);
            ioBlink = true;
        }
        else{
            digitalWrite(_pin,LOW);
            ioBlink = false;
        }
    }
}
// -------------------------------------------------------------------
// Parpadeo Asincrónico Tiempo On y Tiempo Off tiempo variable
// -------------------------------------------------------------------
void blinkSingleAsy(int timeHigh, int timeLow, int _pin){
    if(ioBlink == false){
        if( (milOld + timeHigh) < millis()){
            milOld = millis();
            digitalWrite(_pin,LOW);
            ioBlink = true;
        }
    }
    else{
        if((milOld + timeLow) < millis()){
            milOld = millis();
            digitalWrite(_pin,HIGH);
            ioBlink = false;            
        }
    }
}

// -------------------------------------------------------------------
// Blinking with randomised delay como para TX/RX de Datos
// -------------------------------------------------------------------
void blinkRandomSingle(int minTime, int maxTime, int _pin){
    if((milOld + rndTemp) < millis()){
        milOld = millis();
        rndTemp = random(minTime, maxTime);
        if(ioBlink == false){
            digitalWrite(_pin,HIGH);
            ioBlink = true;
        }
        else{
            digitalWrite(_pin,LOW);
            ioBlink = false;
        }
    }
}
// -------------------------------------------------------------------
// On un Led/Relay/Actuador
// -------------------------------------------------------------------
void setOnSingle(int _pin){
    digitalWrite(_pin, HIGH);       
}
// -------------------------------------------------------------------
// Off un Led/Relay/Actuador
// -------------------------------------------------------------------
void setOffSingle(int _pin){
    digitalWrite(_pin, LOW);
}
// -------------------------------------------------------------------
// On/Off un Led/Relay/Actuador segun Estados
// -------------------------------------------------------------------
void setOnOffSingle(int _pin, bool status){
    if(status){
        digitalWrite(_pin, HIGH); 
    }else{
        digitalWrite(_pin, LOW);
    }          
}

#endif