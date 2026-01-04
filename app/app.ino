// #include <ESP8266WiFi.h>
// #include <ESP8266WebServer.h>
// #include <SoftwareSerial.h>
// #include <PZEM004Tv30.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>

// // ========== HARDWARE PINS ==========
// #define PZEM_RX D2
// #define PZEM_TX D1

// SoftwareSerial pzemSerial(PZEM_RX, PZEM_TX);
// PZEM004Tv30 pzem(pzemSerial);
// LiquidCrystal_I2C lcd(0x27, 16, 2);

// // ========== WEB SERVER ==========
// ESP8266WebServer server(80);

// // ========== GLOBAL VARIABLES ==========
// float systemVoltage = 0.0;
// float systemCurrent = 0.0;
// float systemPower = 0.0;
// float systemEnergy = 0.0;
// bool sensorConnected = false;
// bool lcdWorking = false;

// // REALTIME STATUS
// bool powerAvailable = false;
// bool previousPowerStatus = false;
// String powerStatus = "CHECKING...";
// unsigned long powerLostTime = 0;

// // ========== WIFI SETTINGS ==========
// const char* wifiSSID = "EnergyMonitor";
// const char* wifiPASS = "12345678";

// // ========== SETUP ==========
// void setup() {
//   Serial.begin(115200);
//   delay(2000);
  
//   Serial.println("\n\n╔══════════════════════════════════════╗");
//   Serial.println("║   REALTIME POWER MONITOR            ║");
//   Serial.println("║   Deteksi Listrik Mati/Hidup        ║");
//   Serial.println("╚══════════════════════════════════════╝\n");
  
//   initLCD();
//   initPZEM();
//   initWiFi();
//   initWebServer();
  
//   Serial.println("\n✅ SYSTEM READY");
//   Serial.println("📊 Dashboard: http://" + WiFi.softAPIP().toString());
//   Serial.println("⚡ Monitoring listrik secara REALTIME...\n");
// }

// // ========== INITIALIZE LCD ==========
// void initLCD() {
//   Serial.print("[LCD] Initializing... ");
//   Wire.begin(D3, D4);
//   delay(100);
  
//   byte addresses[] = {0x27, 0x3F};
//   for (byte addr : addresses) {
//     Wire.beginTransmission(addr);
//     if (Wire.endTransmission() == 0) {
//       Serial.println("OK at 0x" + String(addr, HEX));
//       lcd = LiquidCrystal_I2C(addr, 16, 2);
//       lcd.init();
//       lcd.backlight();
//       lcd.clear();
//       lcd.setCursor(0, 0);
//       lcd.print("Power Monitor");
//       lcd.setCursor(0, 1);
//       lcd.print("Starting...");
//       lcdWorking = true;
//       return;
//     }
//   }
//   Serial.println("Not found");
//   lcdWorking = false;
// }

// // ========== INITIALIZE PZEM ==========
// void initPZEM() {
//   Serial.print("[PZEM] Connecting... ");
//   pzemSerial.begin(9600);
//   delay(1000);
  
//   for (int i = 0; i < 10; i++) {
//     float v = pzem.voltage();
//     if (!isnan(v) && v > 80 && v < 300) {
//       Serial.println("CONNECTED ✓");
//       Serial.println("[PZEM] Voltage: " + String(v, 1) + "V");
      
//       // TEST SEMUA FUNGSI SENSOR
//       Serial.println("\n[PZEM] Testing all sensor functions...");
//       delay(500);
      
//       float testCurrent = pzem.current();
//       float testPower = pzem.power();
//       float testEnergy = pzem.energy();
//       float testFreq = pzem.frequency();
//       float testPF = pzem.pf();
      
//       Serial.println("┌─────────────────────────────────┐");
//       Serial.println("│  PZEM SENSOR TEST RESULTS      │");
//       Serial.println("├─────────────────────────────────┤");
//       Serial.print("│ Voltage:   ");
//       Serial.print(isnan(v) ? "FAILED" : String(v, 2) + "V");
//       Serial.println(isnan(v) ? "     │" : "   │");
      
