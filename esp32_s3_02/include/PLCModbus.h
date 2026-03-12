#ifndef PLCMODBUS_H
#define PLCMODBUS_H

#include <ModbusMaster.h>
#include <HardwareSerial.h>
#include "LEDCONTROL.H" // Đảm bảo file này tồn tại và đúng

// --- CẤU HÌNH PHẦN CỨNG ---
#define RX_PIN 17
#define TX_PIN 16
#define MAX485_DE_RE 18
#define SLAVE_ID 1
#define MODBUS_BAUD 38400
#define MAX_RETRY 3
#define RETRY_DELAY 50


//khai báo biến debug
unsigned long lastPrintTime = 0;
const unsigned long printInterval = 3000; // 3 giây

// --- KHAI BÁO DỮ LIỆU ---
// 1. Khối Float 1
uint16_t D1000_Addr = 1000;
#define D1000_Qty 40  // Dùng define cho kích thước cố định để an toàn
int16_t  Raw_D1000[D1000_Qty];
float    Real_D1000[D1000_Qty / 2];
float    Setpoint_D1000[D1000_Qty/2];
bool     Flag_D1000[D1000_Qty/2];

uint16_t D1040_Addr = 1040;
#define D1040_Qty 40  // Dùng define cho kích thước cố định để an toàn
int16_t  Raw_D1040[D1040_Qty];
float    Real_D1040[D1040_Qty / 2];
float    Setpoint_D1040[D1040_Qty/2];
bool     Flag_D1040[D1040_Qty/2];

// 2. Khối Float 2
uint16_t D1320_Addr = 1320;
#define D1320_Qty 60
int16_t  Raw_D1320[D1320_Qty];
float    Real_D1320[D1320_Qty / 2];
float    Setpoint_D1320[D1320_Qty/2];
bool     Flag_D1320[D1320_Qty/2];


// 3. Khối Int
uint16_t D502_Addr = 502;
#define D502_Qty 8
int16_t  Int_D502[D502_Qty];
int16_t  Setpoint_D502[D502_Qty];
bool     Flag_D502[D502_Qty];


// 4. Khối Coils
uint16_t M0_Addr = 0;
#define M0_Qty 20
bool     Real_M0[M0_Qty];
bool    Setpoint_M0[M0_Qty];
bool     Flag_M0[M0_Qty];


uint16_t M112_Addr = 112;
#define M112_Qty 38
bool     Real_M112[M112_Qty];
bool    Setpoint_M112[M112_Qty];
bool     Flag_M112[M112_Qty];

uint16_t M616_Addr = 616;
#define M616_Qty 50
bool     Real_M616[M616_Qty];
bool    Setpoint_M616[M616_Qty];
bool     Flag_M616[M616_Qty];

// --- KHỞI TẠO ĐỐI TƯỢNG ---
ModbusMaster modbus;
HardwareSerial RS485Serial(1);

unsigned long lastReadTime = 0;
const unsigned long readInterval = 1000;

// --- HÀM CALLBACK RS485 ---
void preTransmission() {
  digitalWrite(MAX485_DE_RE, HIGH);
  delayMicroseconds(100);
}

void postTransmission() {
  delayMicroseconds(100);
  digitalWrite(MAX485_DE_RE, LOW);
}

// --- HÀM CHUYỂN ĐỔI ---
inline float regsToFloat_CDAB(const int16_t* regs, uint16_t index) {
  uint32_t raw = ((uint32_t)(uint16_t)regs[index + 1] << 16) |
                 (uint32_t)(uint16_t)regs[index];
  float value;
  memcpy(&value, &raw, sizeof(value));
  return value;
}

// --- HÀM ĐỌC THANH GHI (REGISTERS) ---
bool readRegs_Wrapper(uint16_t addr, uint16_t qty, int16_t* dest, uint16_t maxDestSize) {
  if (qty > maxDestSize) return false; // An toàn bộ nhớ

  uint8_t result = modbus.readHoldingRegisters(addr, qty);
  if (result == modbus.ku8MBSuccess) {
    for (uint16_t i = 0; i < qty; i++) {
      dest[i] = modbus.getResponseBuffer(i);
    }
    return true;
  } else {
    Serial.printf("Lỗi đọc D%d! Mã lỗi: 0x%02X\n", addr, result);
    return false;
  }
}

