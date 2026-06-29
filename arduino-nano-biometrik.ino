/*
 * =====================================================================
 * Arduino Nano + FPM10A Biometric Fingerprint Reader
 * =====================================================================
 *
 * Deskripsi:
 *   Alat pembaca sidik jari menggunakan sensor optik FPM10A yang
 *   dikendalikan oleh Arduino Nano. Hasil pemindaian dikirim ke
 *   komputer melalui komunikasi Serial USB (9600 baud).
 *
 * Fitur:
 *   - Enroll     : Mendaftarkan sidik jari baru ke database sensor
 *   - Match      : Memindai dan mencocokkan sidik jari dengan database
 *   - Delete     : Menghapus sidik jari dari database berdasarkan ID
 *   - List       : Menampilkan semua ID sidik jari yang tersimpan
 *
 * Wiring (FPM10A → Arduino Nano):
 *   VCC (Merah)   → 3.3V      (suplai daya sensor, HARUS 3.3V)
 *   TX  (Kuning)  → D2        (data dari sensor ke Arduino)
 *   RX  (Hijau)   → D3        (data dari Arduino ke sensor)
 *   GND (Hitam)   → GND       (ground bersama)
 *
 * Library yang dibutuhkan:
 *   - Adafruit Fingerprint Sensor Library (v2.1.4+)
 *   - SoftwareSerial (bawaan Arduino)
 *
 * Kapasitas database FPM10A: 127 sidik jari (ID 1-127)
 * Baudrate komunikasi sensor: 57600 bps (default FPM10A)
 *
 * Perintah via Serial Monitor (9600 baud):
 *   e - Enroll sidik jari baru
 *   m - Scan & cocokkan sidik jari
 *   d - Hapus sidik jari berdasarkan ID
 *   l - Tampilkan daftar semua sidik jari tersimpan
 * =====================================================================
 */

// ---------------------------------------------------------------------------
// LIBRARY & KONFIGURASI PIN
// ---------------------------------------------------------------------------

#include <Adafruit_Fingerprint.h>  // Library komunikasi sensor FPM10A
#include <SoftwareSerial.h>        // Library serial software (pin bebas)

// Pin yang digunakan untuk komunikasi serial dengan sensor FPM10A
// D2 sebagai RX (menerima data dari TX sensor)
// D3 sebagai TX (mengirim data ke RX sensor)
#define FPM_RX  2
#define FPM_TX  3
#define FPM_BAUD 57600              // Baudrate default sensor FPM10A

// ---------------------------------------------------------------------------
// OBJEK GLOBAL
// ---------------------------------------------------------------------------

// Membuat jalur komunikasi serial software pada pin D2 dan D3
SoftwareSerial fpmSerial(FPM_RX, FPM_TX);

// Objek sensor sidik jari, semua perintah ke sensor melalui objek ini
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fpmSerial);

// Variabel global untuk menyimpan ID sidik jari saat enroll
int fingerprintID = 0;

// =====================================================================
// SETUP - Inisialisasi Awal
// =====================================================================
void setup() {
  // Inisialisasi komunikasi serial ke komputer (USB)
  // Baudrate 9600 adalah standar Serial Monitor Arduino
  Serial.begin(9600);

  // Tunggu sampai koneksi serial benar-benar siap
  // (penting untuk board native USB, tidak masalah untuk Nano)
  while (!Serial);

  // Inisialisasi komunikasi dengan sensor FPM10A
  // Baudrate sensor biasanya 57600 (default pabrik)
  finger.begin(FPM_BAUD);
  delay(250);  // Jeda singkat agar sensor stabil setelah inisialisasi

  Serial.println(F("\n=== FPM10A Biometric Reader ==="));

  // Verifikasi koneksi ke sensor dengan mengirim password default (0x00000000)
  // Jika gagal, kemungkinan wiring salah atau sensor rusak/tidak terhubung
  if (finger.verifyPassword()) {
    Serial.println(F("Sensor OK | Fingerprint sensor terdeteksi"));
  } else {
    // Sensor tidak merespon → tampilkan petunjuk wiring
    Serial.println(F("ERROR: Sensor tidak ditemukan!"));
    Serial.println(F("Periksa wiring: VCC→3.3V, TX→D2, RX→D3, GND→GND"));
    while (1) { delay(1000); }  // Hentikan program (infinite loop)
  }

  // Ambil jumlah template sidik jari yang sudah tersimpan di sensor
  finger.getTemplateCount();
  if (finger.templateCount == 0) {
    Serial.println(F("Belum ada sidik jari tersimpan."));
  } else {
    Serial.print(F("Jumlah sidik jari tersimpan: "));
    Serial.println(finger.templateCount);
  }

  // Tampilkan menu perintah yang tersedia
  Serial.println(F("\nPerintah: e=enroll | m=match | d=delete | l=list"));
}

