#!/usr/bin/env python3
# ============================================================================
#  mock_jetson.py  -  Jetson TAKLITCISI (test icin)
#  Pico 2 firmware'ini gercek Jetson olmadan test etmek icindir.
#  PC'nizden Pico'ya USB seri uzerinden komut gonderir, feedback okur.
#
#  Kurulum:  pip install pyserial
#  Calistirma:  python mock_jetson.py COM5        (Windows)
#               python mock_jetson.py /dev/ttyACM0 (Linux)
#
#  Komutlar (calisirken klavyeden):
#     m <x> <y> <mode>   -> motor hedefi (adim). mode: 0=manuel 1=otonom
#     l <permit> <power>  -> lazer. permit 0/1, power 0..255
#     h                   -> heartbeat (watchdog besler)
#     auto                -> otomatik heartbeat ac/kapa (200ms watchdog testi)
#     q                   -> cikis
# ============================================================================
import sys, time, threading, serial

BAUD = 921600
USE_CHECKSUM = True   # config.h'deki USE_CHECKSUM ile AYNI olmali

def xor(s: str) -> int:
    c = 0
    for ch in s:
        c ^= ord(ch)
    return c

def frame(body: str) -> bytes:
    if USE_CHECKSUM:
        line = f"{body}*{xor(body):02X}\n"
    else:
        line = f"{body}\n"
    return line.encode()

def reader(ser):
    while True:
        try:
            line = ser.readline().decode(errors="ignore").strip()
            if line:
                print("  <PICO>", line)
        except Exception:
            break

def main():
    if len(sys.argv) < 2:
        print("Kullanim: python mock_jetson.py <PORT>  (or COM5, /dev/ttyACM0)")
        return
    port = sys.argv[1]
    ser = serial.Serial(port, BAUD, timeout=0.2)
    time.sleep(1.0)
    print(f"Baglandi: {port} @ {BAUD}")
    print("Komutlar: m x y mode | l permit power | h | auto | q")

    threading.Thread(target=reader, args=(ser,), daemon=True).start()

    auto_hb = False
    def heartbeat_loop():
        while True:
            if auto_hb:
                ser.write(frame("H"))
            time.sleep(0.1)   # 100 ms < 200 ms watchdog
    threading.Thread(target=heartbeat_loop, daemon=True).start()

    while True:
        try:
            cmd = input("> ").strip().split()
        except (EOFError, KeyboardInterrupt):
            break
        if not cmd:
            continue
        if cmd[0] == "q":
            break
        elif cmd[0] == "m" and len(cmd) == 4:
            ser.write(frame(f"M,{cmd[1]},{cmd[2]},{cmd[3]}"))
        elif cmd[0] == "l" and len(cmd) == 3:
            ser.write(frame(f"L,{cmd[1]},{cmd[2]}"))
        elif cmd[0] == "h":
            ser.write(frame("H"))
        elif cmd[0] == "auto":
            auto_hb = not auto_hb
            print("  otomatik heartbeat:", "ACIK" if auto_hb else "KAPALI")
        else:
            print("  gecersiz komut")

    ser.close()
    print("cikildi.")

if __name__ == "__main__":
    main()