// --- HÀM ĐỌC BIT (COILS) ---
bool readCoils_Wrapper(uint16_t addr, uint16_t qty, bool* dest, uint16_t maxDestSize) {
  if (qty > maxDestSize) return false;

  uint8_t result = modbus.readCoils(addr, qty);
  if (result == modbus.ku8MBSuccess) {
    for (uint16_t i = 0; i < qty; i++) {
      uint16_t wordIndex = i / 16;
      uint8_t  bitIndex  = i % 16;
      dest[i] = (modbus.getResponseBuffer(wordIndex) >> bitIndex) & 0x01;
    }
    return true;
  } else {
    Serial.printf("Lỗi đọc M%d! Mã lỗi: 0x%02X\n", addr, result);
    return false;
  }
}

// Hàm nhận input cho số thực (Float)
// Tham số 1: Mảng chứa giá trị cài đặt (Ví dụ: Setpoint_D1000)
// Tham số 2: Mảng cờ báo hiệu (Ví dụ: Flag_D1000)
// Tham số 3: Vị trí cần sửa
// Tham số 4: Giá trị mới
// Thêm tham số maxSize (Kích thước mảng)
void onWebInput_float(float* arrSetpoint, bool* arrFlag, int index, float newValue, int Size) {
    
    int maxSize=Size/2;// 1. Tự kiểm tra an toàn bên trong hàm
    if (index < 0 || index >= maxSize) {
        Serial.printf("LỖI: Index %d vượt quá kích thước mảng (%d)!\n", index, maxSize);
        return; // Thoát ngay, không cho ghi
    }

    // 2. Nếu an toàn thì mới ghi
    arrSetpoint[index] = newValue; 
    arrFlag[index] = true;         
    Serial.printf("Web Update [%d] = %.2f\n", index, newValue);
}
void onWebInput_int(int16_t* arrSetpoint, bool* arrFlag, int index, int newValue, int Size) {

   
    if (index < 0 || index >= Size) {
        Serial.printf("LỖI: Index %d vượt quá kích thước mảng (%d)!\n", index, Size);
        return; // Thoát ngay, không cho ghi
    }

    // 2. Nếu an toàn thì mới ghi
    arrSetpoint[index] = newValue; 
    arrFlag[index] = true;         
    Serial.printf("Web Update [%d] = %d\n", index, newValue);
}
void onWebInput_coils(bool* arrSetpoint, bool* arrFlag, int index, bool newValue, int Size) {

   
    if (index < 0 || index >= Size) {
        Serial.printf("LỖI: Index %d vượt quá kích thước mảng (%d)!\n", index, Size);
        return; // Thoát ngay, không cho ghi
    }

    // 2. Nếu an toàn thì mới ghi
    arrSetpoint[index] = newValue; 
    arrFlag[index] = true;         
    Serial.printf("Web Update [%d] = %d\n", index, newValue);
}
// --- HÀM GHI FLOAT (CDAB) CÓ RETRY ---
uint8_t WriteFloat_CDAB(uint16_t addr, float value) {
  uint32_t raw;
  memcpy(&raw, &value, sizeof(value));
  
  uint16_t lowWord = raw & 0xFFFF;
  uint16_t highWord = raw >> 16;
  
  uint8_t result;
  
  // Vòng lặp thử lại
  for (int i = 0; i < MAX_RETRY; i++) {
    modbus.clearTransmitBuffer();
    modbus.setTransmitBuffer(0, lowWord);
    modbus.setTransmitBuffer(1, highWord);
    
    result = modbus.writeMultipleRegisters(addr, 2);
    
    // Nếu thành công thì thoát ngay
    if (result == modbus.ku8MBSuccess) {
      if (i > 0) Serial.printf("Ghi Float OK sau %d lần thử lại!\n", i);
      return result; 
    }
    
    // Nếu thất bại, in lỗi và chờ chút rồi thử lại
    Serial.printf("Lỗi ghi Float (lần %d/%d). Mã lỗi: 0x%02X. Thử lại...\n", i + 1, MAX_RETRY, result);
    delay(RETRY_DELAY);
  }

  return result; // Trả về mã lỗi cuối cùng nếu hết 3 lần vẫn fail
}

// --- HÀM GHI SỐ NGUYÊN (INT) CÓ RETRY ---
uint8_t WriteWord(uint16_t addr, int16_t value) {
  uint8_t result;
  for (int i = 0; i < MAX_RETRY; i++) {
    result = modbus.writeSingleRegister(addr, value);
    
    if (result == modbus.ku8MBSuccess) {
      if (i > 0) Serial.printf("Ghi Int OK sau %d lần thử lại!\n", i);
      return result;
    }
    
    Serial.printf("Lỗi ghi Int (lần %d/%d). Mã lỗi: 0x%02X\n", i + 1, MAX_RETRY, result);
    delay(RETRY_DELAY);
  }
  return result;
}