// =====================================================================
// LOOP - Menunggu Perintah dari Serial
// =====================================================================
void loop() {
  // Cek apakah ada data masuk dari Serial Monitor
  if (Serial.available()) {
    char cmd = Serial.read();           // Baca 1 karakter perintah
    while (Serial.available()) Serial.read();  // Buang sisa data di buffer

    // Jalankan fungsi sesuai karakter perintah yang diterima
    switch (cmd) {
      case 'e':
        enrollFingerprint();            // Daftarkan sidik jari baru
        break;
      case 'm':
        matchFingerprint();             // Pindai & cocokkan sidik jari
        break;
      case 'd':
        deleteFingerprint();            // Hapus sidik jari berdasarkan ID
        break;
      case 'l':
        listFingerprints();             // Tampilkan daftar ID tersimpan
        break;
      default:
        // Karakter selain e/m/d/l tidak dikenali
        Serial.println(F("Perintah tidak dikenal. Gunakan: e, m, d, l"));
        break;
    }
    // Tampilkan kembali menu setelah selesai menjalankan perintah
    Serial.println(F("\nPerintah: e=enroll | m=match | d=delete | l=list"));
  }
}

// =====================================================================
// ENROLL - Mendaftarkan Sidik Jari Baru
// =====================================================================
void enrollFingerprint() {
  Serial.println(F("\n--- ENROLL SIDIK JARI ---"));

  // Minta user memasukkan ID untuk sidik jari yang akan didaftarkan
  // ID valid: 1 sampai 127 (kapasitas maksimum FPM10A)
  fingerprintID = -1;
  while (fingerprintID < 1 || fingerprintID > 127) {
    Serial.print(F("Masukkan ID (1-127): "));
    fingerprintID = readNumber();       // Baca angka dari Serial Monitor
  }

  // Cek apakah ID yang dipilih sudah terpakai
  // loadModel() mencoba memuat template dari ID tersebut
  if (finger.loadModel(fingerprintID) == FINGERPRINT_OK) {
    Serial.print(F("ID #")); Serial.print(fingerprintID);
    Serial.println(F(" sudah terpakai. Hapus dulu (d) atau pilih ID lain."));
    return;  // Batalkan enroll, ID sudah ada isinya
  }

  // --- Langkah 1: Ambil gambar sidik jari pertama ---
  // Sensor akan menunggu jari ditempelkan, lalu mengambil gambar
  Serial.println(F("Tempelkan jari ke sensor..."));
  if (captureFinger(1) == -1) return;   // -1 berarti gagal

  // --- Langkah 2: Minta user mengangkat jari ---
  // Jeda 1.5 detik agar user sempat mengangkat dan menempelkan ulang
  Serial.println(F("Angkat jari..."));
  delay(1500);

  // --- Langkah 3: Ambil gambar sidik jari kedua (konfirmasi) ---
  // Sidik jari yang SAMA harus ditempelkan dua kali untuk verifikasi
  Serial.println(F("Tempelkan jari yang SAMA lagi..."));
  if (captureFinger(2) == -1) return;   // -1 berarti gagal

  // --- Langkah 4: Gabungkan dua gambar menjadi model sidik jari ---
  // Sensor menggabungkan dua hasil pemindaian menjadi satu template
  if (finger.createModel() != FINGERPRINT_OK) {
    Serial.println(F("Gagal membuat model. Coba lagi."));
    return;
  }

  // --- Langkah 5: Simpan model ke database sensor ---
  // Template disimpan di memori internal FPM10A pada ID yang dipilih
  if (finger.storeModel(fingerprintID) != FINGERPRINT_OK) {
    Serial.println(F("Gagal menyimpan sidik jari."));
    return;
  }

  // Enroll berhasil!
  Serial.print(F("BERHASIL! Sidik jari tersimpan di ID #"));
  Serial.println(fingerprintID);
}

/*
 * Fungsi pembantu: menangkap gambar sidik jari dari sensor
 * Parameter attempt: 1 = gambar pertama, 2 = gambar kedua
 * Return: 0 jika berhasil, -1 jika gagal
 */
