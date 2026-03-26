import serial
import numpy as np
import matplotlib.pyplot as plt
from collections import deque

PORT = "COM6"   # change to your port
BAUD = 115200

ser = serial.Serial(PORT, BAUD)

wave_buffer = deque([0]*300, maxlen=300)

hr = 0
spo2 = 0
temp = 0   # NEW

plt.ion()
fig, ax = plt.subplots()
fig.set_facecolor('black')
ax.set_facecolor('black')
ax.tick_params(colors='white')
ax.plot(wave_buffer, color='lime')

baseline = None

while True:
    try:
        line = ser.readline().decode().strip()

        # ===== WAVEFORM =====
        if line.startswith("W"):
            _, value = line.split(",")
            ir = int(value)

            if baseline is None:
                baseline = ir
            baseline = 0.95 * baseline + 0.05 * ir

            ac = ir - baseline
            wave_buffer.append(ac)

        # ===== HR & SPO2 =====
        elif line.startswith("V"):
            _, h, s = line.split(",")
            hr = int(h)
            spo2 = int(s)

        # ===== TEMPERATURE =====
        elif line.startswith("T"):
            _, amb, body = line.split(",")
            temp = float(body)

        # ===== PLOT =====
        ax.clear()
        ax.set_facecolor('black')
        ax.tick_params(colors='white')
        ax.plot(wave_buffer, color='lime')

        ax.set_ylim(-1000, 1000)

        # 🔥 TITLE WITH ALL DATA
        fig.suptitle(
        f"Temp: {temp:.2f} °C   |   HR: {hr} BPM   |   SpO2: {spo2} %",
        color='white',
        fontsize=14
        )

        plt.pause(0.01)

    except:
        pass