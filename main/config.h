#ifndef CONFIG_H
#define CONFIG_H

// --- 1. PENGATURAN JARINGAN ---
#define WIFI_SSID "A15"
#define WIFI_PASSWORD "12345678"

// --- 2. PENGATURAN IP STATIS ---
//
IPAddress staticIP(10,31,187,218);
IPAddress gateway(10,31,187,2);
IPAddress subnet(255, 255, 255, 0);

// --- 3. PENGATURAN LOAD CELL ---
#define LOADCELL_DOUT_PIN 4
#define LOADCELL_SCK_PIN 5
#define FAKTOR_KALIBRASI 416.05 

#define SECRET_API_KEY "w9zR4tY7pL-sK3vJ_bN2gE1xV6hC8fA0"
#endif
