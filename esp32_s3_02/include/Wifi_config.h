#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include <Preferences.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>     // ✅ Thêm DNS Server
#include <Ticker.h>
#include "Ledcontrol.h"

WebServer webServer(80);
DNSServer dnsServer;       // ✅ DNS Server để bắt mọi domain
Ticker blinker;
Preferences preferences;

String ssid;
String password;

#define btnPin 8
#define PUSHTIME 5000
#define WIFI_TIMEOUT 15000
#define PREF_NAMESPACE "wifi_config"
#define DNS_PORT 53   
unsigned long lastWifiCheck = 0  ;   // ✅ Cổng DNS chuẩn
RTC_NOINIT_ATTR int bootMode;


int wifiMode; // 0:Config mode, 1:Connected, 2:Disconnected

const char html[] PROGMEM = R"html( 
<!DOCTYPE html>
<html>
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 WiFi Setup</title>
    <style type="text/css">
      *{margin: 0; padding: 0; box-sizing: border-box;}
      body{
        display: flex;
        justify-content: center;
        align-items: center;
        min-height: 100vh;
        font-family: Arial, sans-serif;
        background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      }
      .container{
        background: white;
        padding: 30px;
        border-radius: 10px;
        box-shadow: 0 10px 30px rgba(0,0,0,0.3);
        width: 90%;
        max-width: 400px;
      }
      h3{text-align: center; margin-bottom: 20px; color: #333;}
      label{font-size: 16px; color: #555; font-weight: bold;}
      input, select{
        width: 100%;
        height: 40px;
        margin: 10px 0;
        padding: 0 10px;
        font-size: 16px;
        border: 2px solid #ddd;
        border-radius: 5px;
      }
      input:focus, select:focus{
        outline: none;
        border-color: #667eea;
      }
      button{
        width: 48%;
        height: 45px;
        margin-top: 15px;
        border: none;
        border-radius: 5px;
        font-size: 16px;
        font-weight: bold;
        cursor: pointer;
        transition: all 0.3s;
      }
      button:hover{transform: translateY(-2px); box-shadow: 0 5px 15px rgba(0,0,0,0.2);}
      .btn-save{background: #4CAF50; color: white;}
      .btn-restart{background: #ff5252; color: white; margin-left: 4%;}
      #status{
        margin-top: 20px;
        padding: 15px;
        border-radius: 5px;
        display: none;
        text-align: center;
        font-weight: bold;
      }
      .success{background-color: #4CAF50; color: white;}
      .error{background-color: #f44336; color: white;}
      .info{background-color: #2196F3; color: white;}
      #info{text-align: center; color: #666; margin-bottom: 15px;}
    </style>
</head>
<body>
  <div class="container">
    <h3>🔧 ESP32 WiFi Setup</h3>
    <p id="info">Scanning WiFi networks...</p>
    
    <label>WiFi Network:</label>
    <select id="ssid">
      <option>Loading...</option>
    </select>
    
    <label>Password:</label>
    <input id="password" type="password" placeholder="Enter WiFi password">

    <button class="btn-save" onclick="saveWifi()">💾 SAVE & TEST</button>
    <button class="btn-restart" onclick="reStart()">🔄 RESTART</button>
    
    <div id="status"></div>
  </div>
  
  <script type="text/javascript">
    window.onload = function(){
      scanWifi();
    }
    
    var xhttp = new XMLHttpRequest();
    
    function showStatus(message, type){
      var status = document.getElementById("status");
      status.innerHTML = message;
      status.className = type;
      status.style.display = "block";
    }
    
    function scanWifi(){
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4 && xhttp.status == 200){
          try{
            var obj = JSON.parse(xhttp.responseText);
            document.getElementById("info").innerHTML = "✅ Found " + obj.length + " networks";
            
            var select = document.getElementById("ssid");
            select.innerHTML = '<option value="">-- Select WiFi --</option>';
            
            for(var i = 0; i < obj.length; i++){
              select[select.length] = new Option(obj[i], obj[i]);
            }
          } catch(e){
            document.getElementById("info").innerHTML = "⚠️ Scan error";
          }
        }
      }
      xhttp.open("GET", "/scanWifi", true);
      xhttp.send();
    }
    
    function saveWifi(){
      var ssid = document.getElementById("ssid").value;
      var pass = document.getElementById("password").value;
      
      if(!ssid || ssid == "-- Select WiFi --"){
        showStatus("⚠️ Please select a WiFi network!", "error");
        return;
      }
      
      showStatus("🔄 Testing connection... (15s timeout)", "info");
      
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4){
          if(xhttp.status == 200){
            try{
              var result = JSON.parse(xhttp.responseText);
              
              if(result.success){
                showStatus("✅ " + result.message, "success");
                setTimeout(function(){
                  showStatus("🔄 Restarting ESP32...", "info");
                }, 2000);
              } else {
                showStatus("❌ " + result.message, "error");
              }
            } catch(e){
              showStatus("❌ Response error", "error");
            }
          } else {
            showStatus("❌ Connection error!", "error");
          }
        }
      }
      
      xhttp.open("GET", "/saveWifi?ssid=" + encodeURIComponent(ssid) + "&pass=" + encodeURIComponent(pass), true);
      xhttp.send();
    }
    
    function reStart(){
      if(confirm("Restart ESP32 now?")){
        showStatus("🔄 Restarting...", "info");
        xhttp.open("GET", "/reStart", true);
        xhttp.send();
      }
    }
  </script>
</body>
</html>
)html";



void ledControl(){
  if(digitalRead(btnPin) == LOW){
    if(millis() - lastTimePress < PUSHTIME){
      blinkLed(1000);
    } else {
      blinkLed(50);
    }
  } else {
    if(wifiMode == 0){
      blinkLed(50);
    } else if(wifiMode == 1){
      setOnSingle(ledPinWifi);
    } else if(wifiMode == 2){
      blinkSingleAsy(100, 3000, ledPinWifi);
    }
  }
}

void WiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case SYSTEM_EVENT_STA_GOT_IP:
      Serial.println("✓ Connected to WiFi");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      wifiMode = 1;
      break;
    case SYSTEM_EVENT_STA_DISCONNECTED:
      Serial.println("✗ Disconnected from WiFi");
      wifiMode = 2;
      //WiFi.begin(ssid, password);
      break;
    default:
      break;
  }
}

