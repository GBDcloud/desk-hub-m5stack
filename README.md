
# DeskHub (M5Stack Basic)

A cozy, pastel-pink desk companion for the **M5Stack Basic** featuring a clean digital clock, a 10-minute countdown timer, and a continuous center-band animation with drifting clouds, blooming flowers, and twinkling stars.

![DeskHub animation preview](asset/preview.gif)

## Features

* **Pastel & Pink Center Scene:** Three drifting clouds moving at different speeds and heights, five-petal flowers with yellow centers, and twinkling stars pulsing in and out across the display.
* **On-Screen Clock:** Clean digital time readout at the top of the main screen.
* **10-Minute Timer:** Straightforward countdown (`10:00`) with a progress bar, completion chime, and subtle color accents while running or finished.
* **Physical Button Controls:**
  * **Button A:** Switch between the animated companion view and the dedicated timer view.
  * **Button B:** Start or pause the timer.
  * **Button C:** Reset the timer back to `10:00`.

## Hardware & Technologies Used

* **Hardware:** M5Stack Basic (ESP32-based development core with 2.0" LCD display, speaker, and 3 physical buttons)
* **Language:** C++ (Arduino framework)
* **Libraries:** `M5Unified` (display, canvas sprite rendering, buttons, and speaker audio)
* **Build & Deployment:** `arduino-cli` with the `esp32:esp32` board core
* **Version Control:** Git & GitHub

## Project Structure

```text
desk-hub-m5stack/
├── DeskHub.ino        # Main Arduino sketch
├── README.md          # Project documentation
└── asset/
    └── preview.gif    # Animated preview of the display