//       Serial.print("│ Current:   ");
//       Serial.print(isnan(testCurrent) ? "FAILED" : String(testCurrent, 3) + "A");
//       Serial.println(isnan(testCurrent) ? "     │" : "  │");
      
//       Serial.print("│ Power:     ");
//       Serial.print(isnan(testPower) ? "FAILED" : String(testPower, 2) + "W");
//       Serial.println(isnan(testPower) ? "     │" : "   │");
      
//       Serial.print("│ Energy:    ");
//       Serial.print(isnan(testEnergy) ? "FAILED" : String(testEnergy, 3) + "kWh");
//       Serial.println(isnan(testEnergy) ? "  │" : " │");
      
//       Serial.print("│ Frequency: ");
//       Serial.print(isnan(testFreq) ? "FAILED" : String(testFreq, 1) + "Hz");
//       Serial.println(isnan(testFreq) ? "     │" : "  │");
      
//       Serial.print("│ PF:        ");
//       Serial.print(isnan(testPF) ? "FAILED" : String(testPF, 2));
//       Serial.println(isnan(testPF) ? "        │" : "      │");
//       Serial.println("└─────────────────────────────────┘\n");
      
//       // Peringatan jika ada fungsi yang gagal
//       if (isnan(testPower)) {
//         Serial.println("⚠️  WARNING: Power reading failed!");
//         Serial.println("    Will use calculated value (V * I * 0.95)");
//       }
//       if (isnan(testEnergy)) {
//         Serial.println("⚠️  WARNING: Energy reading failed!");
//         Serial.println("    Energy counter may not work");
//       }
      
//       sensorConnected = true;
//       systemVoltage = v;
//       systemCurrent = isnan(testCurrent) ? 0.0 : testCurrent;
//       systemPower = isnan(testPower) ? 0.0 : testPower;
//       systemEnergy = isnan(testEnergy) ? 0.0 : testEnergy;
//       powerAvailable = true;
//       powerStatus = "POWER ON";
      
//       if (lcdWorking) {
//         lcd.clear();
//         lcd.print("PZEM: ONLINE");
//         lcd.setCursor(0, 1);
//         lcd.print("V:" + String(v, 0) + "V POWER ON");
//       }
//       delay(1500);
//       return;
//     }
//     Serial.print(".");
//     delay(500);
//   }
  
//   Serial.println("FAILED ✗");
//   sensorConnected = false;
//   powerAvailable = false;
//   powerStatus = "SENSOR OFFLINE";
  
//   if (lcdWorking) {
//     lcd.clear();
//     lcd.print("PZEM: OFFLINE");
//     lcd.setCursor(0, 1);
//     lcd.print("Check wiring!");
//   }
//   delay(1500);
// }

// // ========== INITIALIZE WIFI ==========
// void initWiFi() {
//   Serial.print("[WiFi] Starting AP... ");
//   WiFi.mode(WIFI_AP);
//   WiFi.softAP(wifiSSID, wifiPASS);
//   delay(200);
//   Serial.println("OK");
//   Serial.println("[WiFi] IP: " + WiFi.softAPIP().toString());
// }

// // ========== INITIALIZE WEB SERVER ==========
// void initWebServer() {
//   server.on("/", []() {
//     server.send(200, "text/html", getDashboardPage());
//   });
  
//   server.on("/data", []() {
//     String json = "{";
//     json += "\"voltage\":" + String(systemVoltage, 1) + ",";
//     json += "\"current\":" + String(systemCurrent, 4) + ",";
//     json += "\"power\":" + String(systemPower, 2) + ",";
//     json += "\"energy\":" + String(systemEnergy, 3) + ",";
//     json += "\"connected\":" + String(sensorConnected ? "true" : "false") + ",";
//     json += "\"powerAvailable\":" + String(powerAvailable ? "true" : "false") + ",";
//     json += "\"powerStatus\":\"" + powerStatus + "\"";
//     json += "}";
//     server.send(200, "application/json", json);
//   });
  
//   server.on("/reset", []() {
//     if (sensorConnected && powerAvailable) {
//       pzem.resetEnergy();
//       systemEnergy = 0;
//       server.send(200, "text/plain", "Energy reset OK");
//     } else {
//       server.send(500, "text/plain", "Cannot reset: " + powerStatus);
//     }
//   });
  
