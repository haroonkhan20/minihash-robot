# 🤖 Minihash — Interactive Humanoid Campus Navigation Robot

> Built with Raspberry Pi · ESP32 · Arduino · SSD1306 OLED · 7× Servo Motors

A fully autonomous humanoid robot that guides visitors around a college campus using voice commands, Wikipedia search, and real-time face expressions on an OLED display.

---

## 📸 About

Minihash is a 3D-printed humanoid robot with:
- **Voice AI** on Raspberry Pi — listens, speaks, and navigates queries
- **7-servo movement system** on ESP32 — walking, waving, dancing, bowing
- **OLED face expressions** on Arduino — happy, sad, angry, thinking, speaking animations
- **Campus navigation** — voice-guided directions to all departments and facilities

---

## 📁 Project Structure

```
minihash-robot/
│
├── rpi_brain/
│   ├── jarvis_brain_rpi.py     ← Main AI brain (run on RPi)
│   └── setup_rpi.sh            ← Install all RPi dependencies (run once)
│
├── esp32_movement/
│   └── minihash_movement/
│       └── minihash_movement.ino  ← Upload to ESP32
│
├── oled_expressions/           ← Upload ALL 4 files to Arduino
│   ├── expressions.ino         ← Main sketch (open this in Arduino IDE)
│   ├── face_engine.h           ← Curved arc eye drawing engine
│   ├── animations.h            ← Boot, blink, speaking animations
│   └── serial_handler.h        ← Serial command parser
│
└── README.md
```

---

## 🔧 Hardware

| Part | Qty | Notes |
|------|-----|-------|
| Raspberry Pi 3B+ or 4 | 1 | Runs the AI brain |
| ESP32 Dev Module | 1 | Controls 7 servos |
| Arduino Uno / Nano / Mega | 1 | Controls OLED display |
| SSD1306 OLED 128×64 (I2C) | 1 | Face expressions |
| SG90 Servo Motors | 7 | Shoulders, hips, knees, head |
| LM2596 Buck Converter (5V 3A) | 1 | Powers all servos |
| 7.4V LiPo / 2× 18650 | 1 | Main power |
| USB microphone | 1 | Voice input |
| Speaker + 3.5mm audio | 1 | TTS audio output |

---

## 🦾 7-Servo Layout (from robot image)

```
         [HEAD PAN]        ← GPIO 33  (rotates left/right)
        /           \
[L.SHOULDER]   [R.SHOULDER]  ← GPIO 13, 12  (swing arms)
      |               |
   [L.HIP]         [R.HIP]   ← GPIO 14, 27  (swing legs forward/back)
      |               |
   [L.KNEE]       [R.KNEE]   ← GPIO 26, 25  (bend to lift foot)
```

**Neutral angles**: All at 90° (robot stands straight, arms down, head forward)

| Joint | Neutral | Forward swing | Back swing |
|-------|---------|--------------|------------|
| L. Shoulder | 90° | >90° | <90° |
| R. Shoulder | 90° | <90° | >90° |
| L. Hip | 90° | >90° | <90° |
| R. Hip | 90° | <90° | >90° |
| L. Knee | 90° | >90° (lifts) | 90° (straight) |
| R. Knee | 90° | <90° (lifts) | 90° (straight) |
| Head | 90° | >90° (right) | <90° (left) |

---

## 🔌 Wiring

### OLED → Arduino
| OLED | Arduino Uno/Nano |
|------|-----------------|
| VCC | 5V |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

### RPi → Arduino + ESP32 (USB Serial, recommended)
```
RPi USB port 1 → Arduino USB  (OLED expressions)
RPi USB port 2 → ESP32 USB    (Servo movement)
```

### Power
```
Battery (7.4V) → LM2596 buck → 5V → All 7 servos
                                     Share GND with ESP32
ESP32  → powered via USB from RPi
Arduino → powered via USB from RPi
RPi    → powered via its own 5V supply
```

---

## 🚀 Step-by-Step Setup

### Step 1 — Install RPi dependencies (run once)
```bash
# On your Raspberry Pi terminal:
cd ~/minihash-robot
bash rpi_brain/setup_rpi.sh
sudo reboot
```

### Step 2 — Find your serial device paths
```bash
# On RPi, before plugging in USB:
ls /dev/tty*

# Plug in Arduino (OLED), run again — the new entry is OLED_PORT
ls /dev/tty*

# Plug in ESP32, run again — the new entry is ESP32_PORT
ls /dev/tty*
# Usually: /dev/ttyUSB0, /dev/ttyUSB1 or /dev/ttyACM0, /dev/ttyACM1
```

### Step 3 — Update serial ports in brain
Edit `rpi_brain/jarvis_brain_rpi.py`:
```python
OLED_PORT  = '/dev/ttyUSB0'   # ← Change to your OLED Arduino port
ESP32_PORT = '/dev/ttyUSB1'   # ← Change to your ESP32 port
```

### Step 4 — Upload OLED Expression Code

