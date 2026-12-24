# WordClock V3

An ESP8266 word clock with a Dutch web interface and 114 WS2812B RGB LEDs. This
project is an adaptation of [Thoralt's ESP8266 word clock](https://github.com/thoralt/esp8266wordclock).

![Word clock front](doc/woordklok.png)

## Features

- An 11×10 letter display with four corner LEDs for individual minutes.
- Configurable colors, brightness, night mode, animation speed and effects,
  including Matrix, plasma, fire, stars, seasonal animations and Pong.
- Five configurable alarms, including a wake-up effect and repeat options.
- WiFi setup through WiFiManager and time synchronization using the ESP8266
  SNTP client with European daylight saving time rules.
- MQTT integration with Home Assistant discovery, optional authentication and
  retained state messages. A separate [Domoticz plugin](https://github.com/akamming/Domoticz-WordClock)
  is also available.
- Blue correction for the “HET IS” LEDs, adjustable from 0% to 100%.

## Hardware

The configured PlatformIO target is a **Wemos D1 mini (ESP8266)**. The firmware
uses [NeoPixelBus](https://github.com/Makuna/NeoPixelBus) to drive 114 WS2812B
LEDs on **GPIO3 (RX)**. An LDR connected to **A0** can provide ambient-light
readings. Use a power supply suitable for the LED installation and share its
ground with the controller.

Automatic brightness is implemented when `Brightness.brightnessOverride` is
256; the web sliders select a manual value from 0 to 255 and do not provide an
automatic setting. The LED data pin is selected in `src/main.cpp`, not in
`include/config.h`.

## Build and installation

Open the project folder in [VS Code](https://code.visualstudio.com/) with the
PlatformIO IDE extension, or use the PlatformIO CLI. Dependencies are declared
in `platformio.ini`. The only configured environment is `d1_mini`.

Build the firmware and the separate LittleFS image:

```bash
pio run -e d1_mini
pio run -e d1_mini -t buildfs
```

For the first installation, connect the D1 mini over USB and upload **both**
the firmware and web files. Specify the serial port if it is not detected:

```bash
pio run -e d1_mini -t upload
pio run -e d1_mini -t uploadfs
pio device monitor -e d1_mini
```

The serial monitor runs at 115200 baud. In the PlatformIO GUI, the equivalent
tasks are under **PROJECT TASKS → d1_mini**.

After connecting to WiFi, firmware can also be uploaded using Arduino OTA.
Enable `upload_protocol = espota` and set `upload_port` to the clock's IP
address or resolvable hostname in `platformio.ini`, then run:

```bash
pio run -e d1_mini -t upload
```

OTA listens on port 8266. The firmware currently does not configure an OTA
password; do not enable the commented `--auth` example unless authentication
has also been configured in the firmware.

**Replacing the LittleFS image removes existing files in that filesystem**,
including custom files and the generated `config.json` copy. Settings are
loaded from EEPROM and also written as JSON to LittleFS. To update individual
web files without replacing the filesystem, use the clock's `/upload` page.

## First use and web interface

On first startup, or when WiFi cannot be configured, WiFiManager provides a
configuration portal. Connect to its access point (named after the configured
hostname; the default is `WordClock`) and enter the WiFi credentials. Find the
clock's IP address in the serial output or your router, and open
`http://<clock-ip>/` on the same network.

- **Home (`/`)**: live LED preview, current effect, colors, brightness and
  night mode.
- **Settings (`/settings.html`)**: display options, alarms, time zone, host and
  NTP settings, MQTT and system actions. The live preview is also shown here.
- **File upload (`/upload`)**: upload individual files to LittleFS. A successful
  upload reports the filename and byte count. This page is built into the
  firmware and is available even when the web files are missing.

The preview displays the last output colors of all 110 letters and four corner
LEDs, with dim colors brightened for readability. It requests updates every
500 ms, without overlapping requests. The live preview and current-effect
display require compatible firmware and web files.

The NTP server is configured as an IPv4 address. The time-zone selector
changes the running clock, but the current firmware starts SNTP at UTC+1 after
a reboot rather than restoring the saved selection. After restarting, switch
the selector to a different zone and then back to the desired zone to apply
it. The daylight-saving rule is European.

## Network security

The HTTP interface, including file upload and configuration endpoints, has no
authentication or HTTPS. The configuration response includes the MQTT
credentials. Arduino OTA is also unauthenticated in the current firmware.
Use the clock only on a trusted network; do not expose these services to the
internet.

## Project layout

- `src/` and `include/`: firmware, configuration, LED rendering, web server,
  MQTT and time synchronization.
- `data/`: LittleFS web pages, styles and scripts.
- `platformio.ini`: board, build settings and dependencies.
- `doc/`: photographs and illustrations.

## Original project

The following photographs and construction notes are from the original project;
the screenshots show its historical interface, not the current V3 interface.

![front](https://github.com/thoralt/esp8266wordclock/blob/master/doc/exploding_letters.gif)
![front](https://github.com/thoralt/esp8266wordclock/blob/master/doc/IMG_5712.JPG)

The clock is built into an [IKEA Ribba picture frame](http://www.ikea.com/de/de/catalog/products/00078051/) (€5), the front plate is screen printed to get fully opaque and sharp mask. The time is displayed using words with five minute resolution and the LEDs in the four corners display the minutes between the word changes. Seconds are visualized using the background slowly filling with an alternative color (configurable using the Web interface).

![screenshot](https://github.com/thoralt/esp8266wordclock/blob/master/doc/IMG_5714_small.PNG)

The configuration interface is accessible using any browser at the URL http://wordclock.local and allows to change foreground color, background color, the seconds progress color and other options.

![back](https://github.com/thoralt/esp8266wordclock/blob/master/doc/IMG_5711.JPG)

The ESP8266 has been wired in dead bug style, I didn't bother to create a PCB for that. [Modules with integrated voltage regulator, buttons, USB and LDR](http://www.cnx-software.com/2015/12/14/3-compact-esp8266-board-includes-rgd-led-photo-resistor-buttons-and-a-usb-to-ttl-interface/) would have been a better option, but delivery from China is so slow and I didn't want to wait that long. The WS2812B LEDs are wired using thin copper wire. When fully powered, the voltage drop on the power wires is quite high and the last LEDs in the chain don't get enough voltage and stop responding. In the next version, I will use thicker wire for the power lines.

The base for the LEDs is made of MDF milled on my CNC mill. It consists of a 12 mm back plate with holes and small rims for the LEDs to rest on and a 12 mm front plate having holes with equal diameter. I added a first diffusor of thin paper between the two plates (to make the LED less visible) and painted the inside of the holes white. On top I added a second diffusor (plastic foil) so the light tunnel gets invisible.