// --- HÀM GHI COIL CÓ RETRY ---
uint8_t WriteCoil(uint16_t addr, bool state) {
  uint8_t result;
  for (int i = 0; i < MAX_RETRY; i++) {
    result = modbus.writeSingleCoil(addr, state ? 1 : 0);
    
    if (result == modbus.ku8MBSuccess) {
      if (i > 0) Serial.printf("Ghi Coil OK sau %d lần thử lại!\n", i);
      return result;
    }
    
    Serial.printf("Lỗi ghi Coil (lần %d/%d). Mã lỗi: 0x%02X\n", i + 1, MAX_RETRY, result);
    delay(RETRY_DELAY);
  }
  return result;
}

void checkSerialCommand() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    char type = cmd.charAt(0); // 'f' = float, 'i' = int, 'c' = coil
    
    // Tách chuỗi cơ bản (Ví dụ đơn giản)
    int firstSpace = cmd.indexOf(' ');
    int secondSpace = cmd.lastIndexOf(' ');
    
    if (firstSpace > 0 && secondSpace > firstSpace) {
      int index = cmd.substring(firstSpace + 1, secondSpace).toInt();
      float value = cmd.substring(secondSpace + 1).toFloat();
      
      if (type == 'f') {
        Serial.printf("--- TEST: Ghi Float D1000[%d] = %.2f ---\n", index, value);
        // GỌI HÀM CỦA BẠN Ở ĐÂY
        onWebInput_float(Setpoint_D1000, Flag_D1000, index, value, D1000_Qty); 
      }
      else if (type == 'i') {
        Serial.printf("--- TEST: Ghi Int D502[%d] = %d ---\n", index, (int)value);
        // GỌI HÀM CỦA BẠN Ở ĐÂY
        onWebInput_int(Setpoint_D502, Flag_D502, index, (int)value, D502_Qty);
      }
      else if (type == 'c') {
        bool bitValue = ((int)value > 0) ? true : false; // Nếu nhập > 0 là True, bằng 0 là False
        
        Serial.printf("--- TEST: Ghi Coil M0[%d] = %d ---\n", index, bitValue);
        
        // Gọi hàm xử lý Coil cho M0
        onWebInput_coils(Setpoint_M0, Flag_M0, index, bitValue, M0_Qty);
      }
    }
  }
}



// --- SETUP ---
void initRS485() {
  Serial.begin(115200);
  
  // Config LED (Giả sử các chân này đúng trong LED_CONTROL.H)
  
  pinMode(ledPinRS485, OUTPUT);
  
  pinMode(MAX485_DE_RE, OUTPUT);
  digitalWrite(MAX485_DE_RE, LOW);

  RS485Serial.begin(MODBUS_BAUD, SERIAL_8N1, RX_PIN, TX_PIN);
  modbus.begin(SLAVE_ID, RS485Serial);
  
  modbus.preTransmission(preTransmission);
  modbus.postTransmission(postTransmission);

  Serial.println("--- System Ready ---");
  delay(1000);
  
}

