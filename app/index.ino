#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>
#include <PZEM004Tv30.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ========== HARDWARE PINS ==========
#define PZEM_RX D2
#define PZEM_TX D1

SoftwareSerial pzemSerial(PZEM_RX, PZEM_TX);
PZEM004Tv30 pzem(pzemSerial);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ========== WEB SERVER ==========
ESP8266WebServer server(80);

// ========== GLOBAL VARIABLES ==========
float systemVoltage = 0.0;
float systemCurrent = 0.0;
float systemPower = 0.0;
float systemEnergy = 0.0;
float lastValidEnergy = 0.0;  // Store last successful energy reading
bool energyInitialized = false;  // Track if we have at least one valid reading
bool useCalculatedEnergy = false;  // Fallback to calculated energy
float calculatedEnergy = 0.0;  // Manually accumulated energy
unsigned long lastEnergyCalcTime = 0;  // For energy calculation
bool sensorConnected = false;
bool lcdWorking = false;

// REALTIME STATUS
bool powerAvailable = false;
bool previousPowerStatus = false;
String powerStatus = "CHECKING...";
unsigned long powerLostTime = 0;

// ========== WIFI SETTINGS ==========
const char* wifiSSID = "EnergyMonitor";
const char* wifiPASS = "12345678";

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("\n\n╔══════════════════════════════════════╗");
  Serial.println("║   REALTIME POWER MONITOR            ║");
  Serial.println("║   Deteksi Listrik Mati/Hidup        ║");
  Serial.println("╚══════════════════════════════════════╝\n");

  initLCD();
  initPZEM();
  initWiFi();
  initWebServer();

  Serial.println("\n✅ SYSTEM READY");
  Serial.println("📊 Dashboard: http://" + WiFi.softAPIP().toString());
  Serial.println("⚡ Monitoring listrik secara REALTIME...\n");
}

// ========== INITIALIZE LCD ==========
void initLCD() {
  Serial.print("[LCD] Initializing... ");
  Wire.begin(D3, D4);
  delay(100);

  byte addresses[] = {0x27, 0x3F};
  for (byte addr : addresses) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.println("OK at 0x" + String(addr, HEX));
      lcd = LiquidCrystal_I2C(addr, 16, 2);
      lcd.init();
      lcd.backlight();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Sistem Monitor");
      lcd.setCursor(0, 1);
      lcd.print("Mulai...");
      lcdWorking = true;
      return;
    }
  }
  Serial.println("Not found");
  lcdWorking = false;
}