void setupWifi(){
  if(ssid != ""){
    Serial.println("→ Connecting to WiFi: " + ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    WiFi.onEvent(WiFiEvent);
  } else {
    Serial.println("→ Creating ESP32 Access Point...");
    WiFi.mode(WIFI_AP);
    uint8_t macAddr[6];
    WiFi.softAPmacAddress(macAddr);
    String ssid_ap = "ESP32-" + String(macAddr[4], HEX) + String(macAddr[5], HEX);
    String password_ap="25071995";
    ssid_ap.toUpperCase();
    
    // ✅ Cấu hình AP với IP cố định
    WiFi.softAPConfig(
      IPAddress(192, 168, 4, 1),   // IP của ESP32
      IPAddress(192, 168, 4, 1),   // Gateway
      IPAddress(255, 255, 255, 0)  // Subnet mask
    );
    
    WiFi.softAP(ssid_ap.c_str(), password_ap.c_str());
    
    Serial.println("✓ AP Name: " + ssid_ap);
    Serial.println("✓ IP Address: " + WiFi.softAPIP().toString());
    Serial.println("✓ Captive Portal Active");
    
    wifiMode = 0;
  }
}

bool testWifiConnection(String test_ssid, String test_password) {
  Serial.println("\n🔍 Testing WiFi connection...");
  Serial.println("  SSID: " + test_ssid);
  
  WiFi.disconnect();
  delay(100);
  
  WiFi.begin(test_ssid.c_str(), test_password.c_str());
  
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < WIFI_TIMEOUT) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✅ Connection successful!");
    Serial.println("   IP: " + WiFi.localIP().toString());
    return true;
  } else {
    Serial.println("❌ Connection failed!");
    Serial.println("   Status: " + String(WiFi.status()));
    
    WiFi.disconnect();
    delay(100);
    if(ssid != "") {
      Serial.println("↩️  Restoring previous WiFi: " + ssid);
      WiFi.begin(ssid.c_str(), password.c_str());
    }
    return false;
  }
}

