# WordClock V3

An ESP8266 word clock with a Dutch web interface and 114 WS2812B RGB LEDs. This
project is an adaptation of [Thoralt's ESP8266 word clock](https://github.com/thoralt/esp8266wordclock).

![Word clock front](doc/woordklok.png)

## Features

- An 11×10 letter display with four corner LEDs for individual minutes.
- Configurable colors, brightness, night mode, animation speed and effects,
  including Matrix, plasma, fire, stars, ripple, polar lights, DNA spiral,
  spaceships, seasonal animations and Pong. Ripple, polar lights, DNA spiral and
  spaceships use the configured clock colors ("Ripple in kleuren" picks random
  ring colors on the background color).
- The speed slider applies to all effects and soft transitions: 50 is the normal
  pace, 1 is about four times slower and 100 about four times faster.
- Five configurable alarms, including a wake-up effect and repeat options.
- WiFi setup through WiFiManager and time synchronization using the ESP8266
  SNTP client with European daylight saving time rules.
- MQTT integration with Home Assistant discovery, optional authentication and
  retained state messages.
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

Install [Visual Studio Code](https://code.visualstudio.com/) and the
**PlatformIO IDE** extension. In VS Code, open this repository as a folder and
wait for PlatformIO to install the dependencies declared in `platformio.ini`.
The configured environment is `d1_mini`. In the PlatformIO sidebar, expand
**PROJECT TASKS → d1_mini**:

- Select **General → Build** to build the firmware.
- Select **Platform → Build Filesystem Image** to build a LittleFS image from
  the contents of `data/`.

For the first installation, connect the D1 mini over USB and temporarily disable
the `upload_protocol` and `upload_port` settings in `platformio.ini`. Select **General →
Upload** to install the firmware, then **Platform → Upload Filesystem Image**
to install the web files. If VS Code asks for a serial port, select the port
for the D1 mini. The filesystem image contains all files from `data/`:
`colors.js`, `files.html`, `files.js`, `home.js`, `index.css`, `index.html`,
`preview.js`, and `settings.html`.

Uploading a filesystem image replaces the existing LittleFS contents. This
removes any custom files and the generated `config.json` copy. Settings are
loaded from EEPROM and also written as JSON to LittleFS.

After connecting to WiFi, firmware and filesystem images can also be uploaded
using Arduino OTA. Set `upload_protocol = espota` and `upload_port` to the
clock's IP address or resolvable hostname in `platformio.ini`, then use
**General → Upload** for firmware or **Platform → Upload Filesystem Image**
for the filesystem. Avoid **Upload Filesystem Image OTA**: the ESP8266
PlatformIO builder can send the filesystem image as firmware for that task.

OTA listens on port 8266. The firmware currently does not configure an OTA
password; do not enable the commented `--auth` example unless authentication
has also been configured in the firmware.

## First use and web interface

After installing the firmware and filesystem image, start the clock. On first
startup, or when WiFi cannot be configured, WiFiManager provides a
configuration portal. Connect to its access point (named after the configured
hostname; the default is `WordClock`) and enter the WiFi credentials. To view
startup messages in VS Code, select **General → Monitor** under **PROJECT
TASKS → d1_mini** (115200 baud). Find the clock's IP address in the serial
output or your router, and open
`http://<clock-ip>/` on the same network.

The web files can also be uploaded individually through the firmware's
**File upload** page at `http://<clock-ip>/upload`. Select a file and upload
it, repeating for each of these files from the project's `data/` folder:
`colors.js`, `files.html`, `files.js`, `home.js`, `index.css`, `index.html`,
`preview.js`, and `settings.html`. This page is served by the firmware, so it remains available
even if the web files are missing. Individual uploads replace only the
selected file; use **Platform → Upload Filesystem Image** in VS Code to upload
the whole `data/` folder at once. Individual uploads do not remove an obsolete
`jscolor.js` file from an earlier installation; it is no longer used.

- **Home (`/`)**: live LED preview, current effect, colors, brightness and
  night mode.
- **Settings (`/settings.html`)**: display options, alarms, time zone, host and
  NTP settings, MQTT and system actions. The live preview is also shown here.
- **File management (`/files.html`)**: browse LittleFS directories, open,
  download, rename and delete files, or open the upload page. Opening or
  downloading `/config.json` returns the current configuration with the MQTT
  password masked, rather than the stored file. Deleting or renaming web
  files can make the interface unavailable; `/upload` remains available for
  recovery. The file management page and its API require matching firmware
  and web files. Renaming and deleting apply to files, not directories.
- **File upload (`/upload`)**: upload individual files to LittleFS. A successful
  upload reports the filename and byte count.
- **System information (`/info`)**: JSON status including free heap in bytes
  (`heap` and `freeheap`) and heap fragmentation in percent (`heapfragmentation`
  on ESP8266).

The preview displays the last output colors of all 110 letters and four corner
LEDs, with dim colors brightened for readability. The interval can be set on
the Settings page from 0 (no pause) to 86400 seconds (default 0.5 seconds) and applies
to all browsers. After each response, error, or 3-second timeout, the preview
waits the configured interval before requesting another update. Requests do
not overlap. The live preview and current-effect display require compatible
firmware and web files.

The NTP server is configured as an IPv4 address. The selected time zone is
restored after a reboot. The daylight-saving rule is European.

## Network security

The HTTP interface, including file management, file upload and configuration
endpoints, has no authentication or HTTPS. Other files may contain sensitive
information. Arduino OTA is also unauthenticated in the current firmware.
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