// ========== INITIALIZE PZEM ==========
void initPZEM() {
  Serial.print("[PZEM] Connecting... ");
  pzemSerial.begin(9600);
  delay(1000);

  for (int i = 0; i < 10; i++) {
    float v = pzem.voltage();
    if (!isnan(v) && v > 80 && v < 300) {
      Serial.println("CONNECTED ✓");
      Serial.println("[PZEM] Voltage: " + String(v, 1) + "V");

      // TEST SEMUA FUNGSI SENSOR
      Serial.println("\n[PZEM] Testing all sensor functions...");
      delay(500);

      float testCurrent = pzem.current();
      float testPower = pzem.power();
      float testEnergy = pzem.energy();
      float testFreq = pzem.frequency();
      float testPF = pzem.pf();

      Serial.println("┌─────────────────────────────────┐");
      Serial.println("│  PZEM SENSOR TEST RESULTS      │");
      Serial.println("├─────────────────────────────────┤");
      Serial.print("│ Voltage:   ");
      Serial.print(isnan(v) ? "FAILED" : String(v, 2) + "V");
      Serial.println(isnan(v) ? "     │" : "   │");

      Serial.print("│ Current:   ");
      Serial.print(isnan(testCurrent) ? "FAILED" : String(testCurrent, 3) + "A");
      Serial.println(isnan(testCurrent) ? "     │" : "  │");

      Serial.print("│ Power:     ");
      Serial.print(isnan(testPower) ? "FAILED" : String(testPower, 2) + "W");
      Serial.println(isnan(testPower) ? "     │" : "   │");

      Serial.print("│ Energy:    ");
      Serial.print(isnan(testEnergy) ? "FAILED" : String(testEnergy, 3) + "kWh");
      Serial.println(isnan(testEnergy) ? "  │" : " │");

      Serial.print("│ Frequency: ");
      Serial.print(isnan(testFreq) ? "FAILED" : String(testFreq, 1) + "Hz");
      Serial.println(isnan(testFreq) ? "     │" : "  │");

      Serial.print("│ PF:        ");
      Serial.print(isnan(testPF) ? "FAILED" : String(testPF, 2));
      Serial.println(isnan(testPF) ? "        │" : "      │");
      Serial.println("└─────────────────────────────────┘\n");

      // Peringatan jika ada fungsi yang gagal
      if (isnan(testPower)) {
        Serial.println("⚠️  WARNING: Power reading failed!");
        Serial.println("    Will use calculated value (V * I * 0.95)");
      }
      if (isnan(testEnergy)) {
        Serial.println("⚠️  WARNING: Energy reading failed!");
        Serial.println("    Trying alternative read method...");
        // Try multiple reads
        for (int j = 0; j < 5; j++) {
          delay(200);
          float e = pzem.energy();
          if (!isnan(e) && e >= 0) {
            testEnergy = e;
            Serial.println("    ✓ Energy read successful: " + String(e, 3) + " kWh");
            break;
          }
        }
      }

      // AGRESIF ENERGY READING - COBA BANYAK KALI
      if (isnan(testEnergy) || testEnergy < 0) {
        Serial.println("\n🔧 AGGRESSIVE ENERGY READING MODE...");
        Serial.println("    Attempting to read energy register with multiple methods...");

        // Method 1: Direct reads with varying delays
        for (int method = 1; method <= 3; method++) {
          Serial.println("    Method " + String(method) + ": Testing with delay " + String(method * 100) + "ms");

          for (int j = 0; j < 10; j++) {
            delay(method * 100);
            float e = pzem.energy();

            if (!isnan(e) && e >= 0) {
              testEnergy = e;
              Serial.println("    ✅ SUCCESS! Energy: " + String(e, 4) + " kWh (Method " + String(method) + ", attempt " + String(j + 1) + ")");
              break;
            } else {
              if (j < 3) {  // Only print first 3 attempts per method
                Serial.print("       Attempt " + String(j + 1) + ": ");
                Serial.println(isnan(e) ? "NaN" : String(e, 4) + " kWh");
              }
            }
          }

          if (!isnan(testEnergy) && testEnergy >= 0) {
            break;  // Success! Stop trying other methods
          }
        }

        // Method 4: Read all values first, then energy
        if (isnan(testEnergy) || testEnergy < 0) {
          Serial.println("    Method 4: Reading all values before energy...");
          for (int j = 0; j < 5; j++) {
            pzem.voltage();
            pzem.current();
            pzem.power();
            pzem.frequency();
            pzem.pf();
            delay(300);
            float e = pzem.energy();

            if (!isnan(e) && e >= 0) {
              testEnergy = e;
              Serial.println("    ✅ SUCCESS! Energy: " + String(e, 4) + " kWh");
              break;
            }
          }
        }
      }

      // Final status
      if (!isnan(testEnergy) && testEnergy >= 0) {
        Serial.println("\n✅ Energy reading WORKING: " + String(testEnergy, 4) + " kWh\n");
      } else {
        Serial.println("\n❌ Energy reading STILL FAILING");
        Serial.println("   Will keep trying in main loop...\n");
      }

      sensorConnected = true;
      systemVoltage = v;
      systemCurrent = isnan(testCurrent) ? 0.0 : testCurrent;
      systemPower = isnan(testPower) ? 0.0 : testPower;
      systemEnergy = isnan(testEnergy) ? 0.0 : testEnergy;
      lastValidEnergy = systemEnergy;  // Store initial energy value

      // Initialize flag based on successful read OR if energy is 0 (new PZEM)
      if (!isnan(testEnergy) && testEnergy >= 0) {
        energyInitialized = true;
        Serial.println("✅ Energy initialized: " + String(testEnergy, 4) + " kWh");
      } else {
        energyInitialized = false;
        Serial.println("⚠️  Energy NOT initialized - will retry in main loop");
      }

      powerAvailable = true;
      powerStatus = "POWER ON";

      if (lcdWorking) {
        lcd.clear();
        lcd.print("PZEM: ONLINE");
        lcd.setCursor(0, 1);
        lcd.print("V:" + String(v, 0) + "V LISTRIK ON");
      }
      delay(1500);
      return;
    }
    Serial.print(".");
    delay(500);
  }

  Serial.println("FAILED ✗");
  sensorConnected = false;
  powerAvailable = false;
  powerStatus = "SENSOR OFFLINE";

  if (lcdWorking) {
    lcd.clear();
    lcd.print("PZEM: OFFLINE");
    lcd.setCursor(0, 1);
    lcd.print("Cek kabel!");
  }
  delay(1500);
}

// ========== INITIALIZE WIFI ==========
void initWiFi() {
  Serial.print("[WiFi] Starting AP... ");
  WiFi.mode(WIFI_AP);
  WiFi.softAP(wifiSSID, wifiPASS);
  delay(200);
  Serial.println("OK");
  Serial.println("[WiFi] IP: " + WiFi.softAPIP().toString());

  // Tampilkan info WiFi di LCD
  if (lcdWorking) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi: " + String(wifiSSID));
    lcd.setCursor(0, 1);
    lcd.print("IP: " + WiFi.softAPIP().toString());
    delay(3000);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Pas: " + String(wifiPASS));
    lcd.setCursor(0, 1);
    lcd.print("Hubungkan!");
    delay(3000);
  }
}

