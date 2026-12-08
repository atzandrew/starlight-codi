#!/usr/bin/python3 -I
# One scripted-drag benchmark run on starlight-codi.
# Resets the timing sums (cmd 240), starts the drag (cmd 242), waits, reads
# the sums again and prints them with the frame rate.
# Usage (cosmo-codi stopped): codi-bench.py [seconds]
import serial, struct, sys, time
secs = int(sys.argv[1]) if len(sys.argv) > 1 else 30
ser = serial.Serial("/dev/ttyS1", 115200, timeout=0.3)

def ask(cmd, payload=b""):
    ser.reset_input_buffer()
    ser.write(b"X!X!" + struct.pack(">III", 16 + len(payload), cmd, 1234) + payload)
    time.sleep(0.4)
    r = ser.read(ser.in_waiting or 1)
    i = r.find(b"X!X!")
    return r[i + 16:].decode("ascii", "replace") if i >= 0 else None

ask(240)
ask(242, struct.pack(">I", secs))
time.sleep(secs + 0.2)
line = ask(240)
print(line)
if line:
    f = dict(kv.split("=") for kv in line.split())
    ms = int(f["ms"])
    frames = int(f["frame"].split("/")[0])
    print("fps %.1f over %.1f s" % (frames * 1000.0 / ms, ms / 1000.0))
