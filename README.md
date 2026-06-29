# Arduino Nano + FPM10A Biometric Reader

## Wiring (FPM10A → Arduino Nano)

| Kabel FPM10A (warna) | Pin Arduino Nano |
|-----------------------|-------------------|
| VCC (Merah/Red)       | **3.3V**          |
| TX  (Kuning/Yellow)   | **D2**            |
| RX  (Hijau/Green)     | **D3**            |
| GND (Hitam/Black)     | **GND**           |

> **Catatan**: FPM10A disupply 3.3V dari Arduino Nano, bukan 5V.
> Jika kabel bawaan FPM10A female (lubang), gunakan pin header male
> sebagai penyambung ke kabel jumper female-to-female.

## Perintah (Serial Monitor 9600 baud)

| Key | Fungsi                     |
|-----|----------------------------|
| `e` | Enroll sidik jari baru     |
| `m` | Scan & cocokkan sidik jari |
| `d` | Hapus sidik jari by ID     |
| `l` | List semua sidik jari      |

## Instalasi Library

```bash
arduino-cli lib install "Adafruit Fingerprint Sensor Library"
```

## Compile & Upload

```bash
# Compile
./build.sh compile

# Upload ke Arduino
./build.sh upload

# Serial monitor
./build.sh monitor
```

Atau manual:

```bash
# Compile
arduino-cli compile --fqbn arduino:avr:nano arduino-nano-biometrik.ino

# Upload (ganti /dev/ttyUSB0 sesuai port)
arduino-cli compile --fqbn arduino:avr:nano --upload -p /dev/ttyUSB0 arduino-nano-biometrik.ino

# Monitor
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=9600
```