// ========== INITIALIZE WEB SERVER ==========
void initWebServer() {
  server.on("/", []() {
    server.send(200, "text/html", getDashboardPage());
  });

  server.on("/data", []() {
    String json = "{";
    json += "\"voltage\":" + String(systemVoltage, 1) + ",";
    json += "\"current\":" + String(systemCurrent, 4) + ",";
    json += "\"power\":" + String(systemPower, 2) + ",";
    json += "\"energy\":" + String(systemEnergy, 4) + ",";  // 4 digit desimal!
    json += "\"energyMode\":\"" + String(useCalculatedEnergy ? "CALCULATED" : "SENSOR") + "\",";
    json += "\"connected\":" + String(sensorConnected ? "true" : "false") + ",";
    json += "\"powerAvailable\":" + String(powerAvailable ? "true" : "false") + ",";
    json += "\"powerStatus\":\"" + powerStatus + "\"";
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/reset", []() {
    if (sensorConnected && powerAvailable) {
      Serial.println("\n[RESET] Resetting energy counter...");

      // Reset calculated energy always
      calculatedEnergy = 0.0;
      useCalculatedEnergy = false;
      Serial.println("[RESET] Calculated energy reset to 0");

      // Try reset PZEM energy
      bool success = false;
      for (int i = 0; i < 3; i++) {
        if (pzem.resetEnergy()) {
          success = true;
          Serial.println("[RESET] PZEM reset success on attempt " + String(i + 1));
          break;
        }
        delay(500);
      }

      if (success) {
        systemEnergy = 0;
        lastValidEnergy = 0;
        energyInitialized = true;

        // Verify reset
        delay(1000);
        float e = pzem.energy();
        if (!isnan(e)) {
          systemEnergy = e;
          lastValidEnergy = e;
          Serial.println("[RESET] Verified PZEM energy: " + String(e, 3) + " kWh");
        }
        server.send(200, "text/plain", "Energy reset OK - New value: " + String(systemEnergy, 3) + " kWh");
      } else {
        // PZEM reset failed, but calculated energy is reset
        systemEnergy = 0;
        lastValidEnergy = 0;
        energyInitialized = true;
        server.send(200, "text/plain", "PZEM reset failed, but calculated energy reset to 0");
      }
    } else {
      server.send(500, "text/plain", "Cannot reset: " + powerStatus);
    }
  });

  server.begin();
  Serial.println("[WEB] Server started");
}

// ========== MAIN LOOP - REALTIME MONITORING ==========
void loop() {
  static unsigned long lastCheck = 0;
  unsigned long now = millis();

  // CHECK POWER STATUS SETIAP 500ms (REALTIME!)
  if (now - lastCheck >= 500) {
    lastCheck = now;
    checkPowerStatus();
  }

  // UPDATE LCD SETIAP 200ms - SUPER RESPONSIVE!
  static unsigned long lastLCD = 0;
  if (lcdWorking && (now - lastLCD >= 200)) {
    lastLCD = now;
    updateLCD();
  }

  // HANDLE WEB REQUESTS
  server.handleClient();

  // DEBUG PRINT SETIAP 3 DETIK
  static unsigned long lastDebug = 0;
  if (now - lastDebug >= 3000) {
    lastDebug = now;
    printSystemStatus();
  }
}

