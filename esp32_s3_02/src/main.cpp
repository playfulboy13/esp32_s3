#include "Wifi_Config.h"
#include "PLCModbus.h"
#include "realtime.h"

unsigned long lastTimePrint = 0;
unsigned long lastTimeCheck = 0;

void setup() {
  Serial.begin(115200);
    wifiConfig.begin();
  Serial.println("Starting WiFi Configuration...");
  initRS485();
  initTime();
 
}
void loop() {
  int h = getCurrentHour();
  int m = getCurrentMinute();
  int s = getCurrentSecond();
  loopRS485();
  wifiConfig.run();
  handlePeriodicSync();  // Tự động sync NTP mỗi 6 giờ
  
  //Serial.println(getFullTimeString());
  
  if (millis() - lastTimeCheck > 5000) {
    lastTimeCheck = millis();
    
    // Hàm này sẽ tự kiểm tra, nếu giờ < 2025 thì mới chạy lệnh đọc RTC
    checkAndFixSystemTime(); 
    
    // In giờ ra để debug (Tùy chọn)
    
  }
  
        if (millis() - lastTimePrint > 2000) {
    lastTimePrint = millis();
        Serial.println(h);
        Serial.println(m);
        Serial.println(s);
    
  }    
  
  

  // In ra kiểm tra
  if (h != -1) {
      
  }
  if (h ==  Int_D502[0]&& m == Int_D502[1]) {
           onWebInput_coils(Setpoint_M0, Flag_M0, 7, 1, M0_Qty);
      }
  else{
                 onWebInput_coils(Setpoint_M0, Flag_M0, 7, 0, M0_Qty);

  }
}