#!/usr/bin/env python3
"""
jarvis_brain_rpi.py  —  Minihash Humanoid Robot AI Brain
Final version: written for Raspberry Pi (tested on RPi 3B+/4)

DEPENDENCIES (run these on your RPi before first use):
  sudo apt-get update
  sudo apt-get install -y python3-pip espeak libespeak-dev portaudio19-dev \
       python3-pyaudio flac libasound2-dev

  pip3 install SpeechRecognition wikipedia-api pyserial \
               gTTS playsound pyttsx3

  # If pyttsx3 espeak voice fails on RPi, install:
  sudo apt-get install -y espeak espeak-data

HARDWARE CONNECTIONS (RPi GPIO serial to Arduino/ESP32):
  RPi TX (GPIO14 / pin 8)  → Arduino/ESP32 RX
  RPi RX (GPIO15 / pin 10) → Arduino/ESP32 TX
  GND shared

  OR use USB serial (recommended — easier):
    OLED Arduino → USB port → /dev/ttyUSB0  (or /dev/ttyACM0)
    ESP32        → USB port → /dev/ttyUSB1  (or /dev/ttyACM1)

  Check with: ls /dev/tty*  (run before and after plugging in)

NOTE: disable RPi's built-in serial console first if using GPIO UART:
  sudo raspi-config → Interface Options → Serial → No console / Yes port
"""

import os
import sys
import time
import datetime
import threading
import serial
import speech_recognition as sr

# ── TTS: try pyttsx3 first, fall back to espeak system call (RPi-safe)
try:
    import pyttsx3
    _tts_engine = pyttsx3.init('espeak')
    _tts_engine.setProperty('rate', 150)
    _tts_engine.setProperty('volume', 1.0)
    USE_PYTTSX3 = True
except Exception:
    USE_PYTTSX3 = False

# ── Wikipedia (use wikipedia-api, more stable on RPi than wikipedia package)
try:
    import wikipediaapi
    _wiki = wikipediaapi.Wikipedia(
        language='en',
        extract_format=wikipediaapi.ExtractFormat.WIKI,
        user_agent='MinihashRobot/1.0'
    )
    USE_WIKI_API = True
except ImportError:
    try:
        import wikipedia
        USE_WIKI_API = False
    except ImportError:
        USE_WIKI_API = None

# ══════════════════════════════════════════════════════════
#  SERIAL SETUP
# ══════════════════════════════════════════════════════════
# Adjust these to your actual device paths
OLED_PORT  = '/dev/ttyUSB0'   # Arduino with OLED
ESP32_PORT = '/dev/ttyUSB1'   # ESP32 with servos
BAUD = 9600

def open_serial(port, name):
    try:
        s = serial.Serial(port, BAUD, timeout=1)
        time.sleep(2)   # Let Arduino/ESP32 reset
        print(f"[OK] {name} connected on {port}")
        return s
    except serial.SerialException as e:
        print(f"[WARN] {name} on {port} not found: {e}")
        return None

oled_ser  = open_serial(OLED_PORT,  "OLED Arduino")
esp32_ser = open_serial(ESP32_PORT, "ESP32 Movement")

# ══════════════════════════════════════════════════════════
#  COMMAND SENDERS
# ══════════════════════════════════════════════════════════
def send_face(cmd: str):
    """Send 1-char face command to OLED Arduino."""
    if oled_ser and oled_ser.is_open:
        try:
            oled_ser.write(cmd.encode())
        except Exception as e:
            print(f"[OLED ERR] {e}")

def send_move(cmd: str):
    """Send 1-char movement command to ESP32."""
    if esp32_ser and esp32_ser.is_open:
        try:
            esp32_ser.write(cmd.encode())
        except Exception as e:
            print(f"[ESP32 ERR] {e}")

# ══════════════════════════════════════════════════════════
#  TTS
# ══════════════════════════════════════════════════════════
def speak(text: str):
    """Speak text and show speaking face animation."""
    print(f"[JARVIS] {text}")
    send_face('K')       # Speaking face
    send_move('0')       # Hold still while speaking

    if USE_PYTTSX3:
        try:
            _tts_engine.say(text)
            _tts_engine.runAndWait()
        except Exception:
            # Fallback to espeak system call
            os.system(f'espeak "{text}" --stdout | aplay -q 2>/dev/null')
    else:
        # Direct espeak on RPi (most reliable)
        safe_text = text.replace('"', "'")
        os.system(f'espeak "{safe_text}" 2>/dev/null')

    send_face('N')       # Back to neutral

# ══════════════════════════════════════════════════════════
#  SPEECH RECOGNITION
# ══════════════════════════════════════════════════════════
recognizer = sr.Recognizer()
recognizer.pause_threshold = 1.2
recognizer.energy_threshold = 300   # Adjust for your mic sensitivity