// ========== CHECK POWER STATUS (REALTIME) ==========
void checkPowerStatus() {
  if (!sensorConnected) {
    // Coba reconnect sensor
    static unsigned long lastReconnect = 0;
    if (millis() - lastReconnect >= 10000) {
      lastReconnect = millis();
      Serial.println("\n[AUTO] Reconnecting sensor...");
      initPZEM();
    }
    return;
  }

  // READ ALL SENSOR DATA SEKALIGUS
  float v = pzem.voltage();
  float c = pzem.current();
  float p = pzem.power();

  // READ ENERGY SETIAP 500ms - LEBIH AGRESIF!
  static unsigned long lastEnergyRead = 0;
  static int energyReadAttempts = 0;
  static int consecutiveSuccessReads = 0;  // Track successful reads in a row
  static int energyZeroCount = 0;  // Count how many times energy stays at 0
  static float lastStoredEnergy = 0.0;  // For detecting if energy changes

  if (millis() - lastEnergyRead >= 500) {
    lastEnergyRead = millis();

    // Try reading energy multiple times if failed
    bool energyReadSuccess = false;
    float rawEnergy = NAN;

    // DEBUG: Print energy read attempt
    static int debugCounter = 0;
    debugCounter++;

    for (int i = 0; i < 8; i++) {
      rawEnergy = pzem.energy();

      // Check if we got a valid reading
      if (!isnan(rawEnergy) && rawEnergy >= 0) {
        // Valid energy reading!
        lastValidEnergy = rawEnergy;
        energyReadSuccess = true;
        consecutiveSuccessReads++;
        energyReadAttempts = 0;

        // DETEKSI ENERGY STUCK AT 0
        if (rawEnergy == 0.0 && powerAvailable && systemPower > 1.0) {
          energyZeroCount++;

          // After 50 successful reads but still 0 with power present
          if (energyZeroCount >= 50 && !useCalculatedEnergy) {
            Serial.println("\n⚠️⚠️⚠️  PZEM ENERGY REGISTER STUCK AT 0 ⚠️⚠️⚠️");
            Serial.println("    PZEM reports 0.0000 kWh but power is " + String(systemPower, 1) + "W");
            Serial.println("    Switching to CALCULATED ENERGY mode...");
            Serial.println("    Energy will be accumulated from power readings\n");

            useCalculatedEnergy = true;
            calculatedEnergy = 0.0;
            lastEnergyCalcTime = millis();

            // Initialize with PZEM value if it has some energy
            if (lastStoredEnergy > 0) {
              calculatedEnergy = lastStoredEnergy;
            }
          }
        } else if (rawEnergy > 0) {
          // Energy is > 0, PZEM is working!
          energyZeroCount = 0;
          lastStoredEnergy = rawEnergy;

          if (useCalculatedEnergy) {
            // PZEM started working again, switch back
            Serial.println("✅ PZEM energy register working again! Switching back...");
            useCalculatedEnergy = false;
          }

          systemEnergy = rawEnergy;
          energyInitialized = true;
        } else {
          // Energy is 0 but no power or very low power
          lastStoredEnergy = rawEnergy;
        }

        // Debug successful reads
        static float lastReportedEnergy = -1;
        if (abs(rawEnergy - lastReportedEnergy) >= 0.001 || debugCounter % 20 == 0) {
          if (useCalculatedEnergy) {
            Serial.println("📊 Calc Energy: " + String(calculatedEnergy, 4) + " kWh (PZEM stuck at 0)");
          } else {
            Serial.println("✅ Energy: " + String(rawEnergy, 4) + " kWh (attempt " + String(i + 1) + ", consecutive: " + String(consecutiveSuccessReads) + ")");
          }
          lastReportedEnergy = rawEnergy;
        }
        break;
      }

      // Print debug every few attempts
      if (debugCounter % 10 == 0 && i < 3) {
        Serial.print("⚠️  Energy attempt " + String(i + 1) + ": ");
        Serial.println(isnan(rawEnergy) ? "NaN" : String(rawEnergy, 4) + " kWh");
      }

      delay(100);
    }

    if (!energyReadSuccess) {
      consecutiveSuccessReads = 0;  // Reset consecutive counter

      // Keep last known value if read failed
      if (energyInitialized) {
        systemEnergy = lastValidEnergy;
      }

      energyReadAttempts++;

      // Print detailed failure info
      if (energyReadAttempts == 1 || energyReadAttempts % 20 == 0) {
        Serial.println("❌ Energy FAILED (attempt " + String(energyReadAttempts) + ")");
        Serial.println("   Last valid: " + String(lastValidEnergy, 4) + " kWh");
        Serial.println("   Initialized: " + String(energyInitialized ? "YES" : "NO"));
        Serial.println("   Power available: " + String(powerAvailable ? "YES" : "NO"));

        // Try to diagnose the issue
        if (!powerAvailable) {
          Serial.println("   ⚠️  No power - energy won't accumulate");
        } else if (systemPower < 1.0) {
          Serial.println("   ⚠️  Very low power (< 1W) - energy changes slowly");
        }
      }

      if (energyReadAttempts >= 60) {  // After 30 seconds (60 * 500ms)
        Serial.println("\n⚠️⚠️⚠️  ENERGY READING CRITICAL FAILURE ⚠️⚠️⚠️");
        Serial.println("    Consistently failing for 30+ seconds");
        Serial.println("    Possible causes:");
        Serial.println("    1. PZEM not connected properly");
        Serial.println("    2. PZEM firmware issue");
        Serial.println("    3. Serial communication interference");
        Serial.println("    4. PZEM energy register not responding");
        Serial.println("    Current workaround: Using last valid value\n");
        energyReadAttempts = 0;  // Reset counter
      }
    }
  }

  // ========== CALCULATED ENERGY FALLBACK ==========
  if (useCalculatedEnergy && powerAvailable && systemPower > 0) {
    unsigned long now = millis();
    unsigned long elapsed = now - lastEnergyCalcTime;

    // Calculate energy: Power (kW) × Time (hours)
    // elapsed in ms = elapsed / 1000 / 3600 = elapsed / 3,600,000 hours
    if (elapsed > 0) {
      float energyIncrement = (systemPower / 1000.0) * (elapsed / 3600000.0);
      calculatedEnergy += energyIncrement;
      lastEnergyCalcTime = now;
      systemEnergy = calculatedEnergy;
      energyInitialized = true;

      // Debug calculated energy growth
      static float lastPrintedCalcEnergy = -1;
      if (abs(calculatedEnergy - lastPrintedCalcEnergy) >= 0.001) {
        Serial.println("📈 Energy accumulated: " + String(calculatedEnergy, 4) + " kWh (+" + String(energyIncrement * 1000000, 4) + " Wh)");
        lastPrintedCalcEnergy = calculatedEnergy;
      }
    }
  } else if (useCalculatedEnergy) {
    // Reset calc time when power is off
    lastEnergyCalcTime = millis();
  }

  // DETEKSI LISTRIK MATI/HIDUP
  if (!isnan(v) && v > 80 && v < 300) {
    // ✅ LISTRIK HIDUP
    systemVoltage = v;

    if (!powerAvailable) {
      // LISTRIK BARU MENYALA!
      powerAvailable = true;
      powerStatus = "POWER RESTORED!";

      unsigned long outDuration = (millis() - powerLostTime) / 1000;

      Serial.println("\n╔═══════════════════════════════════╗");
      Serial.println("║  ⚡ LISTRIK KEMBALI! ⚡          ║");
      Serial.println("╚═══════════════════════════════════╝");
      Serial.println("Voltage: " + String(v, 1) + "V");
      Serial.println("Durasi padam: " + String(outDuration) + " detik\n");

      if (lcdWorking) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LISTRIK ON!");
        lcd.setCursor(0, 1);
        lcd.print("V:" + String(v, 0) + "V  HIDUP!");
      }

      delay(2000);
      powerStatus = "POWER ON";
    } else {
      // Listrik normal, update semua data
      powerStatus = "POWER ON";

      // UPDATE CURRENT (dengan threshold 10mA)
      if (!isnan(c) && c >= 0) {
        systemCurrent = (c < 0.01) ? 0.0 : c;
      }

      // UPDATE POWER - REALTIME TANPA DELAY!
      if (!isnan(p) && p >= 0) {
        systemPower = p;

        // Jika power dari sensor = 0 tapi ada current, hitung manual
        if (p < 0.5 && systemCurrent > 0.01) {
          systemPower = systemVoltage * systemCurrent * 0.95;
        }
      } else {
        // Jika gagal baca power, hitung dari V*I
        if (systemCurrent > 0.01) {
          systemPower = systemVoltage * systemCurrent * 0.95;
        } else {
          systemPower = 0.0;
        }
      }
    }

  } else {
    // ❌ LISTRIK MATI!
    if (powerAvailable) {
      // LISTRIK BARU MATI!
      powerAvailable = false;
      powerLostTime = millis();
      powerStatus = "POWER OUT!";

      Serial.println("\n╔═══════════════════════════════════╗");
      Serial.println("║  ⚠️  LISTRIK PADAM! ⚠️           ║");
      Serial.println("╚═══════════════════════════════════╝");
      Serial.println("Voltage: NaN (Tidak ada listrik)");
      Serial.println("Waktu: " + String(millis() / 1000) + "s\n");

      systemVoltage = 0.0;
      systemCurrent = 0.0;
      systemPower = 0.0;

      if (lcdWorking) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("!! LISTRIK OFF !!");
        lcd.setCursor(0, 1);
        lcd.print("Listrik MATI!");
      }
    } else {
      // Masih mati, hitung durasi
      unsigned long duration = (millis() - powerLostTime) / 1000;
      powerStatus = "POWER OUT - " + String(duration) + "s";

      if (lcdWorking && duration % 2 == 0) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("NO POWER!");
        lcd.setCursor(0, 1);
        lcd.print("Duration:" + String(duration) + "s");
      }
    }
  }
}

