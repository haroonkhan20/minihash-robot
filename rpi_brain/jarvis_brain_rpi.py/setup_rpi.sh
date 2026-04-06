#!/bin/bash
# ============================================================
#  Minihash Robot — Raspberry Pi Dependency Installer
#  Run once on fresh RPi OS with: bash setup_rpi.sh
# ============================================================

echo "================================================"
echo "  Minihash RPi Setup Script"
echo "================================================"

# System packages
echo "[1/4] Installing system packages..."
sudo apt-get update -q
sudo apt-get install -y -q \
    python3-pip \
    espeak \
    espeak-data \
    libespeak-dev \
    portaudio19-dev \
    python3-pyaudio \
    flac \
    libasound2-dev \
    alsa-utils \
    mpg123

# Python packages
echo "[2/4] Installing Python packages..."
pip3 install --upgrade pip -q
pip3 install \
    SpeechRecognition \
    pyserial \
    pyttsx3 \
    wikipedia-api \
    wikipedia \
    gTTS \
    RPi.GPIO

# Disable RPi serial console (needed if using GPIO UART)
echo "[3/4] Configuring serial port..."
if grep -q "console=serial0" /boot/cmdline.txt 2>/dev/null; then
    sudo sed -i 's/console=serial0,[0-9]* //' /boot/cmdline.txt
    echo "  Serial console disabled (reboot required for GPIO UART)"
else
    echo "  Serial console already clean."
fi

# Enable serial hardware
if ! grep -q "enable_uart=1" /boot/config.txt 2>/dev/null; then
    echo "enable_uart=1" | sudo tee -a /boot/config.txt > /dev/null
    echo "  UART enabled in /boot/config.txt"
fi

# Add user to dialout group (permission to access serial)
sudo usermod -a -G dialout $USER
echo "[4/4] User added to dialout group."

echo ""
echo "================================================"
echo "  Setup complete!"
echo "  Check serial devices with: ls /dev/tty*"
echo "  Then update OLED_PORT and ESP32_PORT in:"
echo "    rpi_brain/jarvis_brain_rpi.py"
echo ""
echo "  REBOOT before running the robot:"
echo "    sudo reboot"
echo "================================================"