void setupWebServer(){
  // ✅ Bắt MỌI request (captive portal)
  webServer.onNotFound([]{
    Serial.println("→ Captive portal redirect: " + webServer.uri());
    webServer.send(200, "text/html", html);
  });
  
  // ✅ Route chính
  webServer.on("/", []{
    Serial.println("→ Root access");
    webServer.send(200, "text/html", html);
  });
  
  // ✅ Các route cần thiết cho captive portal detection
  webServer.on("/generate_204", []{  // Android
    webServer.send(204);
  });
  
  webServer.on("/hotspot-detect.html", []{  // iOS/macOS
    webServer.send(200, "text/html", html);
  });
  
  webServer.on("/canonical.html", []{  // Firefox
    webServer.send(200, "text/html", html);
  });
  
  webServer.on("/success.txt", []{  // Windows
    webServer.send(200, "text/plain", "success");
  });
  
  webServer.on("/ncsi.txt", []{  // Windows
    webServer.send(200, "text/plain", "Microsoft NCSI");
  });
  
  // ✅ API endpoints
  webServer.on("/scanWifi", []{
    Serial.println("→ Scanning WiFi networks...");
    int wifi_nets = WiFi.scanNetworks(false, true);
    Serial.println("Found " + String(wifi_nets) + " networks");
    
    if (wifi_nets <= 0) {
      webServer.send(200, "application/json", "[]");
      return;
    }
    
    JsonDocument doc;
    for(int i = 0; i < wifi_nets && i < 15; ++i) {
      String ssid_name = WiFi.SSID(i);
      if(ssid_name.length() > 0){  // Bỏ qua SSID rỗng
        Serial.println("  " + String(i+1) + ": " + ssid_name + " (" + String(WiFi.RSSI(i)) + " dBm)");
        doc.add(ssid_name);
      }
    }
    
    String wifiList;
    serializeJson(doc, wifiList);
    webServer.sendHeader("Cache-Control", "no-cache");
    webServer.send(200, "application/json", wifiList);
    WiFi.scanDelete();
    Serial.println("✓ Scan response sent");
  });
  
  webServer.on("/saveWifi", []{
    String ssid_new = webServer.arg("ssid");
    String password_new = webServer.arg("pass");
    
    Serial.println("\n💾 New WiFi credentials received:");
    Serial.println("  SSID: " + ssid_new);
    Serial.println("  PASS: " + String(password_new.length()) + " characters");
    
    bool connectionSuccess = testWifiConnection(ssid_new, password_new);
    
    JsonDocument response;
    
    if (connectionSuccess) {
      Serial.println("\n💾 Saving new WiFi credentials...");
      preferences.begin(PREF_NAMESPACE, false);
      preferences.putString("ssid", ssid_new);
      preferences.putString("password", password_new);
      preferences.end();
      
      ssid = ssid_new;
      password = password_new;
      
      Serial.println("✅ WiFi saved successfully!");
      response["success"] = true;
      response["message"] = "Connected successfully! WiFi saved. Restarting...";
      
      String jsonResponse;
      serializeJson(response, jsonResponse);
      webServer.send(200, "application/json", jsonResponse);
      
      delay(3000);
      ESP.restart();
      
    } else {
      Serial.println("⚠️  WiFi NOT saved (connection failed)");
      Serial.println("✓  Previous WiFi credentials preserved");
      
      response["success"] = false;
      response["message"] = "Connection failed! Check password. Old WiFi preserved.";
      
      String jsonResponse;
      serializeJson(response, jsonResponse);
      webServer.send(200, "application/json", jsonResponse);
    }
  });
  
  webServer.on("/reStart", []{
    webServer.send(200, "text/plain", "ESP32 is restarting...");
    delay(2000);
    ESP.restart();
  });
  
  webServer.begin();
  Serial.println("✓ Web Server started on port 80");
}

