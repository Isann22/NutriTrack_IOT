#include <HX711_ADC.h>

// ## 1. PENGATURAN LOAD CELL ##
// Definisikan pin yang Anda gunakan untuk DT dan SCK
const int LOADCELL_DOUT_PIN = 4;
const int LOADCELL_SCK_PIN = 5;

// ==========================================================
// ==   FAKTOR KALIBRASI ANDA YANG SUDAH DIPERBARUII        ==
// ==========================================================
// Nilai ini didapat dari proses kalibrasi untuk mengatasi
// kesalahan pengukuran sebesar 9 gram.
float faktor_kalibrasi = 416.05;
// ==========================================================

// Inisialisasi objek load cell
HX711_ADC LoadCell(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

void setup() {
  // Mulai komunikasi serial untuk menampilkan data ke komputer
  Serial.begin(115200);
  Serial.println("\nMemulai program timbangan...");

  // Inisialisasi Load Cell
  LoadCell.begin();
  Serial.println("Memulai timbangan, mohon tunggu...");

  // Waktu tunggu 2 detik untuk stabilisasi awal dan melakukan tare (nol)
  LoadCell.start(2000, true);
  if (LoadCell.getTareTimeoutFlag()) {
    Serial.println("-> Timeout, gagal memulai timbangan. Cek perkabelan.");
  } else {
    Serial.println("-> Timbangan berhasil dimulai dan di-tare.");
  }
  
  // Catatan: setCalFactor() tidak digunakan karena kita menghitung manual di loop
  // untuk memastikan kompatibilitas dengan versi library Anda.

  Serial.println("-> Timbangan siap. Letakkan beban untuk melihat hasilnya.");
}

void loop() {
  // Selalu update pembacaan sensor untuk mendapatkan data terbaru
  LoadCell.update();

  // Variabel untuk menyimpan berat
  float weight = 0;

  // Pastikan faktor kalibrasi bukan nol untuk menghindari error
  if (faktor_kalibrasi != 0) {
    // KOREKSI 1: Hitung berat secara manual.
    // getData() mengambil nilai mentah, lalu dibagi faktor kalibrasi.
    weight = LoadCell.getData() / faktor_kalibrasi;
  }
  
  // KOREKSI 2: Logika "Dead Zone" untuk mengatasi offset nol.
  // Nama variabel disesuaikan menjadi 'weight'.
  if (abs(weight) < 0.5) {
    weight = 0.00;
  }

  // Tampilkan berat ke Serial Monitor
  Serial.print("Berat: ");
  Serial.print(weight, 1); // Tampilkan dengan 1 angka di belakang koma
  Serial.println(" g");
  
  // Beri jeda 1 detik agar pembacaan tidak terlalu cepat
  delay(1000);
}