1. Open **Arduino IDE** on your PC
2. Open `oled_expressions/expressions.ino`
   *(Arduino IDE auto-detects the other 3 .h files in the same folder)*
3. Install libraries: **Adafruit SSD1306** + **Adafruit GFX Library**
4. Tools → Board → **Arduino Uno / Nano / Mega**
5. Tools → Port → select the Arduino's COM port
6. Click **Upload**
7. OLED should show boot animation + "MINIHASH"

### Step 5 — Upload ESP32 Movement Code

1. Open `esp32_movement/minihash_movement/minihash_movement.ino`
2. Install library: **ESP32Servo** (v1.2.1)
3. Tools → Board → **ESP32 Dev Module**
4. Tools → Port → select the ESP32's COM port
5. Click **Upload**
6. Open Serial Monitor at 9600 baud — you should see `Minihash ESP32 ready`

### Step 6 — Run the AI Brain on RPi
```bash
cd ~/minihash-robot
python3 rpi_brain/jarvis_brain_rpi.py
```

---

## 🎮 Commands Reference

### Face Commands (sent to Arduino)
| Char | Expression |
|------|-----------|
| `H` | 😊 Happy (arc eyes + smile) |
| `N` | 😐 Neutral |
| `S` | 😢 Sad |
| `A` | 😠 Angry |
| `T` | 🤔 Thinking |
| `R` | 😮 Surprised |
| `L` | 👂 Listening |
| `K` | 🗣️ Speaking (animated) |
| `W` | 🔍 Searching (eye scan) |
| `B` | 🚀 Boot animation |

### Movement Commands (sent to ESP32)
| Char | Movement |
|------|---------|
| `F` | Walk forward |
| `L` | Turn left |
| `R` | Turn right |
| `W` | Wave right arm |
| `V` | Wave left arm |
| `N` | Nod head |
| `S` | Shake head |
| `D` | Dance |
| `B` | Bow |
| `A` | Attention pose |
| `0` | Stand neutral |

### Voice Commands (say to Minihash)
- *"Where is the computer science department?"*
- *"Take me to the library"*
- *"Where is the canteen?"*
- *"Search Wikipedia for [topic]"*
- *"Wave"* / *"Dance"* / *"Bow"*
- *"Walk forward"* / *"Turn left"* / *"Turn right"*
- *"What can you do?"* / *"Who are you?"*
- *"Thank you"* / *"Goodbye"*

---

## 🔁 System Architecture

```
┌─────────────────────────────────────────────────┐
│              Raspberry Pi (Brain)               │
│  jarvis_brain_rpi.py                            │
│  • Speech Recognition (Google STT)             │
│  • Wikipedia search                             │
│  • Text-to-Speech (espeak/pyttsx3)             │
│  • Serial command dispatcher                    │
└──────────┬─────────────────┬───────────────────┘
           │ USB Serial       │ USB Serial
           ▼                  ▼
┌──────────────────┐  ┌─────────────────────────┐
│ Arduino (OLED)   │  │ ESP32 (Movement)         │
│ expressions.ino  │  │ minihash_movement.ino    │
│                  │  │                          │
│ SSD1306 128×64   │  │ 7× SG90 Servos          │
│ Arc-eye faces    │  │ Walk/Wave/Dance/Bow       │
└──────────────────┘  └─────────────────────────┘
```

---

## 📦 Push to GitHub (haroonkhan20)

```bash
# 1. On your PC, open terminal and go to project folder
cd path/to/minihash-robot

# 2. Initialise git (if not already done)
git init

# 3. Stage all files
git add .

# 4. Commit
git commit -m "feat: Minihash humanoid robot — full codebase

- RPi AI brain with speech recognition, TTS, Wikipedia
- ESP32 7-servo movement controller (walk, wave, dance, bow)
- Arduino OLED expression engine (arc-eye faces + animations)
- 4-file OLED sketch: expressions.ino + face_engine.h + animations.h + serial_handler.h
- RPi setup script for all dependencies"

# 5. Create new repo on GitHub:
#    → github.com/haroonkhan20 → New repository
#    → Name: minihash-robot
#    → Description: Interactive humanoid campus navigation robot
#    → Public ✓  |  No README (we have our own) ✓

# 6. Link and push
git remote add origin https://github.com/haroonkhan20/minihash-robot.git
git branch -M main
git push -u origin main
```

### To clone on your RPi later:
```bash
git clone https://github.com/haroonkhan20/minihash-robot.git
cd minihash-robot
bash rpi_brain/setup_rpi.sh
```

---

## 👤 Author

**Haroon Khan**
- GitHub: [@haroonkhan20](https://github.com/haroonkhan20)
- LinkedIn: [haroon-khan-43031531a](https://www.linkedin.com/in/haroon-khan-43031531a)

---

## 🙏 Credits

- Inspired by the [Hash Robotics humanoid series](https://github.com/hashrobotics-hr) by hashrobotics-hr
- Original Jarvis AI voice assistant concept
- 3D printed chassis designed and assembled from scratch
#   I n t e r a c t i v e _ H u m a n o i d - R o b o t  
 