void checkButton(){
  static bool warningShown = false;
  
  if(digitalRead(btnPin) == LOW){
    unsigned long holdTime = millis() - lastTimePress;
    
    if(!warningShown){
      //Serial.println("⚠️  Button pressed! Hold for 5s to RESET WiFi config...");
      warningShown = true;
    }
    
    if(holdTime > 1000 && holdTime % 1000 < 100){
      Serial.println("  " + String(holdTime / 1000) + "s / 5s");
    }
    
    if(holdTime > PUSHTIME){
      Serial.println("🔥 RESETTING WiFi Configuration...");
      
      // ✅ THAY ĐỔI: Đánh dấu mã số đặc biệt (ví dụ 12345) vào RTC
         bootMode = 12345;
      // preferences.begin(PREF_NAMESPACE, false);
      // preferences.remove("ssid");
      // preferences.remove("password");
      // preferences.end();
      
      for(int i = 0; i < 5; i++){
        digitalWrite(ledPinWifi, HIGH);
        delay(100);
        digitalWrite(ledPinWifi, LOW);
        delay(100);
      }
      
      Serial.println("✓ WiFi config erased! Restarting...");
      delay(1000);
      ESP.restart();
    }
    
    delay(100);
  } else {
    lastTimePress = millis();
    warningShown = false;
  }
}

class Config {
public:
  void begin(){
    pinMode(ledPinWifi, OUTPUT);
    pinMode(btnPin, INPUT_PULLUP);
    blinker.attach_ms(50, ledControl);
    
    preferences.begin(PREF_NAMESPACE, true);
    ssid = preferences.getString("ssid", "");
    password = preferences.getString("password", "");
    preferences.end();
    bool forceAP = false;

    // ✅ KIỂM TRA: Có phải vừa nhấn nút Reset không?
    if (bootMode == 12345) {
      Serial.println("⚠️ CONFIG MODE DETECTED (Button Pressed)");
      forceAP = true;
      bootMode = 0; // Xóa cờ ngay để lần sau không bị lặp lại
    } 
    // Nếu không phải mã 12345 (do rút điện bật lại), bootMode sẽ là giá trị rác -> Bỏ qua
    
    // ✅ LOGIC QUYẾT ĐỊNH
    // Nếu có SSID cũ VÀ không bị ép vào AP -> Chạy WiFi cũ (STA)
    if(ssid != "" && !forceAP){
      Serial.println("📡 Found WiFi config. Connecting...");
      setupWifi(); 
    } 
    // Ngược lại (Chưa có WiFi HOẶC Bị ép vào AP) -> Chạy AP
    else {
      // Lưu lại ssid cũ vào biến tạm để hiển thị lên web (nếu cần), sau đó xóa tạm để ép setupWifi chạy AP
      String temp_ssid = ssid; 
      ssid = "";
      //if(ssid != ""){
      //Serial.println("📡 Stored WiFi credentials found:");
      //Serial.println("  SSID: " + ssid);
    // } else {
    //   Serial.println("⚠️  No WiFi config found");
    // }
    // String temp_ssid = ssid; 
    //   ssid = "";
    setupWifi();
    ssid = temp_ssid;
    if(wifiMode == 0){
      setupWebServer();
      
      // ✅ Khởi động DNS Server để bắt mọi domain
      dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
      Serial.println("✓ DNS Server started - Captive Portal ready");
    }
  }
}
  void run(){
    checkButton();
    
    if(wifiMode == 0){
      dnsServer.processNextRequest();  // ✅ Xử lý DNS requests
      webServer.handleClient();
    }
    else if (wifiMode == 2) {
       // Cứ mỗi 10 giây (10000ms) thử kết nối lại 1 lần
       if (millis() - lastWifiCheck > 10000) {
           lastWifiCheck = millis();
           Serial.println("🔄 Trying to reconnect WiFi...");
           WiFi.disconnect(); 
           WiFi.begin(ssid.c_str(), password.c_str());
       }
      }
  }
} wifiConfig;

#endif