// ========== UPDATE LCD - REALTIME POWER! ==========
void updateLCD() {
  if (!lcdWorking) return;

  // DISPLAY CYCLE - GANTI TAMPILAN SETIAP 3 DETIK
  static unsigned long lastDisplayChange = 0;
  static int displayMode = 0; // 0: V+I, 1: P+E

  if (!powerAvailable) {
    // Tampilkan status power outage
    lcd.setCursor(0, 0);
    lcd.print("   TDK LISTRIK!  ");
    lcd.setCursor(0, 1);
    lcd.print(" Cek kabel PZEM  ");
    return;
  }

  // Cycle display setiap 3 detik
  if (millis() - lastDisplayChange >= 3000) {
    lastDisplayChange = millis();
    displayMode = (displayMode + 1) % 2; // Alternate between 0 and 1
    lcd.clear(); // Clear when switching modes
  }

  if (displayMode == 0) {
    // ========== DISPLAY MODE 1: VOLTAGE + CURRENT ==========
    // Line 1: Voltage
    lcd.setCursor(0, 0);
    lcd.print("V:");

    if (systemVoltage > 0) {
      int v = (int)systemVoltage;
      if (v < 100) lcd.print(" ");
      lcd.print(v);
      lcd.print("V");
    } else {
      lcd.print("---V");
    }

    // Line 2: Current
    lcd.setCursor(0, 1);
    lcd.print("I:");

    if (systemCurrent >= 1.0) {
      // Display in Amps
      if (systemCurrent < 10) lcd.print(" ");
      lcd.print(systemCurrent, 2);
      lcd.print("A     ");
    } else if (systemCurrent > 0.001) {
      // Display in mA
      int mA = (int)(systemCurrent * 1000);
      if (mA < 1000) lcd.print(" ");
      if (mA < 100) lcd.print(" ");
      if (mA < 10) lcd.print(" ");
      lcd.print(mA);
      lcd.print("mA");
    } else {
      lcd.print("0mA       ");
    }

  } else {
    // ========== DISPLAY MODE 2: POWER + ENERGY ==========
    // Line 1: Power
    lcd.setCursor(0, 0);
    lcd.print("P:");

    if (systemPower >= 1000) {
      // Display in kW
      lcd.print(systemPower / 1000, 2);
      lcd.print("kW   ");
    } else if (systemPower >= 100) {
      lcd.print((int)systemPower);
      lcd.print("W      ");
    } else if (systemPower >= 10) {
      lcd.print(systemPower, 1);
      lcd.print("W    ");
    } else if (systemPower >= 1.0) {
      lcd.print(systemPower, 1);
      lcd.print("W   ");
    } else {
      lcd.print("0W       ");
    }

    // Line 2: Energy (KWH) - 4 digit desimal agar perubahan terlihat!
    lcd.setCursor(0, 1);
    lcd.print("E:");

    // Selalu 4 digit desimal untuk melihat perubahan kecil
    lcd.print(systemEnergy, 4);
    lcd.print("kWh");

    // Indikator mode energy
    if (useCalculatedEnergy) {
      lcd.print("*");  // Tanda bintang = calculated mode
    }
  }
}