def listen() -> str:
    """Listen via microphone and return recognised text."""
    with sr.Microphone() as source:
        print("[LISTENING...]")
        send_face('L')
        # Adjust for ambient noise every time (important on RPi)
        recognizer.adjust_for_ambient_noise(source, duration=0.5)
        try:
            audio = recognizer.listen(source, timeout=6, phrase_time_limit=8)
        except sr.WaitTimeoutError:
            return "none"

    try:
        print("[RECOGNIZING...]")
        send_face('T')
        query = recognizer.recognize_google(audio, language='en-in')
        print(f"[YOU SAID] {query}")
        return query
    except sr.UnknownValueError:
        send_face('S')
        speak("Sorry, I didn't catch that. Please say it again.")
        return "none"
    except sr.RequestError as e:
        print(f"[STT ERROR] {e}")
        send_face('S')
        speak("Speech service unavailable.")
        return "none"

# ══════════════════════════════════════════════════════════
#  WIKIPEDIA SEARCH
# ══════════════════════════════════════════════════════════
def wiki_search(query: str) -> str:
    send_face('W')
    if USE_WIKI_API is True:
        page = _wiki.page(query)
        if page.exists():
            # Return first 2 sentences
            text = page.summary
            sentences = text.split('. ')
            return '. '.join(sentences[:2]) + '.'
        return "I couldn't find that on Wikipedia."
    elif USE_WIKI_API is False:
        try:
            return wikipedia.summary(query, sentences=2)
        except Exception:
            return "I couldn't find that on Wikipedia."
    else:
        return "Wikipedia is not available right now."

# ══════════════════════════════════════════════════════════
#  GREETING
# ══════════════════════════════════════════════════════════
def greet():
    hour = datetime.datetime.now().hour
    send_face('H')
    send_move('B')    # Bow
    time.sleep(1.5)

    if hour < 12:
        speak("Good Morning!")
    elif hour < 17:
        speak("Good Afternoon!")
    else:
        speak("Good Evening!")

    speak("Hello! I am Minihash, your interactive campus guide. How may I help you?")

# ══════════════════════════════════════════════════════════
#  RESPONSE DISPATCHER
# ══════════════════════════════════════════════════════════
DEPT_INFO = {
    "computer science":          ("5th floor, left wing. HOD office room 523, first door to your right. Staff room at the end of the corridor.", "5th floor"),
    "cse":                       ("5th floor, left wing. HOD office room 523, first door to your right. Staff room at the end of the corridor.", "5th floor"),
    "artificial intelligence":   ("2nd floor. HOD office in room 222. Staff room at the end of the left wing.", "2nd floor"),
    "aiml":                      ("2nd floor. HOD office in room 222. Staff room at the end of the left wing.", "2nd floor"),
    "electronics and communication": ("4th floor, left wing. HOD office first door to your right. Staff room at the end of the corridor.", "4th floor"),
    "ece":                       ("4th floor, left wing. HOD office first door to your right. Staff room at the end of the corridor.", "4th floor"),
    "information science":       ("2nd floor, right wing. HOD office first door to your left. Staff room at the end of the corridor.", "2nd floor"),
    "ise":                       ("2nd floor, right wing. HOD office first door to your left. Staff room at the end of the corridor.", "2nd floor"),
    "electrical and electronics": ("1st floor, left wing. HOD office in the right wing, first door to your right.", "1st floor"),
    "triple e":                  ("1st floor, left wing. HOD office in the right wing, first door to your right.", "1st floor"),
    "eee":                       ("1st floor, left wing. HOD office in the right wing, first door to your right.", "1st floor"),
    "robotics and automation":   ("1st floor, right wing. Staff room at the end of the corridor.", "1st floor"),
    "rae":                       ("1st floor, right wing. Staff room at the end of the corridor.", "1st floor"),
    "civil engineering":         ("6th floor, right wing. HOD office first door to your right.", "6th floor"),
    "internet of things":        ("2nd floor lobby, next to APJ hall.", "2nd floor"),
    "iot":                       ("2nd floor lobby, next to APJ hall.", "2nd floor"),
    "mechanical engineering":    ("1st floor, right wing. HOD office room 101, first door to your left.", "1st floor"),
    "physics":                   ("3rd floor, next to the chemistry department.", "3rd floor"),
    "chemistry":                 ("3rd floor, next to the physics department.", "3rd floor"),
}