//   server.begin();
//   Serial.println("[WEB] Server started");
// }

// // ========== MAIN LOOP - REALTIME MONITORING ==========
// void loop() {
//   static unsigned long lastCheck = 0;
//   unsigned long now = millis();
  
//   // CHECK POWER STATUS SETIAP 500ms (REALTIME!)
//   if (now - lastCheck >= 500) {
//     lastCheck = now;
//     checkPowerStatus();
//   }
  
//   // UPDATE LCD SETIAP 300ms (SUPER RESPONSIVE!)
//   static unsigned long lastLCD = 0;
//   if (lcdWorking && (now - lastLCD >= 300)) {
//     lastLCD = now;
//     updateLCD();
//   }
  
//   // HANDLE WEB REQUESTS
//   server.handleClient();
  
//   // DEBUG PRINT SETIAP 3 DETIK
//   static unsigned long lastDebug = 0;
//   if (now - lastDebug >= 3000) {
//     lastDebug = now;
//     printSystemStatus();
//   }
// }

// // ========== CHECK POWER STATUS (REALTIME) ==========
// void checkPowerStatus() {
//   if (!sensorConnected) {
//     // Coba reconnect sensor
//     static unsigned long lastReconnect = 0;
//     if (millis() - lastReconnect >= 10000) {
//       lastReconnect = millis();
//       Serial.println("\n[AUTO] Reconnecting sensor...");
//       initPZEM();
//     }
//     return;
//   }
  
//   // READ ALL SENSOR DATA SEKALIGUS
//   float v = pzem.voltage();
//   float c = pzem.current();
//   float p = pzem.power();
  
//   // READ ENERGY SETIAP 2 DETIK (lebih sering)
//   static unsigned long lastEnergyRead = 0;
//   if (millis() - lastEnergyRead >= 2000) {
//     lastEnergyRead = millis();
//     float e = pzem.energy();
//     if (!isnan(e) && e >= 0) {
//       systemEnergy = e;
//     }
//   }
  
//   // DETEKSI LISTRIK MATI/HIDUP
//   if (!isnan(v) && v > 80 && v < 300) {
//     // ✅ LISTRIK HIDUP
//     systemVoltage = v;
    
//     if (!powerAvailable) {
//       // LISTRIK BARU MENYALA!
//       powerAvailable = true;
//       powerStatus = "POWER RESTORED!";
      
//       unsigned long outDuration = (millis() - powerLostTime) / 1000;
      
//       Serial.println("\n╔═══════════════════════════════════╗");
//       Serial.println("║  ⚡ POWER RESTORED! ⚡           ║");
//       Serial.println("╚═══════════════════════════════════╝");
//       Serial.println("Voltage: " + String(v, 1) + "V");
//       Serial.println("Outage duration: " + String(outDuration) + " seconds\n");
      
//       if (lcdWorking) {
//         lcd.clear();
//         lcd.setCursor(0, 0);
//         lcd.print("POWER RESTORED!");
//         lcd.setCursor(0, 1);
//         lcd.print("V:" + String(v, 0) + "V  HIDUP!");
//       }
      
//       delay(2000); // Show message sebentar
//       powerStatus = "POWER ON";
//     } else {
//       // Listrik normal, update semua data
//       powerStatus = "POWER ON";
      
//       // UPDATE CURRENT (dengan threshold 10mA)
//       if (!isnan(c) && c >= 0) {
//         systemCurrent = (c < 0.01) ? 0.0 : c;
//       }
      
//       // UPDATE POWER (langsung dari sensor, no threshold!)
//       if (!isnan(p) && p >= 0) {
//         systemPower = p;
        
//         // Jika power dari sensor = 0 tapi ada current, hitung manual
//         if (p < 0.5 && systemCurrent > 0.01) {
//           systemPower = systemVoltage * systemCurrent * 0.95; // Power factor ~0.95
//           Serial.println("[DEBUG] Power calculated: " + String(systemPower, 2) + "W");
//         }
//       } else {
//         // Jika gagal baca power, hitung dari V*I
//         if (systemCurrent > 0.01) {
//           systemPower = systemVoltage * systemCurrent * 0.95;
//           Serial.println("[DEBUG] Power fallback calc: " + String(systemPower, 2) + "W");
//         } else {
//           systemPower = 0.0;
//         }
//       }
//     }
    
