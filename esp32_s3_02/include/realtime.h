#ifndef realtime_H
#define realtime_H

#include <Wire.h>
#include <RTClib.h>
#include <time.h>       
#include <sys/time.h>   

// ========== GLOBAL VARIABLES ==========
RTC_DS3231 rtc;
bool rtcFound = false;
unsigned long lastNTPSync = 0;

// ========== CONFIGURATION ==========
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600;        // GMT+7 (Vietnam)
const int daylightOffset_sec = 0;           // No daylight saving
const unsigned long NTP_SYNC_INTERVAL = 3600 * 1000;  // 1 hour (milliseconds)
const int NTP_SYNC_TIMEOUT = 30;            // 30 seconds timeout for NTP

// ========== VALIDATION CONSTANTS ==========
const time_t MIN_VALID_TIME = 1704067200;   // 01/01/2024 00:00:00 UTC
const time_t MAX_VALID_TIME = 2147483647;   // 19/01/2038 (32-bit limit)

// ========== HÀM 1: KHỞI ĐỘNG HỆ THỐNG ==========
/**
 * Flowchart:
 * ESP32 start
 *   ├─ Có WiFi?
 *   │   ├─ Có → Lấy NTP → set system time → ghi DS3231
 *   │   └─ Không → đọc DS3231 → set system time
 *   └─ Ready
 */
void readTimeFromRTCAndSetSystem() {
  if (!rtcFound) {
    Serial.println("  ❌ ERROR: RTC not available");
    return;
  }
  
  DateTime rtcTime = rtc.now();
  
  // Validate RTC time (check year >= 2024)
  if (rtcTime.year() < 2024) {
    Serial.println("  ⚠ WARNING: RTC time is invalid (year < 2024)");
    Serial.println("  → RTC has not been synchronized yet");
    Serial.println("  → Please connect WiFi to get correct time");
    return;
  }
  
  char timeStr[30];
  sprintf(timeStr, "%04d-%02d-%02d %02d:%02d:%02d",
          rtcTime.year(), rtcTime.month(), rtcTime.day(),
          rtcTime.hour(), rtcTime.minute(), rtcTime.second());
  
  Serial.print("  • Reading from RTC: ");
  Serial.println(timeStr);
  
  // Convert DateTime to Unix timestamp
  struct tm tm_info = {0};
  tm_info.tm_year = rtcTime.year() - 1900;
  tm_info.tm_mon = rtcTime.month() - 1;
  tm_info.tm_mday = rtcTime.day();
  tm_info.tm_hour = rtcTime.hour();
  tm_info.tm_min = rtcTime.minute();
  tm_info.tm_sec = rtcTime.second();
  tm_info.tm_isdst = -1;
  
  time_t rtc_unix_time = mktime(&tm_info);
  
  // Set system time from RTC
  struct timeval tv;
  tv.tv_sec = rtc_unix_time;
  tv.tv_usec = 0;
  settimeofday(&tv, NULL);
  
  Serial.println("  ✓ System time set from RTC");
}

void syncNTPAndUpdateRTC() {
  Serial.print("  • Connecting to NTP server: ");
  Serial.println(ntpServer);
  
  // Configure time with NTP server
  // Note: configTime sẽ tự động đồng bộ với NTP ngầm
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  // Chờ NTP cập nhật thời gian
  Serial.print("  • Waiting for NTP response: ");
  
  time_t now = time(nullptr);
  int attempts = 0;
  
  while (now < MIN_VALID_TIME && attempts < NTP_SYNC_TIMEOUT) {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
    attempts++;
  }
  
  Serial.println();
  
  // Kiểm tra xem NTP sync thành công không
  if (now >= MIN_VALID_TIME && now <= MAX_VALID_TIME) {
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    
    char timeStr[30];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    
    Serial.print("  ✓ NTP sync successful!");
    Serial.print(" Time: ");
    Serial.println(timeStr);
    
    // === UPDATE RTC WITH NTP TIME ===
    if (rtcFound) {
      rtc.adjust(DateTime(timeinfo.tm_year + 1900,
                         timeinfo.tm_mon + 1,
                         timeinfo.tm_mday,
                         timeinfo.tm_hour,
                         timeinfo.tm_min,
                         timeinfo.tm_sec));
      
      Serial.println("  ✓ RTC updated with NTP time");
    }
    
  } else {
    Serial.println("  ✗ NTP sync failed (timeout or no internet)");
    Serial.println("  → Falling back to RTC time...");
    
    if (rtcFound) {
      readTimeFromRTCAndSetSystem();
    }
  }
}