// ========== PRINT SYSTEM STATUS ==========
void printSystemStatus() {
  Serial.println("════════════════════════════════════════");
  Serial.println("  REALTIME STATUS");
  Serial.println("════════════════════════════════════════");
  Serial.println("Power Status: " + powerStatus);
  Serial.println("Voltage: " + String(systemVoltage, 1) + " V");
  Serial.println("Current: " + String(systemCurrent, 3) + " A (" + String(systemCurrent * 1000, 0) + " mA)");
  Serial.println("Power: " + String(systemPower, 2) + " W");

  // Energy with mode indicator
  String energyMode = useCalculatedEnergy ? " (CALCULATED)" : "";
  Serial.println("Energy: " + String(systemEnergy, 3) + " kWh" + energyMode + (energyInitialized ? " ✓" : " ⚠️"));
  if (!energyInitialized) {
    Serial.println("         └─ Last valid: " + String(lastValidEnergy, 3) + " kWh");
  }

  Serial.println("Sensor: " + String(sensorConnected ? "CONNECTED" : "DISCONNECTED"));

  // DETAILED DEBUG - RAW SENSOR READINGS
  if (sensorConnected && powerAvailable) {
    Serial.println("--- RAW SENSOR DEBUG ---");
    float rawV = pzem.voltage();
    float rawC = pzem.current();
    float rawP = pzem.power();
    float rawE = pzem.energy();
    float rawF = pzem.frequency();
    float rawPF = pzem.pf();

    Serial.println("Raw Voltage: " + String(isnan(rawV) ? "NaN" : String(rawV, 2)));
    Serial.println("Raw Current: " + String(isnan(rawC) ? "NaN" : String(rawC, 4)));
    Serial.println("Raw Power: " + String(isnan(rawP) ? "NaN" : String(rawP, 2)));
    Serial.println("Raw Energy: " + String(isnan(rawE) ? "NaN" : String(rawE, 3)));
    Serial.println("Raw Frequency: " + String(isnan(rawF) ? "NaN" : String(rawF, 1)));
    Serial.println("Raw PF: " + String(isnan(rawPF) ? "NaN" : String(rawPF, 2)));
    Serial.println("Calculated P: " + String(systemVoltage * systemCurrent * 0.95, 2) + " W");

    // Energy debug
    Serial.println("--- ENERGY STATUS ---");
    Serial.println("Mode: " + String(useCalculatedEnergy ? "CALCULATED (from power)" : "PZEM SENSOR"));
    Serial.println("Initialized: " + String(energyInitialized ? "YES" : "NO"));
    Serial.println("System Energy: " + String(systemEnergy, 4) + " kWh");
    Serial.println("Last Valid: " + String(lastValidEnergy, 4) + " kWh");
    if (useCalculatedEnergy) {
      Serial.println("Calc Energy: " + String(calculatedEnergy, 4) + " kWh");
    }
  }

  Serial.println("════════════════════════════════════════\n");
}

