#!/usr/bin/env python3
"""
Script pengecekan modul sensor sidik jari FPM10A via Arduino Nano.
Komunikasi: USB Serial 9600 baud ke Arduino Nano.
"""

import serial
import time
import sys
import os

PORT = "/dev/ttyUSB0"
BAUD = 57600
TIMEOUT = 3.0


def find_port():
    """Cari port Arduino Nano yang tersedia."""
    candidates = ["/dev/ttyUSB0", "/dev/ttyUSB1", "/dev/ttyACM0", "/dev/ttyACM1"]
    for p in candidates:
        if os.path.exists(p):
            return p
    return None


def reset_arduino(ser):
    """Reset Arduino Nano via DTR toggle."""
    ser.setDTR(False)
    time.sleep(0.1)
    ser.setDTR(True)
    time.sleep(2.0)  # Tunggu board restart + setup() selesai


def flush_input(ser):
    """Buang semua data di buffer input."""
    ser.reset_input_buffer()
    while ser.in_waiting:
        ser.read(ser.in_waiting)


def read_until(ser, timeout=5.0):
    """Baca semua output serial sampai timeout."""
    ser.timeout = 0.2
    lines = []
    start = time.time()
    buffer = b""
    while time.time() - start < timeout:
        chunk = ser.read(256)
        if chunk:
            buffer += chunk
            # Split on newlines
            while b"\n" in buffer:
                line, buffer = buffer.split(b"\n", 1)
                line = line.decode("utf-8", errors="replace").strip()
                if line:
                    lines.append(line)
        else:
            time.sleep(0.1)
    ser.timeout = TIMEOUT
    return lines


def main():
    port = PORT
    if not os.path.exists(port):
        port = find_port()
        if not port:
            print("ERROR: Port serial tidak ditemukan.")
            print("Pastikan Arduino Nano terhubung via USB.")
            sys.exit(1)

    print(f"🔍 Mengecek sensor sidik jari FPM10A...")
    print(f"   Port : {port}")
    print(f"   Baud : {BAUD}")
    print()

    try:
        ser = serial.Serial(port, BAUD, timeout=TIMEOUT, exclusive=True)
    except serial.SerialException as e:
        print(f"ERROR: Gagal membuka port {port}: {e}")
        sys.exit(1)

    try:
        # Reset Arduino untuk mendapatkan output boot
        flush_input(ser)
        reset_arduino(ser)
        boot_output = read_until(ser, timeout=4.0)

        # Analisis output boot
        sensor_ok = False
        template_count = 0
        for line in boot_output:
            print(f"  [BOOT] {line}")
            if "Sensor OK" in line:
                sensor_ok = True
            elif "Jumlah sidik jari tersimpan:" in line:
                try:
                    template_count = int(line.split(":")[-1].strip())
                except ValueError:
                    pass

        if not sensor_ok:
            # Coba baca lagi kalau output belum lengkap
            more = read_until(ser, timeout=1.0)
            for line in more:
                print(f"  [BOOT] {line}")
                if "Sensor OK" in line:
                    sensor_ok = True

        print()
        if sensor_ok:
            print("✅ Sensor FPM10A: TERDETEKSI & OK")
            print(f"   Sidik jari tersimpan: {template_count}")
        else:
            print("❌ Sensor FPM10A: TIDAK TERDETEKSI!")
            print("   Periksa wiring: VCC→3.3V, TX→A2, RX→A3, GND→GND")
            ser.close()
            sys.exit(1)

        # List sidik jari tersimpan (perintah 'l')
        print()
        print("📋 Mengambil daftar sidik jari tersimpan...")
        flush_input(ser)
        ser.write(b"l")
        time.sleep(0.5)

        list_output = read_until(ser, timeout=8.0)
        in_list = False
        ids = []
        for line in list_output:
            if "--- DAFTAR SIDIK JARI ---" in line:
                in_list = True
                continue
            if in_list:
                if "Database kosong" in line:
                    print("   Database kosong (belum ada sidik jari terdaftar)")
                    break
                if "Total tersimpan:" in line:
                    print(f"   {line}")
                    continue
                if "Perintah:" in line:
                    break
                if "ID #" in line:
                    print(f"   {line.strip()}")
                    try:
                        ids.append(int(line.split("#")[-1].strip()))
                    except ValueError:
                        pass

        if ids:
            print(f"   ID terdaftar: {ids}")

    except KeyboardInterrupt:
        print("\nDibatalkan.")
    finally:
        ser.close()

    print()
    print("Selesai.")


if __name__ == "__main__":
    main()
