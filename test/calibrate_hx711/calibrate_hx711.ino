



/*
 * =================================================================
 * KODE KALIBRASI OTOMATIS (WIZARD) UNTUK HX711
 * =================================================================
 * CARA KERJA:
 * 1. Upload kode ini ke board Anda.
 * 2. Buka Serial Monitor (baud rate 9600).
 * 3. Ikuti 2 langkah mudah yang ditampilkan di layar untuk
 * menemukan faktor kalibrasi secara otomatis.
 * =================================================================
*/

#include <Arduino.h>
#include "HX711.h"

// Pin yang digunakan sama seperti di kode Anda
const int pinDT_loadcell = 4;
const int pinSCK_loadcell = 5;
HX711 scale_loadcell;

void setup() {
  Serial.begin(115200);
  scale_loadcell.begin(pinDT_loadcell, pinSCK_loadcell);

  Serial.println("==============================================");
  Serial.println("       WIZARD KALIBRASI TIMBANGAN OTOMATIS      ");
  Serial.println("==============================================");
  Serial.println("Memulai timbangan, mohon tunggu...");

  // Pastikan skala diatur ke 1 untuk membaca nilai mentah (raw)
  scale_loadcell.set_scale();
  
  Serial.println("Timbangan siap.");
  Serial.println();

  // --- LANGKAH 1: PENGUKURAN TARE (TITIK NOL) ---
  Serial.println("LANGKAH 1: Mengukur Titik Nol (Tare)");
  Serial.println("----------------------------------------------");
  Serial.println(">>> Pastikan TIDAK ADA BEBAN di atas timbangan.");
  Serial.print(">>> Jika sudah siap, tekan 'Enter' di keyboard Anda...");
  
  while (Serial.available() == 0); // Menunggu pengguna menekan Enter
  Serial.readStringUntil('\n'); // Membersihkan buffer serial
  
  Serial.println("OK. Mengambil data titik nol, mohon tunggu...");
  // Ambil rata-rata dari 20 bacaan mentah untuk stabilitas
  long tare_reading = scale_loadcell.read_average(20);
  Serial.print("Nilai mentah titik nol (tare): ");
  Serial.println(tare_reading);
  Serial.println("----------------------------------------------\n");

  // --- LANGKAH 2: PENGUKURAN BEBAN REFERENSI ---
  Serial.println("LANGKAH 2: Mengukur Beban Referensi");
  Serial.println("----------------------------------------------");
  Serial.println(">>> Letakkan sebuah beban dengan BERAT YANG DIKETAHUI di atas timbangan.");
  Serial.print(">>> Ketik berat beban tersebut dalam GRAM (contoh: 100), lalu tekan 'Enter': ");

  while (Serial.available() == 0); // Menunggu pengguna memasukkan berat
  float known_weight = Serial.parseFloat();
  Serial.readStringUntil('\n'); // Membersihkan buffer serial
  
  Serial.print("\nOK. Berat referensi diterima: ");
  Serial.print(known_weight);
  Serial.println(" gram.");
  Serial.println("Mengambil data dengan beban, mohon tunggu...");
  // Ambil rata-rata dari 20 bacaan mentah lagi, kali ini dengan beban
  long reading_with_weight = scale_loadcell.read_average(20);
  Serial.print("Nilai mentah dengan beban: ");
  Serial.println(reading_with_weight);
  Serial.println("----------------------------------------------\n");

  // --- LANGKAH 3: PERHITUNGAN FAKTOR KALIBRASI ---
  Serial.println("LANGKAH 3: Perhitungan");
  Serial.println("----------------------------------------------");
  
  // Hitung selisih pembacaan
  long raw_reading_difference = reading_with_weight - tare_reading;
  
  // Hitung faktor kalibrasi
  float calibration_factor = (float)raw_reading_difference / known_weight;

  Serial.println("================== SELESAI ==================");
  Serial.print(">> FAKTOR KALIBRASI ANDA ADALAH: ");
  Serial.println(calibration_factor, 4); // Tampilkan 4 angka di belakang koma
  Serial.println("==============================================");
  Serial.println("\nSalin angka di atas dan gunakan pada kode proyek utama Anda.");
}

void loop() {
  // Loop dibiarkan kosong karena proses kalibrasi hanya perlu berjalan sekali.
}
