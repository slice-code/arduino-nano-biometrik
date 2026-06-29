/*
 * Arduino Nano + FPM10A Biometric Fingerprint Reader
 * 
 * Wiring (FPM10A → Arduino Nano):
 *   VCC (Red)     → 3.3V
 *   TX  (Yellow)  → D2
 *   RX  (Green)   → D3
 *   GND (Black)   → GND
 * 
 * Commands via Serial Monitor (9600 baud):
 *   e   - Enroll new fingerprint
 *   m   - Scan & match fingerprint
 *   d   - Delete fingerprint by ID
 *   l   - List all stored fingerprints
 */

#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>

#define FPM_RX  2
#define FPM_TX  3
#define FPM_BAUD 57600

SoftwareSerial fpmSerial(FPM_RX, FPM_TX);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fpmSerial);

int fingerprintID = 0;

void setup() {
  Serial.begin(9600);
  while (!Serial);

  finger.begin(FPM_BAUD);
  delay(250);

  Serial.println(F("\n=== FPM10A Biometric Reader ==="));

  if (finger.verifyPassword()) {
    Serial.println(F("Sensor OK | Fingerprint sensor terdeteksi"));
  } else {
    Serial.println(F("ERROR: Sensor tidak ditemukan!"));
    Serial.println(F("Periksa wiring: VCC→3.3V, TX→D2, RX→D3, GND→GND"));
    while (1) { delay(1000); }
  }

  finger.getTemplateCount();
  if (finger.templateCount == 0) {
    Serial.println(F("Belum ada sidik jari tersimpan."));
  } else {
    Serial.print(F("Jumlah sidik jari tersimpan: "));
    Serial.println(finger.templateCount);
  }

  Serial.println(F("\nPerintah: e=enroll | m=match | d=delete | l=list"));
}

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();
    while (Serial.available()) Serial.read();

    switch (cmd) {
      case 'e':
        enrollFingerprint();
        break;
      case 'm':
        matchFingerprint();
        break;
      case 'd':
        deleteFingerprint();
        break;
      case 'l':
        listFingerprints();
        break;
      default:
        Serial.println(F("Perintah tidak dikenal. Gunakan: e, m, d, l"));
        break;
    }
    Serial.println(F("\nPerintah: e=enroll | m=match | d=delete | l=list"));
  }
}

// ==================== ENROLL ====================
void enrollFingerprint() {
  Serial.println(F("\n--- ENROLL SIDIK JARI ---"));

  fingerprintID = -1;
  while (fingerprintID < 1 || fingerprintID > 127) {
    Serial.print(F("Masukkan ID (1-127): "));
    fingerprintID = readNumber();
  }

  if (finger.loadModel(fingerprintID) == FINGERPRINT_OK) {
    Serial.print(F("ID #")); Serial.print(fingerprintID);
    Serial.println(F(" sudah terpakai. Hapus dulu (d) atau pilih ID lain."));
    return;
  }

  Serial.println(F("Tempelkan jari ke sensor..."));
  if (captureFinger(1) == -1) return;

  Serial.println(F("Angkat jari..."));
  delay(1500);
  Serial.println(F("Tempelkan jari yang SAMA lagi..."));
  if (captureFinger(2) == -1) return;

  if (finger.createModel() != FINGERPRINT_OK) {
    Serial.println(F("Gagal membuat model. Coba lagi."));
    return;
  }

  if (finger.storeModel(fingerprintID) != FINGERPRINT_OK) {
    Serial.println(F("Gagal menyimpan sidik jari."));
    return;
  }

  Serial.print(F("BERHASIL! Sidik jari tersimpan di ID #"));
  Serial.println(fingerprintID);
}

int captureFinger(int attempt) {
  while (finger.getImage() != FINGERPRINT_OK) {
    delay(100);
  }

  if (finger.image2Tz(attempt) != FINGERPRINT_OK) {
    Serial.println(F("Gagal konversi gambar. Coba lagi."));
    return -1;
  }
  return 0;
}

// ==================== MATCH ====================
void matchFingerprint() {
  Serial.println(F("\n--- SCAN SIDIK JARI ---"));
  Serial.println(F("Tempelkan jari ke sensor..."));

  while (finger.getImage() != FINGERPRINT_OK) {
    delay(50);
  }

  if (finger.image2Tz() != FINGERPRINT_OK) {
    Serial.println(F("Gagal konversi gambar."));
    return;
  }

  finger.fingerFastSearch();
  if (finger.fingerID == 0) {
    Serial.println(F("HASIL: Tidak cocok dengan database."));
    return;
  }

  Serial.print(F("HASIL: Cocok! ID #"));
  Serial.print(finger.fingerID);
  Serial.print(F(" | Confidence: "));
  Serial.println(finger.confidence);
}

// ==================== DELETE ====================
void deleteFingerprint() {
  Serial.println(F("\n--- HAPUS SIDIK JARI ---"));
  Serial.print(F("Masukkan ID yang akan dihapus (1-127): "));

  int id = readNumber();
  if (id < 1 || id > 127) {
    Serial.println(F("ID tidak valid."));
    return;
  }

  Serial.print(F("ID #")); Serial.print(id);

  if (finger.loadModel(id) != FINGERPRINT_OK) {
    Serial.println(F(" -> ID tidak ditemukan."));
    return;
  }

  if (finger.deleteModel(id) != FINGERPRINT_OK) {
    Serial.println(F(" -> Gagal menghapus."));
    return;
  }

  Serial.println(F(" -> BERHASIL dihapus."));
}

// ==================== LIST ====================
void listFingerprints() {
  Serial.println(F("\n--- DAFTAR SIDIK JARI ---"));

  finger.getTemplateCount();
  if (finger.templateCount == 0) {
    Serial.println(F("Database kosong."));
    return;
  }

  Serial.print(F("Total tersimpan: "));
  Serial.println(finger.templateCount);

  for (int i = 1; i <= 127; i++) {
    if (finger.loadModel(i) == FINGERPRINT_OK) {
      Serial.print(F("  ID #")); Serial.println(i);
    }
  }
}

// ==================== UTILITY ====================
int readNumber() {
  while (!Serial.available());
  int num = Serial.parseInt();
  while (Serial.available()) Serial.read();

  if (num == 0) {
    Serial.println(F("Input angka tidak valid."));
    return -1;
  }
  return num;
}