void initTime() {
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║       TIME MANAGER - INIT START       ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // Step 1: Initialize RTC I2C
  Serial.println("[Step 1] Initializing RTC DS3231 on I2C (SDA=21, SCL=22)...");
  Wire.begin(20, 21);  // SDA=21, SCL=22
  
  if (!rtc.begin()) {
    Serial.println("  ❌ ERROR: RTC DS3231 not found!");
    rtcFound = false;
  } else {
    Serial.println("  ✓ RTC DS3231 initialized successfully");
    rtcFound = true;
    
    // Check if RTC lost power
    if (rtc.lostPower()) {
      Serial.println("  ⚠ RTC lost power! Resetting to compile time temporarily...");
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  }
  
  // Step 2: Check WiFi connection
  Serial.println("\n[Step 2] Checking WiFi connection...");
  
  if (WiFi.status() == WL_CONNECTED) {
    // === PATH 1: WiFi Connected ===
    Serial.println("  ✓ WiFi is connected!");
    Serial.println("\n[Step 3] WiFi Path: Getting time from NTP server...");
    
    // Get NTP time and update both system time and RTC
    syncNTPAndUpdateRTC();
    
  } else {
    // === PATH 2: No WiFi ===
    Serial.println("  ✗ WiFi not connected");
    Serial.println("\n[Step 3] Offline Path: Reading time from RTC...");
    
    if (rtcFound) {
      readTimeFromRTCAndSetSystem();
    } else {
      Serial.println("  ❌ ERROR: Cannot get time (no WiFi and no RTC!)");
      Serial.println("  ⚠ System will wait for WiFi to get correct time...");
    }
  }
  
  Serial.println("\n════════════════════════════════════════");
  Serial.println("✓ Time initialization complete\n");
  
  lastNTPSync = millis();
}






// ========== HÀM 2: SYNC NTP VÀ CẬP NHẬT RTC ==========
/**
 * Logic:
 * - Kết nối NTP server
 * - Lấy thời gian chuẩn từ Internet
 * - Set system time (RAM)
 * - Ghi vào RTC DS3231
 */

// ========== HÀM 3: ĐỌC RTC VÀ SET SYSTEM TIME ==========
/**
 * Logic:
 * - Đọc thời gian từ RTC DS3231
 * - Kiểm tra tính hợp lệ (năm >= 2024)
 * - Set system time (RAM) từ RTC
 * - Sử dụng khi không có WiFi
 */

// ========== HÀM 4: PERIODIC SYNC (TRONG LOOP) ==========
/**
 * Gọi trong main loop để định kỳ đồng bộ NTP
 * - Mỗi 6 giờ tự động sync nếu có WiFi
 * - Cập nhật cả system time và RTC
 */
void handlePeriodicSync() {
  // Check if it's time to sync NTP
  if (WiFi.status() == WL_CONNECTED && 
      (millis() - lastNTPSync >= NTP_SYNC_INTERVAL)) {
    
    Serial.println("\n[⏱️  PERIODIC SYNC] Synchronizing time with NTP server...");
    syncNTPAndUpdateRTC();
    lastNTPSync = millis();
  }
}

// ========== HÀM 5: LẤY THỜI GIAN HIỆN TẠI (HH:MM:SS) ==========
String getTimeString() {
  struct tm timeinfo;
  
  if (!getLocalTime(&timeinfo)) {
    return "Waiting for time...";
  }
  
  char buffer[20];
  strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
  return String(buffer);
}

// ========== HÀM 6: LẤY THỜI GIAN HIỆN TẠI (YYYY-MM-DD HH:MM:SS) ==========
String getFullTimeString() {
  struct tm timeinfo;
  
  if (!getLocalTime(&timeinfo)) {
    return "Waiting for time...";
  }
  
  char buffer[30];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buffer);
}