int captureFinger(int attempt) {
  // Loop terus sampai sensor berhasil mendapatkan gambar jari
  // getImage() akan return FINGERPRINT_OK saat jari terdeteksi
  while (finger.getImage() != FINGERPRINT_OK) {
    delay(100);  // Delay kecil agar tidak spam polling sensor
  }

  // Konversi gambar mentah menjadi template karakteristik (image2Tz)
  // Parameter attempt: buffer 1 atau 2 di memori sensor (untuk 2x scan)
  if (finger.image2Tz(attempt) != FINGERPRINT_OK) {
    Serial.println(F("Gagal konversi gambar. Coba lagi."));
    return -1;
  }
  return 0;
}

// =====================================================================
// MATCH - Mencocokkan Sidik Jari dengan Database
// =====================================================================
void matchFingerprint() {
  Serial.println(F("\n--- SCAN SIDIK JARI ---"));
  Serial.println(F("Tempelkan jari ke sensor..."));

  // Tunggu sampai sensor mendeteksi dan mengambil gambar jari
  // Loop tanpa henti selama belum ada jari ditempelkan
  while (finger.getImage() != FINGERPRINT_OK) {
    delay(50);
  }

  // Konversi gambar mentah ke template karakteristik (buffer 1)
  if (finger.image2Tz() != FINGERPRINT_OK) {
    Serial.println(F("Gagal konversi gambar."));
    return;
  }

  // Cari kecocokan di seluruh database (fast search = lebih cepat)
  // Hasil pencarian disimpan di finger.fingerID dan finger.confidence
  finger.fingerFastSearch();

  // Jika fingerID == 0, artinya tidak ada yang cocok di database
  if (finger.fingerID == 0) {
    Serial.println(F("HASIL: Tidak cocok dengan database."));
    return;
  }

  // Sidik jari cocok! Tampilkan ID dan tingkat kepercayaan (confidence)
  // Confidence: 0-255, semakin tinggi semakin yakin cocok
  Serial.print(F("HASIL: Cocok! ID #"));
  Serial.print(finger.fingerID);
  Serial.print(F(" | Confidence: "));
  Serial.println(finger.confidence);
}

// =====================================================================
// DELETE - Menghapus Sidik Jari dari Database
// =====================================================================
void deleteFingerprint() {
  Serial.println(F("\n--- HAPUS SIDIK JARI ---"));
  Serial.print(F("Masukkan ID yang akan dihapus (1-127): "));

  // Baca ID yang ingin dihapus dari Serial Monitor
  int id = readNumber();
  if (id < 1 || id > 127) {
    Serial.println(F("ID tidak valid."));
    return;
  }

  Serial.print(F("ID #")); Serial.print(id);

  // Cek apakah ID tersebut ada di database
  // loadModel() mencoba memuat template, gagal berarti ID kosong
  if (finger.loadModel(id) != FINGERPRINT_OK) {
    Serial.println(F(" -> ID tidak ditemukan."));
    return;
  }

  // Hapus template dari memori sensor
  // deleteModel() menghapus permanen, tidak bisa dikembalikan
  if (finger.deleteModel(id) != FINGERPRINT_OK) {
    Serial.println(F(" -> Gagal menghapus."));
    return;
  }

  Serial.println(F(" -> BERHASIL dihapus."));
}

// =====================================================================
// LIST - Menampilkan Semua Sidik Jari Tersimpan
// =====================================================================
void listFingerprints() {
  Serial.println(F("\n--- DAFTAR SIDIK JARI ---"));

  // Ambil jumlah template dari sensor
  finger.getTemplateCount();
  if (finger.templateCount == 0) {
    Serial.println(F("Database kosong."));
    return;
  }

  Serial.print(F("Total tersimpan: "));
  Serial.println(finger.templateCount);

  // Loop dari ID 1 sampai 127 (kapasitas maksimum FPM10A)
  // Coba muat setiap ID, jika berhasil berarti ID tersebut terisi
  for (int i = 1; i <= 127; i++) {
    if (finger.loadModel(i) == FINGERPRINT_OK) {
      Serial.print(F("  ID #")); Serial.println(i);
    }
  }
}

// =====================================================================
// UTILITY - Baca Angka dari Serial Monitor
// =====================================================================
int readNumber() {
  // Tunggu sampai ada data masuk dari Serial Monitor
  while (!Serial.available());

  // parseInt() membaca karakter numerik dan mengonversi jadi integer
  // Membaca sampai ditemukan karakter non-angka atau timeout 1 detik
  int num = Serial.parseInt();

  // Bersihkan sisa karakter di buffer serial
  while (Serial.available()) Serial.read();

  // parseInt() mengembalikan 0 jika tidak ada angka valid atau timeout
  if (num == 0) {
    Serial.println(F("Input angka tidak valid."));
    return -1;
  }
  return num;
}
