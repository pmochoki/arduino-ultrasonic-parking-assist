## Arduino Ultrasonic Parking Assist

Simple mechatronics project: an Arduino measures distance using an HC-SR04 ultrasonic sensor and warns you (LED + buzzer) when you are too close to an obstacle. Optionally, a Python script reads the distance over USB serial and plots it over time.

Project name: **arduino-ultrasonic-parking-assist**

---

### 1. Project structure

- **`arduino/parking_assist.ino`**: Arduino sketch for ultrasonic distance measurement and warning.
- **`python/serial_plot.py`** (optional): Python script to read serial data from the Arduino and plot distance vs. time.
- **`python/requirements.txt`**: Python dependencies for the serial plotter.

---

### 2. Parts list

Minimum hardware for the Arduino part:

- **Microcontroller board**: Arduino Uno (or compatible 5 V Arduino).
- **Ultrasonic sensor**: HC-SR04 (or equivalent).
- **LED**: 1x 5 mm LED (warning indicator).
- **Current-limiting resistor for LED**: 220–330 Ω.
- **Piezo buzzer** (active buzzer recommended)  
  - If you do not have a buzzer, you can use a second LED instead.
- **Jumper wires**: Male–male.
- **Breadboard**.
- **USB cable**: To connect Arduino to your PC.

For the optional Python serial plotter:

- PC with Python 3.9+ installed.
- USB connection between Arduino and PC (same as above).

---

### 3. Wiring explanation (HC-SR04 + LED + buzzer)

The default pin mapping used in `parking_assist.ino` (you can change the constants at the top of the sketch to match your wiring):

- **HC-SR04 ultrasonic sensor**
  - **VCC → 5V** on Arduino
  - **GND → GND** on Arduino
  - **TRIG → D9** on Arduino (`TRIG_PIN = 9`)
  - **ECHO → D8** on Arduino (`ECHO_PIN = 8`)

- **Warning LED**
  - **LED anode (+, longer leg)** → one end of **220–330 Ω resistor**
  - Other end of **resistor → D3** on Arduino (`LED_PIN = 3`)
  - **LED cathode (−, shorter leg)** → **GND**

- **Piezo buzzer (active buzzer)**
  - **Buzzer +** → **D4** on Arduino (`BUZZER_PIN = 4`)
  - **Buzzer −** → **GND**

Notes:

- The HC-SR04 is a 5 V device; the Arduino Uno I/O is also 5 V, so you can connect TRIG and ECHO directly.
- If you only have an LED and no buzzer, you can leave `BUZZER_PIN` unconnected (it will still work with the LED warning).
- If you do not have the HC-SR04 sensor yet, you can temporarily enable a **simulation mode** inside the sketch (see below) and still test the Python plotter.

---

### 4. Arduino sketch behavior

File: `arduino/parking_assist.ino`

- Periodically measures distance with the HC-SR04 (about 10 Hz).
- Converts the echo pulse time to distance in centimeters.
- If **distance ≤ 25 cm** (default threshold), the **LED turns on** and the **buzzer beeps**.
- **Proportional beeping**: beep rate increases as you get closer (e.g. slow at 25 cm, fast at 5 cm). Tune with `BEEP_INTERVAL_MIN_MS`, `BEEP_INTERVAL_MAX_MS`, and `BEEP_ON_MS` in the sketch.
- Streams the measured distance over the USB serial port as plain text lines:

```text
distance_cm:42
distance_cm:24
distance_cm:10
...
```

**Simulation mode (no sensor needed):**

- In the sketch, there is a flag:

```cpp
const bool SIMULATION_MODE = false;
```

- Set it to `true` to generate synthetic distance values (simulating a car moving toward and away from a wall).  
- This is useful if:
  - You want to try the Python plotter before wiring hardware, or  
  - You do not have the HC-SR04 connected yet.

---

### 5. How to upload and run the Arduino code

1. **Open the sketch**
   - Copy the folder `arduino/` into your Arduino sketches location, or just open `arduino/parking_assist.ino` directly in the Arduino IDE / Arduino IDE 2 / PlatformIO.