//   } else {
//     // ❌ LISTRIK MATI!
//     if (powerAvailable) {
//       // LISTRIK BARU MATI!
//       powerAvailable = false;
//       powerLostTime = millis();
//       powerStatus = "POWER OUT!";
      
//       Serial.println("\n╔═══════════════════════════════════╗");
//       Serial.println("║  ⚠️  POWER OUTAGE! ⚠️            ║");
//       Serial.println("╚═══════════════════════════════════╝");
//       Serial.println("Voltage: NaN (No power detected)");
//       Serial.println("Time: " + String(millis() / 1000) + "s\n");
      
//       systemVoltage = 0.0;
//       systemCurrent = 0.0;
//       systemPower = 0.0;
      
//       if (lcdWorking) {
//         lcd.clear();
//         lcd.setCursor(0, 0);
//         lcd.print("!! POWER OUT !!");
//         lcd.setCursor(0, 1);
//         lcd.print("Listrik MATI!");
//       }
//     } else {
//       // Masih mati, hitung durasi
//       unsigned long duration = (millis() - powerLostTime) / 1000;
//       powerStatus = "POWER OUT - " + String(duration) + "s";
      
//       if (lcdWorking && duration % 2 == 0) { // Blink effect
//         lcd.clear();
//         lcd.setCursor(0, 0);
//         lcd.print("NO POWER!");
//         lcd.setCursor(0, 1);
//         lcd.print("Duration:" + String(duration) + "s");
//       }
//     }
//   }
// }

// // ========== UPDATE LCD ==========
// void updateLCD() {
//   if (!lcdWorking) return;
  
//   if (!powerAvailable) {
//     // Tampilan ketika listrik mati (sudah di-handle di checkPowerStatus)
//     return;
//   }
  
//   // Line 1: Voltage & Status
//   lcd.setCursor(0, 0);
//   lcd.print("V:");
//   if (systemVoltage > 0) {
//     lcd.print(systemVoltage, 0);
//     lcd.print("V ");
//   } else {
//     lcd.print("---V ");
//   }
  
//   lcd.setCursor(9, 0);
//   lcd.print(powerAvailable ? "ON " : "OFF");
  
//   // Line 2: Current & Power
//   lcd.setCursor(0, 1);
//   lcd.print("I:");
//   if (systemCurrent > 0.01) {
//     int mA = systemCurrent * 1000;
//     if (mA < 100) lcd.print(" ");
//     if (mA < 10) lcd.print(" ");
//     lcd.print(mA);
//     lcd.print("mA ");
//   } else {
//     lcd.print("  0mA ");
//   }
  
//   lcd.setCursor(9, 1);
//   lcd.print("P:");
//   if (systemPower >= 1.0) {
//     lcd.print(systemPower, 0);
//     lcd.print("W");
//   } else {
//     lcd.print("0W");
//   }
// }

// // ========== PRINT SYSTEM STATUS ==========
// void printSystemStatus() {
//   Serial.println("════════════════════════════════════════");
//   Serial.println("  REALTIME STATUS");
//   Serial.println("════════════════════════════════════════");
//   Serial.println("Power Status: " + powerStatus);
//   Serial.println("Voltage: " + String(systemVoltage, 1) + " V");
//   Serial.println("Current: " + String(systemCurrent, 3) + " A (" + String(systemCurrent * 1000, 0) + " mA)");
//   Serial.println("Power: " + String(systemPower, 2) + " W");
//   Serial.println("Energy: " + String(systemEnergy, 3) + " kWh");
//   Serial.println("Sensor: " + String(sensorConnected ? "CONNECTED" : "DISCONNECTED"));
  
//   // DETAILED DEBUG - RAW SENSOR READINGS
//   if (sensorConnected && powerAvailable) {
//     Serial.println("--- RAW SENSOR DEBUG ---");
//     float rawV = pzem.voltage();
//     float rawC = pzem.current();
//     float rawP = pzem.power();
//     float rawE = pzem.energy();
//     float rawF = pzem.frequency();
//     float rawPF = pzem.pf();
    