// ========== HÀM 7: ĐỌC THỜI GIAN TỪ RTC (CHECK) ==========
String readDS3231_Time() {
  if (!rtcFound) {
    return "RTC Error";
  }
  
  DateTime now = rtc.now();
  char buffer[30];
  sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
          now.year(), now.month(), now.day(),
          now.hour(), now.minute(), now.second());
  return String(buffer);
}
bool isTimeValid() {
  time_t now = time(nullptr);
  return (now >= MIN_VALID_TIME && now <= MAX_VALID_TIME);
}
// ========== HÀM 8: IN THÔNG TIN DEBUG CHI TIẾT ==========
void printTimeDebugInfo() {
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║        TIME DEBUG INFORMATION         ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // System time (from RAM)
  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  
  Serial.print("📱 System Time (RAM): ");
  Serial.println(asctime(&timeinfo));
  
  // RTC time (from DS3231)
  if (rtcFound) {
    Serial.print("🕐 RTC Time (DS3231): ");
    Serial.println(readDS3231_Time());
  } else {
    Serial.println("🕐 RTC Time: Not available");
  }
  
  // WiFi status & next sync
  Serial.print("📡 WiFi Status: ");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✓ Connected");
    
    unsigned long timeUntilNextSync = NTP_SYNC_INTERVAL - (millis() - lastNTPSync);
    unsigned long hours = timeUntilNextSync / (3600 * 1000);
    unsigned long minutes = (timeUntilNextSync % (3600 * 1000)) / (60 * 1000);
    
    Serial.print("   └─ Next NTP sync in: ");
    Serial.print(hours);
    Serial.print("h ");
    Serial.print(minutes);
    Serial.println("m");
  } else {
    Serial.println("✗ Disconnected");
  }
  
  // RTC temperature
  if (rtcFound) {
    Serial.print("🌡 RTC Temperature: ");
    Serial.print(rtc.getTemperature());
    Serial.println("°C");
  }
  
  // Time validity
  Serial.print("✓ Time Valid: ");
  Serial.println(isTimeValid() ? "Yes" : "No");
  
  Serial.println("════════════════════════════════════════\n");
}

// ========== HÀM 9: KIỂM TRA THỜI GIAN HỢP LỆ ==========


// ========== HÀM 10: RESET RTC (NẾU CẦN THIẾT) ==========
void resetRTC() {
  if (!rtcFound) {
    Serial.println("❌ RTC not found");
    return;
  }
  
  Serial.println("⚠ Resetting RTC to compile time...");
  rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  Serial.println("✓ RTC reset complete");
}

// ========== HÀM 11: FORCE SYNC NGAY (DEBUG) ==========
void forceSyncNTP() {
  Serial.println("\n🔄 [FORCE SYNC] Synchronizing NTP immediately...");
  if (WiFi.status() == WL_CONNECTED) {
    syncNTPAndUpdateRTC();
  } else {
    Serial.println("❌ WiFi not connected, cannot sync NTP");
  }
}



// ========== HÀM 12: KIỂM TRA HỆ THỐNG VÀ CỐ GẮNG KHÔI PHỤC TỪ RTC ==========
/**
 * Logic:
 * 1. Kiểm tra giờ hệ thống (RAM).
 * 2. Nếu năm < 2025 (tức là giờ rác 1970) -> Hệ thống đang lỗi.
 * 3. Thử Khởi tạo lại kết nối I2C với DS3231 (Re-init).
 * 4. Đọc lại giờ và nạp vào RAM.
 */