FACILITY_INFO = {
    "library":               "The library is on the 6th floor.",
    "canteen":               "Exit the left wing hallway and the canteen is right in front of you.",
    "robo lab":              "The robotics lab is in the basement, right wing.",
    "robotics lab":          "The robotics lab is in the basement, right wing.",
    "boys washroom":         "Boys washrooms are in the right wing on even-numbered floors, and the left wing on odd-numbered floors.",
    "girls washroom":        "Girls washrooms are in the left wing on even-numbered floors, and the right wing on odd-numbered floors.",
    "aryabhatta":            "Aryabhatta seminar hall is on the 1st floor, right wing, next to room 109.",
    "apj":                   "APJ seminar hall is on the 2nd floor lobby, next to the chemistry department HOD office.",
    "principal":             "The principal's office is in the administrative block on the right, first door to your left.",
    "dean academics":        "The dean academics office is in the hallway opposite the principal's office, 3rd door to your left.",
    "dean architecture":     "The dean architecture office is on the 1st floor, right wing, room 101.",
    "first year":            "First year classrooms are on the 1st or 3rd floor.",
    "second year":           "Second year classrooms are on their respective department floors.",
}

def respond(query: str) -> bool:
    """
    Match query to a response. Returns False if 'stop' command detected.
    """
    q = query.lower()

    # ── Stop command
    if any(w in q for w in ["stop", "bye", "goodbye", "shut down"]):
        send_face('S')
        send_move('0')
        speak("Goodbye! Have a wonderful day. I'll be here whenever you need me.")
        return False

    # ── Wikipedia
    if "wikipedia" in q:
        topic = q.replace("wikipedia", "").replace("search", "").strip()
        if topic:
            speak(f"Searching Wikipedia for {topic}.")
            result = wiki_search(topic)
            speak("According to Wikipedia: " + result)
        else:
            speak("Please tell me what to search for on Wikipedia.")
        return True

    # ── Departments
    for key, (info, floor) in DEPT_INFO.items():
        if key in q:
            send_face('H')
            send_move('A')   # Attention pose while giving info
            speak(f"You will find the {key} department on the {info}")
            send_move('0')
            return True

    # ── Facilities
    for key, info in FACILITY_INFO.items():
        if key in q:
            send_face('H')
            speak(info)
            return True

    # ── Personality / movement commands
    if "how are you" in q:
        send_face('H')
        speak("I'm doing great, thank you for asking! How can I assist you today?")

    elif any(w in q for w in ["thank", "thanks", "thank you"]):
        send_face('H')
        send_move('B')     # Bow in thanks
        speak("You're very welcome! Is there anything else I can help you with?")

    elif any(w in q for w in ["wave", "say hello", "hi"]):
        send_move('W')
        speak("Hello there! Great to meet you!")

    elif "dance" in q:
        send_face('H')
        send_move('D')
        speak("Watch me dance!")

    elif any(w in q for w in ["bow", "greet", "greeting"]):
        send_move('B')
        speak("Greetings! Welcome!")

    elif any(w in q for w in ["walk", "go forward", "move forward"]):
        send_move('F')

    elif "turn left" in q:
        send_move('L')

    elif "turn right" in q:
        send_move('R')

    elif "shake" in q and "head" in q:
        send_move('S')

    elif "nod" in q:
        send_move('N')

    elif any(w in q for w in ["sit", "sit down"]):
        send_move('X')
        speak("Sitting down.")

    elif any(w in q for w in ["stand", "stand up", "get up"]):
        send_move('U')
        speak("Standing up.")

    elif "your name" in q or "who are you" in q:
        send_face('H')
        speak("I am Minihash, your interactive humanoid campus guide!")

    elif "what can you do" in q or "help" in q:
        send_face('T')
        speak("I can guide you to any department or facility in the college, "
              "search Wikipedia, and even dance and wave! Just ask me anything.")

    else:
        # Unknown query
        send_face('T')
        speak("I'm sorry, I didn't understand that. "
              "You can ask me about departments, facilities, or say Wikipedia followed by a topic.")

    return True

# ══════════════════════════════════════════════════════════
#  MAIN LOOP
# ══════════════════════════════════════════════════════════
if __name__ == "__main__":
    print("=" * 50)
    print("  MINIHASH Humanoid Robot — RPi Brain")
    print("=" * 50)

    try:
        # Boot animation on OLED
        send_face('B')
        time.sleep(3.5)

        # Greeting
        greet()

        running = True
        while running:
            query = listen()
            if query.lower() == "none":
                continue
            running = respond(query)

    except KeyboardInterrupt:
        print("\n[SHUTDOWN] KeyboardInterrupt received.")

    finally:
        speak("Shutting down. Goodbye!")
        send_face('S')
        send_move('0')
        time.sleep(1)
        if oled_ser:  oled_ser.close()
        if esp32_ser: esp32_ser.close()
        print("[DONE] Serial ports closed.")
