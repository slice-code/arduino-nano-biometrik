#!/bin/bash
# ============================================================
# Arduino Nano + FPM10A Biometric Reader
# Compile & Upload Script
# ============================================================

set -e

SKETCH="arduino-nano-biometrik.ino"
FQBN="arduino:avr:nano:cpu=atmega328old"

# Detect port (auto if only one board connected)
PORT=$(arduino-cli board list | grep -oP '/dev/tty\S+' | head -1)

case "${1:-compile}" in
  compile)
    echo "=== Compiling $SKETCH for $FQBN ==="
    arduino-cli compile --fqbn "$FQBN" "$SKETCH"
    echo "=== Compile OK ==="
    ;;
  upload)
    if [ -z "$PORT" ]; then
      echo "ERROR: Arduino Nano not detected. Check USB cable."
      echo "Available ports:"
      arduino-cli board list
      exit 1
    fi
    echo "=== Uploading to $PORT ==="
    arduino-cli compile --fqbn "$FQBN" --upload --port "$PORT" "$SKETCH"
    echo "=== Upload OK ==="
    ;;
  monitor)
    if [ -z "$PORT" ]; then
      echo "ERROR: Arduino Nano not detected. Check USB cable."
      exit 1
    fi
    echo "=== Serial Monitor ($PORT, 9600 baud) ==="
    echo "Commands: e=enroll | m=match | d=delete | l=list"
    echo "============================================="
    arduino-cli monitor -p "$PORT" -c baudrate=9600
    ;;
  *)
    echo "Usage: $0 {compile|upload|monitor}"
    echo ""
    echo "  compile  - Compile the sketch only"
    echo "  upload   - Compile & upload to Arduino Nano"
    echo "  monitor  - Open serial monitor (9600 baud)"
    echo ""
    echo "Current port: ${PORT:-none detected}"
    ;;
esac
