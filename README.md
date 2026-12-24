# esp8266wordclock
Wordclock with WS2812B RGB LED modules driven by an ESP8266 module

This is my adaptation of [thoralt's interpretation of the popular wordclock project](https://github.com/thoralt/esp8266wordclock):
![front](https://github.com/akamming/WordclockV3/blob/master/doc/woordklok.png)

All credits for Thoralt!!!! 

this fork has all the original features:
- runs on ESP8266 (ESP-07)
- using Arduino framework
- 114 WS2812B LEDs 
- WiFi connected
- WiFiManager allows for easy configuration when WiFi network is not yet configured
- The ESP8266's built-in SNTP client synchronizes time hourly using the configured NTP server, with European daylight saving time
- integrated web server handles configuration interface for colors, time server etc.
- automatic brightness using LDR 

plus several added features
- translated to dutch
- driven by [neopixelbus](https://github.com/Makuna/NeoPixelBus) to prevent  watchdog timer resets! This restricts the data pin to be used to be GPIO3. 
- better stability (fixes for several exceptions)
- added timers/alarms
- wakeuplight function
- nightmode
- plugin available for [domoticz integration](https://github.com/akamming/Domoticz-WordClock) 
- MQTT Autodiscovery for integration in Domoticz and home assistant (no need for above plugin anymore)
- Blue correction slider to compensate for worn blue LEDs in the "het is" letters (adjustable 0-100%, scales from 1x to 5x boost)

# WordClock V3 - PlatformIO Project

## Prerequisites

### Installing Visual Studio Code
1. Download and install [Visual Studio Code](https://code.visualstudio.com/)
2. Launch VSCode after installation

### Installing PlatformIO Extension
1. Open VSCode
2. Go to Extensions (Ctrl+Shift+X)
3. Search for "PlatformIO IDE"
4. Install the PlatformIO IDE extension by PlatformIO
5. Restart VSCode when prompted

## Hardware
- Wemos D1 Mini (ESP8266)
- WS2812B LED Strip
- Additional components as needed

## Project Setup

### Opening the Project
1. Open VSCode
2. Click "File" → "Open Folder"
3. Navigate to and select the WordclockV3 project folder
4. PlatformIO will automatically detect the project and install dependencies

### Building and Uploading

#### First Upload (via USB/Serial)
1. Connect your Wemos D1 Mini to your computer via USB
2. Open PlatformIO Terminal (Terminal → New Terminal)
3. Run the following command:
```bash
pio run -e d1_mini_serial -t upload
```

#### Subsequent Uploads (Over-The-Air)
After the initial setup and when connected to WiFi:
```bash
pio run -e d1_mini -t upload
```

#### Alternative: Using PlatformIO GUI
1. Click the PlatformIO icon in the left sidebar
2. Expand "PROJECT TASKS"
3. Select your environment (d1_mini_serial or d1_mini)
4. Click "Upload" to build and upload
5. Click "Upload and Monitor" to upload and view serial output

### Monitoring Serial Output
To view debug output and logs:
```bash
pio device monitor
```

Or use the PlatformIO GUI: PROJECT TASKS → [environment] → Monitor

## Configuration
- Modify `include/config.h` for pin assignments and settings
- Update `platformio.ini` for different board configurations
- Set your WiFi credentials in the code or use WiFiManager
- The responsive web interface is stored separately from the firmware in LittleFS. After changing files in `data/`, upload them with `pio run -e d1_mini -t uploadfs` or use the clock's `/upload` page.
- The home page shows the live clock, current effect and frequently used controls; the settings page contains the complete configuration. The `/upload` page is built into the firmware and remains available without the web interface files.
- The LED preview on both pages shows the clock's 11×10 letters and four corner LEDs in their last displayed colors, updating every half second. Dim colors are brightened for readability on screen. The preview and current effect require matching firmware and web interface files.

## Dependencies
All required libraries are automatically downloaded via PlatformIO when you first open the project.

## original text readme:

Key features:
- runs on ESP8266 (ESP-07)
- using Arduino framework
- 114 WS2812B LEDs 
- WiFi connected
- WiFiManager allows for easy configuration when WiFi network is not yet configured
- NTP client regularly fetches time
- integrated web server handles configuration interface for colors, time server etc.
- automatic brightness using LDR 


![front](https://github.com/thoralt/esp8266wordclock/blob/master/doc/exploding_letters.gif)
![front](https://github.com/thoralt/esp8266wordclock/blob/master/doc/IMG_5712.JPG)

The clock is built into an [IKEA Ribba picture frame](http://www.ikea.com/de/de/catalog/products/00078051/) (€5), the front plate is screen printed to get fully opaque and sharp mask. The time is displayed using words with five minute resolution and the LEDs in the four corners display the minutes between the word changes. Seconds are visualized using the background slowly filling with an alternative color (configurable using the Web interface).

![screenshot](https://github.com/thoralt/esp8266wordclock/blob/master/doc/IMG_5714_small.PNG)

The configuration interface is accessible using any browser at the URL http://wordclock.local and allows to change foreground color, background color, the seconds progress color and other options.

![back](https://github.com/thoralt/esp8266wordclock/blob/master/doc/IMG_5711.JPG)

The ESP8266 has been wired in dead bug style, I didn't bother to create a PCB for that. [Modules with integrated voltage regulator, buttons, USB and LDR](http://www.cnx-software.com/2015/12/14/3-compact-esp8266-board-includes-rgd-led-photo-resistor-buttons-and-a-usb-to-ttl-interface/) would have been a better option, but delivery from China is so slow and I didn't want to wait that long. The WS2812B LEDs are wired using thin copper wire. When fully powered, the voltage drop on the power wires is quite high and the last LEDs in the chain don't get enough voltage and stop responding. In the next version, I will use thicker wire for the power lines.

The base for the LEDs is made of MDF milled on my CNC mill. It consists of a 12 mm back plate with holes and small rims for the LEDs to rest on and a 12 mm front plate having holes with equal diameter. I added a first diffusor of thin paper between the two plates (to make the LED less visible) and painted the inside of the holes white. On top I added a second diffusor (plastic foil) so the light tunnel gets invisible.