//     Serial.println("Raw Voltage: " + String(isnan(rawV) ? "NaN" : String(rawV, 2)));
//     Serial.println("Raw Current: " + String(isnan(rawC) ? "NaN" : String(rawC, 4)));
//     Serial.println("Raw Power: " + String(isnan(rawP) ? "NaN" : String(rawP, 2)));
//     Serial.println("Raw Energy: " + String(isnan(rawE) ? "NaN" : String(rawE, 3)));
//     Serial.println("Raw Frequency: " + String(isnan(rawF) ? "NaN" : String(rawF, 1)));
//     Serial.println("Raw PF: " + String(isnan(rawPF) ? "NaN" : String(rawPF, 2)));
//     Serial.println("Calculated P: " + String(systemVoltage * systemCurrent * 0.95, 2) + " W");
//   }
  
//   Serial.println("════════════════════════════════════════\n");
// }

// // ========== DASHBOARD HTML ==========
// String getDashboardPage() {
//   String html = R"=====(
// <!DOCTYPE html>
// <html>
// <head>
//     <meta charset="UTF-8">
//     <meta name="viewport" content="width=device-width, initial-scale=1.0">
//     <title>Realtime Power Monitor</title>
//     <style>
//         * { margin: 0; padding: 0; box-sizing: border-box; }
//         body {
//             background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
//             font-family: 'Segoe UI', sans-serif;
//             padding: 20px;
//             min-height: 100vh;
//         }
//         .container { max-width: 1200px; margin: 0 auto; }
//         .header {
//             background: white;
//             border-radius: 15px;
//             padding: 25px;
//             margin-bottom: 20px;
//             text-align: center;
//             box-shadow: 0 10px 30px rgba(0,0,0,0.15);
//         }
//         .header h1 { color: #2c3e50; font-size: 2em; margin-bottom: 10px; }
        
//         /* POWER STATUS INDICATOR */
//         .power-indicator {
//             display: inline-block;
//             padding: 15px 30px;
//             border-radius: 30px;
//             font-weight: bold;
//             font-size: 1.2em;
//             margin-top: 15px;
//             animation: pulse 2s infinite;
//         }
//         .power-on {
//             background: linear-gradient(135deg, #d4edda 0%, #28a745 100%);
//             color: #155724;
//             box-shadow: 0 0 20px rgba(40, 167, 69, 0.5);
//         }
//         .power-off {
//             background: linear-gradient(135deg, #f8d7da 0%, #dc3545 100%);
//             color: #721c24;
//             animation: blink 1s infinite;
//             box-shadow: 0 0 20px rgba(220, 53, 69, 0.8);
//         }
//         .power-restored {
//             background: linear-gradient(135deg, #d1ecf1 0%, #17a2b8 100%);
//             color: #0c5460;
//             animation: celebrate 0.5s infinite;
//         }
        
//         @keyframes pulse {
//             0%, 100% { transform: scale(1); }
//             50% { transform: scale(1.05); }
//         }
//         @keyframes blink {
//             0%, 50% { opacity: 1; }
//             51%, 100% { opacity: 0.3; }
//         }
//         @keyframes celebrate {
//             0%, 100% { transform: scale(1) rotate(0deg); }
//             25% { transform: scale(1.1) rotate(-5deg); }
//             75% { transform: scale(1.1) rotate(5deg); }
//         }
        
//         .dashboard {
//             display: grid;
//             grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
//             gap: 20px;
//             margin-bottom: 20px;
//         }
//         .card {
//             background: white;
//             border-radius: 12px;
//             padding: 25px;
//             text-align: center;
//             box-shadow: 0 8px 20px rgba(0,0,0,0.1);
//             transition: transform 0.3s;
//         }
//         .card:hover { transform: translateY(-5px); }
//         .card-icon { font-size: 2.5em; margin-bottom: 10px; }
//         .card-value {
//             font-size: 2.5em;
//             font-weight: bold;
//             color: #2c3e50;
//             margin: 10px 0;
//         }
//         .card-unit { font-size: 0.5em; color: #7f8c8d; }
//         .card-label { color: #666; font-size: 0.9em; margin-top: 5px; }
//         .card-status {
//             font-size: 0.85em;
//             color: #95a5a6;
//             margin-top: 8px;
//         }
        