void checkAndFixSystemTime() {
  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  int currentYear = timeinfo.tm_year + 1900;

  // Điều kiện lỗi: Năm < 2025
  if (currentYear < 2025) {
    Serial.println("\n[⚠️ SYSTEM TIME ERROR] Detected Year < 2025!");
    Serial.println("  → Cause: No WiFi (NTP failed) AND RTC init failed.");
    Serial.println("  → Action: Attempting to FORCE recover from RTC DS3231...");

    // BƯỚC 1: Cố gắng kết nối lại RTC (phòng trường hợp lỏng dây lúc khởi động)
    // Khởi tạo lại Wire để chắc chắn bus I2C sạch sẽ
    Wire.begin(20, 21); 
    
    if (!rtc.begin()) {
      Serial.println("  ❌ RECOVERY FAILED: Still cannot connect to DS3231.");
      return; // Vẫn không thấy RTC thì bó tay, chờ vòng loop sau thử lại
    }

    // BƯỚC 2: RTC đã kết nối, kiểm tra xem giờ trong RTC có dùng được không
    DateTime rtcTime = rtc.now();
    if (rtcTime.year() < 2025) {
       Serial.println("  ❌ RECOVERY FAILED: RTC chip is connected but has invalid time (<2025).");
       // Lúc này có thể RTC hết pin CMOS
       return;
    }

    // BƯỚC 3: Giờ RTC ngon lành -> Nạp cưỡng bức vào System Time
    // Copy logic set giờ từ hàm readTimeFromRTCAndSetSystem
    struct tm tm_info = {0};
    tm_info.tm_year = rtcTime.year() - 1900;
    tm_info.tm_mon = rtcTime.month() - 1;
    tm_info.tm_mday = rtcTime.day();
    tm_info.tm_hour = rtcTime.hour();
    tm_info.tm_min = rtcTime.minute();
    tm_info.tm_sec = rtcTime.second();
    tm_info.tm_isdst = -1;

    time_t rtc_unix_time = mktime(&tm_info);
    struct timeval tv;
    tv.tv_sec = rtc_unix_time;
    tv.tv_usec = 0;
    settimeofday(&tv, NULL);

    // Cập nhật lại biến trạng thái
    rtcFound = true; 
    
    Serial.print("  ✅ RECOVERY SUCCESS! System time restored: ");
    Serial.printf("%04d-%02d-%02d %02d:%02d:%02d\n", 
                  rtcTime.year(), rtcTime.month(), rtcTime.day(),
                  rtcTime.hour(), rtcTime.minute(), rtcTime.second());
  }
}


// --- HÀM TIỆN ÍCH: LẤY GIỜ HIỆN TẠI (0-23) ---
int getCurrentHour() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return -1; // Trả về -1 nếu lỗi
  return timeinfo.tm_hour;
}

// --- HÀM TIỆN ÍCH: LẤY PHÚT HIỆN TẠI (0-59) ---
int getCurrentMinute() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return -1;
  return timeinfo.tm_min;
}
int getCurrentSecond() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return -1;
  return timeinfo.tm_sec;
}

// --- HÀM TIỆN ÍCH: QUY ĐỔI RA "PHÚT TRONG NGÀY" (Để so sánh dễ hơn) ---
// Ví dụ: 01:30 = 90 phút. Giúp so sánh khoảng thời gian dễ hơn.
int getCurrentTotalMinutes() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return -1;
  return (timeinfo.tm_hour * 60) + timeinfo.tm_min;
}
// --- HÀM TIỆN ÍCH: LẤY THỨ TRONG TUẦN (0-6) ---
// Trả về: 0 (Chủ Nhật), 1 (Thứ 2) ... 6 (Thứ 7)
// Trả về: -1 nếu lỗi thời gian
int getCurrentDayOfWeek() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return -1;
  return timeinfo.tm_wday; 
}

// --- HÀM TIỆN ÍCH: LẤY THỨ DẠNG CHUỖI (Cho người dùng xem) ---
// Trả về chuỗi: "CN", "T2", "T3"... để hiển thị lên LCD hoặc Web
String getCurrentDayString() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return "Lỗi";
  
  switch(timeinfo.tm_wday) {
    case 0: return "CN";
    case 1: return "T2";
    case 2: return "T3";
    case 3: return "T4";
    case 4: return "T5";
    case 5: return "T6";
    case 6: return "T7";
    default: return "?";
  }
}

#endif