2. **Select board and port**
   - In the Arduino IDE:
     - **Tools → Board**: choose `Arduino Uno` (or your specific board).
     - **Tools → Port**: select the COM/tty port corresponding to your Arduino.

3. **(Optional) Enable simulation mode**
   - Edit `parking_assist.ino`:
     - Change:
       ```cpp
       const bool SIMULATION_MODE = false;
       ```
       to:
       ```cpp
       const bool SIMULATION_MODE = true;
       ```
   - Upload again after changing this value.

4. **Upload**
   - Click the **Upload** button (right arrow icon) in the Arduino IDE.
   - Wait for “Done uploading.” in the status bar.

5. **Test with Serial Monitor (no Python required)**
   - Open **Tools → Serial Monitor**.
   - Set **baud rate to 9600**.
   - You should see lines similar to:
     - `distance_cm:120`
     - `distance_cm:30`
   - Move an object (e.g., your hand) in front of the sensor; when it gets closer than roughly **25 cm**, the LED and buzzer will turn on.

---

### 6. Python serial monitor & plot (optional)

File: `python/serial_plot.py`

This script:

- Opens the serial port connected to the Arduino.
- Expects lines of the form `distance_cm:<integer>` (same format as printed by the sketch).
- Ignores invalid or negative distances (e.g., `-1` means “no echo / out of range”).
- Plots **distance vs. time** in real-time using Matplotlib.
- **Optional CSV logging**: use `--csv path/to/file.csv` to append `time_s,distance_cm` for post-processing (e.g. in Excel or pandas).

#### 6.1. Install Python dependencies

From the `python/` directory:

```bash
cd python
python3 -m venv .venv          # optional but recommended
source .venv/bin/activate      # on Windows use: .venv\Scripts\activate
pip install -r requirements.txt
```

Dependencies:

- `pyserial` – communication with the Arduino over USB serial.
- `matplotlib` – live plotting of the distance data.

#### 6.2. Run the plotter

1. Make sure the Arduino is:
   - Connected to your PC via USB.
   - Running the `parking_assist.ino` sketch.

2. Find the serial port name:
   - **Windows**: something like `COM3`, `COM4`, etc.
   - **Linux**: often `/dev/ttyUSB0` or `/dev/ttyACM0`.
   - **macOS**: something like `/dev/tty.usbmodemXXXX` or `/dev/tty.usbserialXXXX`.

3. Run the script (from inside the `python/` directory):

```bash
python serial_plot.py --port /dev/ttyACM0 --baud 9600
```

To also log data to a CSV file (e.g. for analysis later):

```bash
python serial_plot.py --port /dev/ttyACM0 --baud 9600 --csv distance_log.csv
```

Adjust `--port` to your actual serial port.

4. A window should appear showing **distance [cm] vs. time [s]**:
   - Move an object closer / farther from the sensor.
   - You should see the distance trace change accordingly.

---

### 7. Tuning and extensions

- **Change distance threshold**  
  In `parking_assist.ino`:
  ```cpp
  const long STOP_THRESHOLD_CM = 25;
  ```
  Increase this value to warn earlier (farther from the obstacle), or decrease it for a tighter parking distance.

- **Proportional beeping**  
  In `parking_assist.ino`:
  ```cpp
  const long BEEP_INTERVAL_MIN_MS = 150;  // fastest beeps (closest)
  const long BEEP_INTERVAL_MAX_MS = 500;  // slowest beeps (at threshold)
  const int  BEEP_ON_MS           = 50;   // on-time per beep
  ```
  Adjust to taste (e.g. shorter intervals for more urgent feel).

- **Change update rate**  
  In `parking_assist.ino`:
  ```cpp
  const unsigned long MEASUREMENT_INTERVAL_MS = 100;
  ```
  Lower this value for more frequent measurements (faster response), or raise it to reduce sensor / CPU use.

- **Different outputs**  
  Instead of a buzzer, you can drive:
  - Another LED,
  - A small relay module for a light bar,
  - Or combine with additional indicators (e.g., multi-LED “bar graph” based on distance ranges).

This project is intentionally simple and focused on core embedded/mechatronics concepts: sensor interfacing, timing, thresholding, and basic data visualization over a serial link.