//         /* WARNING CARD */
//         .card-warning {
//             border: 3px solid #dc3545;
//             background: linear-gradient(135deg, #fff 0%, #ffe0e0 100%);
//         }
//         .card-warning .card-value { color: #dc3545; }
        
//         /* SUCCESS CARD */
//         .card-success {
//             border: 3px solid #28a745;
//             background: linear-gradient(135deg, #fff 0%, #e0ffe0 100%);
//         }
        
//         .controls {
//             background: white;
//             border-radius: 12px;
//             padding: 25px;
//             text-align: center;
//             box-shadow: 0 8px 20px rgba(0,0,0,0.1);
//         }
//         .btn {
//             background: linear-gradient(135deg, #4361ee 0%, #3a0ca3 100%);
//             color: white;
//             border: none;
//             padding: 14px 28px;
//             border-radius: 25px;
//             font-size: 1em;
//             font-weight: 600;
//             cursor: pointer;
//             margin: 5px;
//             transition: all 0.3s;
//         }
//         .btn:hover { transform: translateY(-2px); box-shadow: 0 5px 15px rgba(67, 97, 238, 0.4); }
//         .btn-danger { background: linear-gradient(135deg, #f72585 0%, #b5179e 100%); }
        
//         .update-info {
//             margin-top: 15px;
//             color: #666;
//             font-size: 0.9em;
//         }
//         .live-indicator {
//             display: inline-block;
//             width: 10px;
//             height: 10px;
//             background: #28a745;
//             border-radius: 50%;
//             animation: pulse 1s infinite;
//             margin-right: 5px;
//         }
//     </style>
// </head>
// <body>
//     <div class="container">
//         <div class="header">
//             <h1>⚡ REALTIME POWER MONITOR</h1>
//             <p style="color:#666; margin:10px 0;">Deteksi Listrik Mati/Hidup Secara Realtime</p>
//             <div id="powerIndicator" class="power-indicator power-on">
//                 🔌 CHECKING...
//             </div>
//         </div>
        
//         <div class="dashboard">
//             <div class="card" id="voltageCard">
//                 <div class="card-icon">🔌</div>
//                 <div class="card-value" id="voltage">0.0<span class="card-unit">V</span></div>
//                 <div class="card-label">VOLTAGE</div>
//                 <div class="card-status" id="voltageStatus">Checking...</div>
//             </div>
            
//             <div class="card">
//                 <div class="card-icon">⚡</div>
//                 <div class="card-value" id="current">0.000<span class="card-unit">A</span></div>
//                 <div class="card-label">CURRENT</div>
//                 <div class="card-status" id="currentMa">0 mA</div>
//             </div>
            
//             <div class="card">
//                 <div class="card-icon">📊</div>
//                 <div class="card-value" id="power">0.00<span class="card-unit">W</span></div>
//                 <div class="card-label">POWER</div>
//                 <div class="card-status" id="powerStatus">No load</div>
//             </div>
            
//             <div class="card">
//                 <div class="card-icon">🔋</div>
//                 <div class="card-value" id="energy">0.000<span class="card-unit">kWh</span></div>
//                 <div class="card-label">ENERGY</div>
//                 <div class="card-status">Total consumption</div>
//             </div>
//         </div>
        
//         <div class="controls">
//             <button class="btn" onclick="refreshData()">🔄 Refresh Now</button>
//             <button class="btn btn-danger" onclick="resetEnergy()">🔃 Reset Energy</button>
//             <div class="update-info">
//                 <span class="live-indicator"></span>
//                 <strong>LIVE UPDATE</strong> every 500ms | 
//                 Last: <span id="updateTime">--:--:--</span>
//             </div>
//         </div>
//     </div>

//     <script>
//         let previousPowerState = null;
        
