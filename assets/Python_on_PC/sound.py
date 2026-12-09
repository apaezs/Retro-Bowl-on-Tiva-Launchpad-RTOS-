import serial
import pygame
import time

PORT = "COM3"
BAUD = 38400

MP3_A = "unknown_theme_a.mp3"
MP3_B = "touchdown.mp3"
MP3_C = "pre_game.mp3"
MP3_OFFENSE = "offense.mp3"
MP3_SUC = "suc.mp3"
MP3_DEFENSE = "defense.mp3"
MP3_TITLE = "title.mp3"
MP3_TACKLE = "tackle.mp3"
MP3_FAILED = "failed.mp3"
MP3_Z = "ai_baby.mp3"

def main():
    pygame.mixer.init()
    ser = serial.Serial(PORT, BAUD, timeout=0.1)
    print(f"Listening on {PORT} at {BAUD} baud...")

    is_playing = False
    current_sound = None
    last_command = None

    while True:
        if ser.in_waiting > 0:
            raw = ser.read().decode(errors="ignore")
            print("RAW:", repr(raw))

            if not raw:
                continue

            raw = raw.strip()
            if not raw:
                continue

            data = raw[0].upper()
            print("Processed:", data)

            if data == "Y":
                if last_command != "Y":
                    pygame.mixer.music.load(MP3_TACKLE)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "Y"
                    print("Playing tackle.mp3...")
                last_command = "Y"
                continue

            if data == "F":
                if last_command != "F":
                    pygame.mixer.music.load(MP3_FAILED)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "F"
                    print("Playing failed.mp3...")
                last_command = "F"
                continue

            if data == "D":
                if last_command != "D":
                    pygame.mixer.music.stop()
                    is_playing = False
                    pygame.mixer.music.load(MP3_A)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "D"
                last_command = "D"
                continue

            if data == "Z":
                if last_command != "Z":
                    pygame.mixer.music.load(MP3_Z)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "Z"
                    print("Playing ai_baby.mp3...")
                last_command = "Z"
                continue

            elif data == "B":
                if not is_playing or current_sound != "B":
                    pygame.mixer.music.load(MP3_B)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "B"

            elif data == "C":
                if not is_playing or current_sound != "C":
                    pygame.mixer.music.load(MP3_C)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "C"

            elif data == "O":
                if not is_playing or current_sound != "O":
                    pygame.mixer.music.load(MP3_OFFENSE)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "O"
                    print("Playing offense.mp3...")

            elif data == "S":
                if not is_playing or current_sound != "S":
                    pygame.mixer.music.load(MP3_SUC)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "S"
                    print("Playing suc.mp3...")

            elif data == "A":
                if not is_playing or current_sound != "D":
                    pygame.mixer.music.load(MP3_DEFENSE)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "D"
                    print("Playing defense.mp3...")

            elif data == "T":
                if not is_playing or current_sound != "T":
                    pygame.mixer.music.load(MP3_TITLE)
                    pygame.mixer.music.play()
                    is_playing = True
                    current_sound = "T"
                    print("Playing title.mp3...")

            else:
                pygame.mixer.music.stop()
                is_playing = False
                current_sound = None
                print("Playback stopped.")

            last_command = data

        if is_playing and not pygame.mixer.music.get_busy():
            print("Playback finished.")
            is_playing = False
            current_sound = None

        time.sleep(0.01)

if __name__ == "__main__":
    main()