// ========== DASHBOARD HTML ==========
String getDashboardPage() {
  String html = R"=====(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Realtime Power Monitor</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            font-family: 'Segoe UI', sans-serif;
            padding: 20px;
            min-height: 100vh;
        }
        .container { max-width: 1200px; margin: 0 auto; }
        .header {
            background: white;
            border-radius: 15px;
            padding: 25px;
            margin-bottom: 20px;
            text-align: center;
            box-shadow: 0 10px 30px rgba(0,0,0,0.15);
        }
        .header h1 { color: #2c3e50; font-size: 2em; margin-bottom: 10px; }

        /* POWER STATUS INDICATOR */
        .power-indicator {
            display: inline-block;
            padding: 15px 30px;
            border-radius: 30px;
            font-weight: bold;
            font-size: 1.2em;
            margin-top: 15px;
            animation: pulse 2s infinite;
        }
        .power-on {
            background: linear-gradient(135deg, #d4edda 0%, #28a745 100%);
            color: #155724;
            box-shadow: 0 0 20px rgba(40, 167, 69, 0.5);
        }
        .power-off {
            background: linear-gradient(135deg, #f8d7da 0%, #dc3545 100%);
            color: #721c24;
            animation: blink 1s infinite;
            box-shadow: 0 0 20px rgba(220, 53, 69, 0.8);
        }
        .power-restored {
            background: linear-gradient(135deg, #d1ecf1 0%, #17a2b8 100%);
            color: #0c5460;
            animation: celebrate 0.5s infinite;
        }

        @keyframes pulse {
            0%, 100% { transform: scale(1); }
            50% { transform: scale(1.05); }
        }
        @keyframes blink {
            0%, 50% { opacity: 1; }
            51%, 100% { opacity: 0.3; }
        }
        @keyframes celebrate {
            0%, 100% { transform: scale(1) rotate(0deg); }
            25% { transform: scale(1.1) rotate(-5deg); }
            75% { transform: scale(1.1) rotate(5deg); }
        }

        .dashboard {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
            gap: 20px;
            margin-bottom: 20px;
        }
        .card {
            background: white;
            border-radius: 12px;
            padding: 25px;
            text-align: center;
            box-shadow: 0 8px 20px rgba(0,0,0,0.1);
            transition: transform 0.3s;
        }
        .card:hover { transform: translateY(-5px); }
        .card-icon { font-size: 2.5em; margin-bottom: 10px; }
        .card-value {
            font-size: 2.5em;
            font-weight: bold;
            color: #2c3e50;
            margin: 10px 0;
        }
        .card-unit { font-size: 0.5em; color: #7f8c8d; }
        .card-label { color: #666; font-size: 0.9em; margin-top: 5px; }
        .card-status {
            font-size: 0.85em;
            color: #95a5a6;
            margin-top: 8px;
        }

        /* WARNING CARD */
        .card-warning {
            border: 3px solid #dc3545;
            background: linear-gradient(135deg, #fff 0%, #ffe0e0 100%);
        }
        .card-warning .card-value { color: #dc3545; }

        /* SUCCESS CARD */
        .card-success {
            border: 3px solid #28a745;
            background: linear-gradient(135deg, #fff 0%, #e0ffe0 100%);
        }

        .controls {
            background: white;
            border-radius: 12px;
            padding: 25px;
            text-align: center;
            box-shadow: 0 8px 20px rgba(0,0,0,0.1);
        }
        .btn {
            background: linear-gradient(135deg, #4361ee 0%, #3a0ca3 100%);
            color: white;
            border: none;
            padding: 14px 28px;
            border-radius: 25px;
            font-size: 1em;
            font-weight: 600;
            cursor: pointer;
            margin: 5px;
            transition: all 0.3s;
        }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 5px 15px rgba(67, 97, 238, 0.4); }
        .btn-danger { background: linear-gradient(135deg, #f72585 0%, #b5179e 100%); }

        .update-info {
            margin-top: 15px;
            color: #666;
            font-size: 0.9em;
        }
        .live-indicator {
            display: inline-block;
            width: 10px;
            height: 10px;
            background: #28a745;
            border-radius: 50%;
            animation: pulse 1s infinite;
            margin-right: 5px;
        }

        /* ENERGY MODE BADGE */
        .energy-badge {
            display: inline-block;
            padding: 4px 10px;
            border-radius: 12px;
            font-size: 0.75em;
            font-weight: bold;
            margin-top: 5px;
            text-transform: uppercase;
        }
        .badge-calculated {
            background: linear-gradient(135deg, #ff9800 0%, #f57c00 100%);
            color: white;
            animation: glow 2s infinite;
        }
        .badge-sensor {
            background: linear-gradient(135deg, #4caf50 0%, #2e7d32 100%);
            color: white;
        }
        @keyframes glow {
            0%, 100% { box-shadow: 0 0 5px rgba(255, 152, 0, 0.5); }
            50% { box-shadow: 0 0 15px rgba(255, 152, 0, 0.8); }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>SISTEM MONITORING KONSUMSI ENERGI LISTRIK</h1>
            <p style="color:#666; margin:10px 0;">Deteksi Listrik Mati/Hidup Secara Realtime</p>
            <div id="powerIndicator" class="power-indicator power-on">
                🔌 MEMERIKSA...
            </div>
        </div>

        <div class="dashboard">
            <div class="card" id="voltageCard">
                <div class="card-icon">🔌</div>
                <div class="card-value" id="voltage">0.0<span class="card-unit">V</span></div>
                <div class="card-label">TEGANGAN</div>
                <div class="card-status" id="voltageStatus">Memeriksa...</div>
            </div>

            <div class="card">
                <div class="card-icon">⚡</div>
                <div class="card-value" id="current">0.000<span class="card-unit">A</span></div>
                <div class="card-label">ARUS</div>
                <div class="card-status" id="currentMa">0 mA</div>
            </div>

            <div class="card">
                <div class="card-icon">📊</div>
                <div class="card-value" id="power">0.00<span class="card-unit">W</span></div>
                <div class="card-label">DAYA</div>
                <div class="card-status" id="powerStatus">Tidak ada beban</div>
            </div>

            <div class="card">
                <div class="card-icon">🔋</div>
                <div class="card-value" id="energy">0.000<span class="card-unit">kWh</span></div>
                <div class="card-label">ENERGI</div>
                <div class="card-status" id="energyStatus">
                    Total konsumsi
                    <br>
                    <span id="energyBadge" class="energy-badge badge-sensor" style="display:none;">SENSOR</span>
                </div>
            </div>
        </div>

        <div class="controls">
            <button class="btn" onclick="refreshData()">🔄 Segarkan Sekarang</button>
            <button class="btn btn-danger" onclick="resetEnergy()">🔃 Reset Energi</button>
            <div class="update-info">
                <span class="live-indicator"></span>
                <strong>UPDATE LANGSUNG</strong> setiap 500ms |
                Terakhir: <span id="updateTime">--:--:--</span>
            </div>
        </div>
    </div>

    <script>
        let previousPowerState = null;

        function updateData() {
            fetch('/data')
                .then(r => r.json())
                .then(data => {
                    // UPDATE VALUES
                    document.getElementById('voltage').innerHTML =
                        data.voltage.toFixed(1) + '<span class="card-unit">V</span>';
                    document.getElementById('current').innerHTML =
                        data.current.toFixed(3) + '<span class="card-unit">A</span>';
                    document.getElementById('power').innerHTML =
                        data.power.toFixed(2) + '<span class="card-unit">W</span>';
                    document.getElementById('energy').innerHTML =
                        data.energy.toFixed(4) + '<span class="card-unit">kWh</span>';

                    // ENERGY MODE BADGE
                    const energyBadge = document.getElementById('energyBadge');
                    if (data.energyMode === 'CALCULATED') {
                        energyBadge.textContent = 'HITUNG';
                        energyBadge.className = 'energy-badge badge-calculated';
                        energyBadge.style.display = 'inline-block';
                    } else if (data.energyMode === 'SENSOR') {
                        energyBadge.textContent = 'SENSOR';
                        energyBadge.className = 'energy-badge badge-sensor';
                        energyBadge.style.display = 'inline-block';
                    } else {
                        energyBadge.style.display = 'none';
                    }

                    // CURRENT IN mA
                    document.getElementById('currentMa').textContent =
                        (data.current * 1000).toFixed(0) + ' mA';

                    // POWER STATUS
                    const powerIndicator = document.getElementById('powerIndicator');
                    const voltageCard = document.getElementById('voltageCard');

                    if (data.powerAvailable) {
                        // ✅ POWER ON
                        powerIndicator.textContent = '✅ LISTRIK HIDUP - ' + data.voltage.toFixed(0) + 'V';
                        powerIndicator.className = 'power-indicator power-on';
                        voltageCard.className = 'card card-success';
                        document.getElementById('voltageStatus').textContent = 'Normal';

                        // Deteksi power restored
                        if (previousPowerState === false) {
                            // POWER BARU HIDUP!
                            powerIndicator.textContent = '⚡ LISTRIK KEMBALI!';
                            powerIndicator.className = 'power-indicator power-restored';
                            playNotificationSound();
                            setTimeout(() => {
                                powerIndicator.textContent = '✅ LISTRIK HIDUP - ' + data.voltage.toFixed(0) + 'V';
                                powerIndicator.className = 'power-indicator power-on';
                            }, 3000);
                        }
                    } else {
                        // ❌ POWER OFF
                        powerIndicator.textContent = '⚠️ ' + data.powerStatus;
                        powerIndicator.className = 'power-indicator power-off';
                        voltageCard.className = 'card card-warning';
                        document.getElementById('voltageStatus').textContent = 'Tidak ada listrik!';

                        // Deteksi power baru mati
                        if (previousPowerState === true) {
                            // POWER BARU MATI!
                            playAlertSound();
                        }
                    }

                    previousPowerState = data.powerAvailable;

                    // LOAD STATUS
                    if (data.power < 1) {
                        document.getElementById('powerStatus').textContent = 'Tidak ada beban';
                    } else if (data.power < 10) {
                        document.getElementById('powerStatus').textContent = 'Beban kecil';
                    } else if (data.power < 100) {
                        document.getElementById('powerStatus').textContent = 'Beban sedang';
                    } else {
                        document.getElementById('powerStatus').textContent = 'Beban besar';
                    }

                    // UPDATE TIME
                    document.getElementById('updateTime').textContent =
                        new Date().toLocaleTimeString();
                })
                .catch(err => {
                    console.error('Update error:', err);
                    document.getElementById('powerIndicator').textContent = '❌ KESALAHAN KONEKSI';
                    document.getElementById('powerIndicator').className = 'power-indicator power-off';
                });
        }

        function playNotificationSound() {
            // Play sound when power restored (optional)
            console.log('🔔 LISTRIK KEMBALI!');
        }

        function playAlertSound() {
            // Play alert when power lost (optional)
            console.log('🚨 LISTRIK PADAM!');
        }

        function refreshData() {
            updateData();
        }

        function resetEnergy() {
            if (!confirm('Reset penghitung energi ke 0?')) return;
            fetch('/reset')
                .then(r => r.text())
                .then(result => {
                    alert(result);
                    updateData();
                })
                .catch(err => alert('Reset gagal: ' + err));
        }

        // AUTO UPDATE EVERY 500ms (REALTIME!)
        setInterval(updateData, 500);

        // INITIAL LOAD
        updateData();
    </script>
</body>
</html>
)=====";
  return html;
}