// --- LOOP ---
void loopRS485() {
      // =================================================================
  // PHẦN 1: ƯU TIÊN GHI (WRITE PRIORITY)
  // Quét qua các cờ (Flag), nếu thấy cái nào bật -> GHI NGAY -> Thoát Loop
  // =================================================================

  // 1.1 Kiểm tra và Ghi khối D1000 (Float)
  for (int i = 0; i < (D1000_Qty/2); i++) {
    if (Flag_D1000[i]) {
      uint16_t addr = D1000_Addr + (i * 2); // Float cách nhau 2 đơn vị
      uint8_t res = WriteFloat_CDAB(addr, Setpoint_D1000[i]);
      
      if (res == modbus.ku8MBSuccess) {
         // Ghi thành công
         Real_D1000[i] = Setpoint_D1000[i]; 
      } else {
         // Ghi thất bại hoàn toàn sau 3 lần
         Serial.printf("GHI THẤT BẠI D%d !!!\n", addr);
         // Tùy chọn: Có thể giữ Flag = true để lần sau thử tiếp, 
         // nhưng cẩn thận sẽ làm chậm hệ thống.
      }
      Flag_D1000[i] = false; // Tắt cờ
     
     // delay(20);
       return; // Thoát ngay để đảm bảo ưu tiên
    }
  }
for (int i = 0; i < (D1040_Qty/2); i++) {
    if (Flag_D1040[i]) {
      uint16_t addr = D1040_Addr + (i * 2); // Float cách nhau 2 đơn vị
      uint8_t res = WriteFloat_CDAB(addr, Setpoint_D1040[i]);

      if (res == modbus.ku8MBSuccess) {
         // Ghi thành công
         Real_D1040[i] = Setpoint_D1040[i];
      } else {
         // Ghi thất bại hoàn toàn sau 3 lần
         Serial.printf("GHI THẤT BẠI D%d !!!\n", addr);
         // Tùy chọn: Có thể giữ Flag = true để lần sau thử tiếp, 
         // nhưng cẩn thận sẽ làm chậm hệ thống.
      }
      Flag_D1040[i] = false; // Tắt cờ

     // delay(20); 
      return; // Thoát ngay để đảm bảo ưu tiên
    }
  }
  // 1.2 Kiểm tra và Ghi khối D1320 (Float)
  for (int i = 0; i < (D1320_Qty/2); i++) {
    if (Flag_D1320[i]) {
      uint16_t addr = D1320_Addr + (i * 2);
      uint8_t res = WriteFloat_CDAB(addr, Setpoint_D1320[i]);
      if (res == modbus.ku8MBSuccess) {
         // Ghi thành công
         Real_D1320[i] = Setpoint_D1320[i];
      } else {
         // Ghi thất bại hoàn toàn sau 3 lần
         Serial.printf("GHI THẤT BẠI D%d !!!\n", addr);
         // Tùy chọn: Có thể giữ Flag = true để lần sau thử tiếp,
         // nhưng cẩn thận sẽ làm chậm hệ thống.
      }
      Flag_D1320[i] = false;
     
     // delay(20); 
      return;
    }
  }

  // 1.3 Kiểm tra và Ghi khối D503 (Int)
  for (int i = 0; i < D502_Qty; i++) {
    if (Flag_D502[i]) {
      uint16_t addr = D502_Addr + i;
      uint8_t res = WriteWord(addr, Setpoint_D502[i]);
      if (res == modbus.ku8MBSuccess) {
         // Ghi thành công
         Int_D502[i] = Setpoint_D502[i];
      } else {
         // Ghi thất bại hoàn toàn sau 3 lần
         Serial.printf("GHI THẤT BẠI D%d !!!\n", addr);
         // Tùy chọn: Có thể giữ Flag = true để lần sau thử tiếp,
         // nhưng cẩn thận sẽ làm chậm hệ thống.
      }
      Flag_D502[i] = false;
      
     // delay(20);
       return;
    }
  }

  // 1.4 Kiểm tra và Ghi khối Coil (M0, M112, M616)
  // --- M0 ---
  for (int i = 0; i < M0_Qty; i++) {
    if (Flag_M0[i]) {
      uint16_t addr = M0_Addr + i; // Coils địa chỉ tăng 1 đơn vị
      
      // Gọi hàm ghi Coil có cơ chế Retry
      uint8_t res = WriteCoil(addr, Setpoint_M0[i]);
      
      if (res == modbus.ku8MBSuccess) {
          Real_M0[i] = Setpoint_M0[i];
         Serial.printf("Update Coil M%d OK: %d\n", addr, Real_M0[i]);
      } else {
         Serial.printf("LỖI GHI COIL M%d !!!\n", addr);
      }
      Flag_M0[i] = false;
     
      //delay(20);
       return;
    }
  }
  // --- M112 ---
  for (int i = 0; i < M112_Qty; i++) {
    if (Flag_M112[i]) {
      uint16_t addr = M112_Addr + i; // Coils địa chỉ tăng 1 đơn vị
      
      // Gọi hàm ghi Coil có cơ chế Retry
      uint8_t res = WriteCoil(addr, Setpoint_M112[i]);
      
      if (res == modbus.ku8MBSuccess) {
          Real_M112[i] = Setpoint_M112[i];
         Serial.printf("Update Coil M%d OK: %d\n", addr, Real_M112[i]);
      } else {
         Serial.printf("LỖI GHI COIL M%d !!!\n", addr);
      }
      Flag_M112[i] = false;
     
    //  delay(20); 
      return;
    }
  }
  // --- M616 ---
  for (int i = 0; i < M616_Qty; i++) {
    if (Flag_M616[i]) {
     uint16_t addr = M616_Addr + i; // Coils địa chỉ tăng 1 đơn vị
      
      // Gọi hàm ghi Coil có cơ chế Retry
      uint8_t res = WriteCoil(addr, Setpoint_M616[i]);
      
      if (res == modbus.ku8MBSuccess) {
          Real_M616[i] = Setpoint_M616[i];
         Serial.printf("Update Coil M%d OK: %d\n", addr, Real_M616[i]);
      } else {
         Serial.printf("LỖI GHI COIL M%d !!!\n", addr);
      }
      Flag_M616[i] = false;
     
      //delay(20); 
      return;
    }
  }



  // Chỉ dùng 1 timer duy nhất cho việc đọc
  if (millis() - lastReadTime > readInterval) {
    lastReadTime = millis();
    
    bool anySuccess = false; // Biến cờ để kiểm tra kết nối tổng thể

    // 1. ĐỌC D1000 - D1079
    if (readRegs_Wrapper(D1000_Addr, D1000_Qty, Raw_D1000, D1000_Qty)) {
      anySuccess = true;
      // Chuyển đổi sang Float
      for (int i = 0; i < (D1000_Qty / 2); i++) {
        Real_D1000[i] = regsToFloat_CDAB(Raw_D1000, i * 2);
      }
       // Chỉ in 1 lần sau khi loop xong
    }
    //delay(10); // Nghỉ nhẹ
    if (readRegs_Wrapper(D1040_Addr, D1040_Qty, Raw_D1040, D1040_Qty)) {
      anySuccess = true;
      // Chuyển đổi sang Float
      for (int i = 0; i < (D1040_Qty / 2); i++) {
        Real_D1040[i] = regsToFloat_CDAB(Raw_D1040, i * 2);
      }
      ; // Chỉ in 1 lần sau khi loop xong
    }
   // delay(10); // Nghỉ nhẹ


    // 2. ĐỌC D1320 - D1379
    if (readRegs_Wrapper(D1320_Addr, D1320_Qty, Raw_D1320, D1320_Qty)) {
      anySuccess = true;
      for (int i = 0; i < (D1320_Qty / 2); i++) {
        Real_D1320[i] = regsToFloat_CDAB(Raw_D1320, i * 2);
      }
      
    }
    //delay(10);

    // 3. ĐỌC D502 - D503
    if (readRegs_Wrapper(D502_Addr, D502_Qty, Int_D502, D502_Qty)) {
       anySuccess = true;
    }
   // delay(10);

    // 4. ĐỌC COILS
    if (readCoils_Wrapper(M0_Addr, M0_Qty, Real_M0, M0_Qty)) anySuccess = true;
    //delay(10);
    
    if (readCoils_Wrapper(M112_Addr, M112_Qty, Real_M112, M112_Qty)) anySuccess = true;
   // delay(10);
    
    if (readCoils_Wrapper(M616_Addr, M616_Qty, Real_M616, M616_Qty)) anySuccess = true;


    // --- XỬ LÝ ĐÈN TRẠNG THÁI RS485 ---
    // Thay vì checkconnect riêng, ta dựa vào kết quả đọc thực tế
    if (anySuccess) {
       setOnSingle(ledPinRS485); // Sáng đèn nếu đọc được ít nhất 1 gói
    } else {
       setOffSingle(ledPinRS485); // Tắt đèn nếu lỗi toàn bộ
       Serial.println("Mất kết nối Modbus!");
    }
    // =================================================================
  // PHẦN 3: IN DEBUG D1000 (3 GIÂY / LẦN) - THEO YÊU CẦU CỦA BẠN
  ///=================================================================
  if (millis() - lastPrintTime > printInterval) {
    lastPrintTime = millis();
    Serial.println("\n--- [DEBUG] GIÁ TRỊ D1000 - D1038 ---");
    
    for (int i = 0; i < 20; i++) {
      // Kiểm tra an toàn để không vượt quá kích thước mảng M0_Qty
      if (i >= M0_Qty) break; 
      
      uint16_t currentAddr = M0_Addr + i;
      
      // In ra dạng: [M0: 1]  [M1: 0] ...
      // Dùng %d để in số nguyên (0 hoặc 1)
      Serial.printf("[M%d: %d]  ", currentAddr, Real_M0[i]);
      
      // Cứ 5 bit thì xuống dòng 1 lần cho dễ nhìn
      if ((i + 1) % 5 == 0) Serial.println();
    }
    Serial.println("----------------------------------------");
  }
    
   
  }
 checkSerialCommand();
}
#endif