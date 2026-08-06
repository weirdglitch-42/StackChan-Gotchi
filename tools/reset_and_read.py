#!/usr/bin/env python3
"""Hard-reset the CoreS3 and capture the boot log, tolerant of USB re-enumeration."""
import serial
import time
import sys
import os

PORT = "/dev/ttyACM0"
s = serial.Serial(PORT, 115200, timeout=0.2)

# USBJTAGSerialReset dance (resets a running app into the ROM downloader)
s.setRTS(False)
s.setDTR(False)
time.sleep(0.1)
s.setDTR(True)
s.setRTS(False)
time.sleep(0.1)
s.setRTS(True)
s.setDTR(False)
s.setRTS(True)
time.sleep(0.1)
s.setDTR(False)
s.setRTS(False)
time.sleep(0.5)

# HardReset (boots the app from download mode)
s.setRTS(True)
time.sleep(0.2)
s.setRTS(False)
s.close()

deadline = time.time() + 6
end = time.time() + 14
data = b""
while time.time() < end:
    if s is None:
        if os.path.exists(PORT):
            try:
                s = serial.Serial(PORT, 115200, timeout=0.1)
            except Exception:
                s = None
        if s is None:
            if time.time() > deadline:
                break
            time.sleep(0.05)
            continue
    try:
        chunk = s.read(4096)
        if chunk:
            data += chunk
    except serial.SerialException:
        s.close()
        s = None
        time.sleep(0.3)
if s is not None:
    s.close()
sys.stdout.write(data.decode(errors="replace"))