//         function updateData() {
//             fetch('/data')
//                 .then(r => r.json())
//                 .then(data => {
//                     // UPDATE VALUES
//                     document.getElementById('voltage').innerHTML = 
//                         data.voltage.toFixed(1) + '<span class="card-unit">V</span>';
//                     document.getElementById('current').innerHTML = 
//                         data.current.toFixed(3) + '<span class="card-unit">A</span>';
//                     document.getElementById('power').innerHTML = 
//                         data.power.toFixed(2) + '<span class="card-unit">W</span>';
//                     document.getElementById('energy').innerHTML = 
//                         data.energy.toFixed(3) + '<span class="card-unit">kWh</span>';
                    
//                     // CURRENT IN mA
//                     document.getElementById('currentMa').textContent = 
//                         (data.current * 1000).toFixed(0) + ' mA';
                    
//                     // POWER STATUS
//                     const powerIndicator = document.getElementById('powerIndicator');
//                     const voltageCard = document.getElementById('voltageCard');
                    
//                     if (data.powerAvailable) {
//                         // ✅ POWER ON
//                         powerIndicator.textContent = '✅ POWER ON - ' + data.voltage.toFixed(0) + 'V';
//                         powerIndicator.className = 'power-indicator power-on';
//                         voltageCard.className = 'card card-success';
//                         document.getElementById('voltageStatus').textContent = 'Normal';
                        
//                         // Deteksi power restored
//                         if (previousPowerState === false) {
//                             // POWER BARU HIDUP!
//                             powerIndicator.textContent = '⚡ POWER RESTORED!';
//                             powerIndicator.className = 'power-indicator power-restored';
//                             playNotificationSound();
//                             setTimeout(() => {
//                                 powerIndicator.textContent = '✅ POWER ON - ' + data.voltage.toFixed(0) + 'V';
//                                 powerIndicator.className = 'power-indicator power-on';
//                             }, 3000);
//                         }
//                     } else {
//                         // ❌ POWER OFF
//                         powerIndicator.textContent = '⚠️ ' + data.powerStatus;
//                         powerIndicator.className = 'power-indicator power-off';
//                         voltageCard.className = 'card card-warning';
//                         document.getElementById('voltageStatus').textContent = 'No power!';
                        
//                         // Deteksi power baru mati
//                         if (previousPowerState === true) {
//                             // POWER BARU MATI!
//                             playAlertSound();
//                         }
//                     }
                    
//                     previousPowerState = data.powerAvailable;
                    
//                     // LOAD STATUS
//                     if (data.power < 1) {
//                         document.getElementById('powerStatus').textContent = 'No load';
//                     } else if (data.power < 10) {
//                         document.getElementById('powerStatus').textContent = 'Small load';
//                     } else if (data.power < 100) {
//                         document.getElementById('powerStatus').textContent = 'Medium load';
//                     } else {
//                         document.getElementById('powerStatus').textContent = 'Large load';
//                     }
                    
//                     // UPDATE TIME
//                     document.getElementById('updateTime').textContent = 
//                         new Date().toLocaleTimeString();
//                 })
//                 .catch(err => {
//                     console.error('Update error:', err);
//                     document.getElementById('powerIndicator').textContent = '❌ CONNECTION ERROR';
//                     document.getElementById('powerIndicator').className = 'power-indicator power-off';
//                 });
//         }
        
//         function playNotificationSound() {
//             // Play sound when power restored (optional)
//             console.log('🔔 POWER RESTORED!');
//         }
        
//         function playAlertSound() {
//             // Play alert when power lost (optional)
//             console.log('🚨 POWER OUTAGE!');
//         }
        
//         function refreshData() {
//             updateData();
//         }
        
//         function resetEnergy() {
//             if (!confirm('Reset energy counter to 0?')) return;
//             fetch('/reset')
//                 .then(r => r.text())
//                 .then(result => {
//                     alert(result);
//                     updateData();
//                 })
//                 .catch(err => alert('Reset failed: ' + err));
//         }
        
//         // AUTO UPDATE EVERY 500ms (REALTIME!)
//         setInterval(updateData, 500);
        
//         // INITIAL LOAD
//         updateData();
//     </script>
// </body>
// </html>
// )=====";
//   return html;
// }