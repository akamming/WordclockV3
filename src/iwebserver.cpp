// ESP8266 Wordclock
// Copyright (C) 2016 Thoralt Franz, https://github.com/thoralt
//
//  This module encapsulates a small webserver. It replies to requests on port 80
//  and triggers actions, manipulates configuration attributes or serves files
//  from the internal flash file system.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//g
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
#include <Arduino.h>
#include <FS.h>
#include <ArduinoJson.h>

#include "ledfunctions.h"
#include "brightness.h"
#include "file_paths.h"
#include "iwebserver.h"
#include "mqtt.h"
#include "ntp.h"
#include <WiFiManager.h>          //https://github.com/tzapu/WiFiManager WiFi Configuration Magic

#ifdef DEBUG
#include "EspSaveCrash.h"
#endif

#define GETCONFIGMESSAGESIZE 2000
#define INFOMESSAGESIZE 600

const char HTTP_UPLOAD_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="nl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#111a24"><title>Bestanden uploaden | Woordklok</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#111a24;color:#f5f2e9;font:15px/1.5 "Segoe UI","Helvetica Neue",Helvetica,sans-serif}
.app{max-width:920px;margin:auto;padding:30px clamp(20px,4vw,48px)}
.brand{font-size:12px;font-weight:750;letter-spacing:.16em}.brand span{color:#a4b1b8}
header{padding-bottom:42px}h1{margin:72px 0 10px;font-size:clamp(36px,5vw,58px);font-weight:500;letter-spacing:-.055em;line-height:1.08}
p{color:#a4b1b8}.card{padding:clamp(22px,3vw,34px);border:1px solid #344451;border-radius:18px;background:#1c2834}
.eyebrow{color:#e6bd84;font-size:10px;font-weight:700;letter-spacing:.16em}h2{font-size:25px;font-weight:550;letter-spacing:-.035em;margin:0}
form{display:grid;gap:18px;margin-top:24px}label{font-size:12px;font-weight:600;color:#c5ced1}
input[type=file]{width:100%;margin-top:8px;padding:12px;border:1px solid #40505c;border-radius:9px;background:#15212b;color:#f5f2e9}
button{padding:12px 16px;border:1px solid #e6bd84;border-radius:9px;background:#e6bd84;color:#202630;font:600 14px "Segoe UI",sans-serif;cursor:pointer}
button:hover{background:#f0cfa0}a{color:#e6bd84;text-decoration:none}a:hover{text-decoration:underline}
.links{display:flex;gap:24px;flex-wrap:wrap;margin-top:24px;font-size:13px;font-weight:600}
.status{color:#e6bd84;overflow-wrap:anywhere}footer{margin-top:30px;color:#87969e;font-size:10px;font-weight:700;letter-spacing:.12em}
:focus-visible{outline:2px solid #e6bd84;outline-offset:3px}
</style></head><body><div class="app">
<header><div class="brand">WOORDKLOK <span>/ V3</span></div><h1>Bestanden uploaden.</h1><p>Beheer de bestanden van je woordklok.</p></header>
<main class="card"><div class="eyebrow">SYSTEEM / BESTANDEN</div><h2>Upload een bestand</h2>
<p>Upload bestanden voor de webinterface, zoals index.html, settings.html, index.css en scripts.</p>
<p class="status" id="status" role="status"></p>
<form action="/upload" method="post" enctype="multipart/form-data">
<label for="file">Kies een bestand<input id="file" type="file" name="name" required></label>
<button type="submit">Bestand uploaden &uarr;</button></form>
<nav class="links" aria-label="Navigatie"><a href="/">&#8592; Naar de klok</a><a href="/settings.html">Instellingen &#8599;</a><a href="/files.html">Bestandsbeheer &#8599;</a></nav>
</main><footer>WOORDKLOK / V3</footer></div>
<script>
const params=new URLSearchParams(location.search);
if(params.get('success')==='1'){
  const name=params.get('name'),bytes=params.get('bytes');
  document.getElementById('status').textContent=name!==null&&bytes!==null&&/^\d+$/.test(bytes)
    ? 'Bestand succesvol geüpload: '+name+' ('+bytes+' bytes).'
    : 'Bestand succesvol geüpload.';
}
</script>
</body></html>)rawliteral";

//---------------------------------------------------------------------------------------
// global instance
//---------------------------------------------------------------------------------------
WebServerClass iWebServer = WebServerClass();
#ifdef DEBUG
EspSaveCrash SaveCrash;
#endif
//---------------------------------------------------------------------------------------
// WebServerClass
//
// Constructor, currently empty
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
WebServerClass::WebServerClass()
{
}

//---------------------------------------------------------------------------------------
// ~WebServerClass
//
// Destructor, removes allocated web server object
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
WebServerClass::~WebServerClass()
{
	if (this->server)
		delete this->server;
}

//---------------------------------------------------------------------------------------
// begin
//
// Sets up internal handlers and starts the server at port 80
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::begin()
{
	// LittleFS.begin(); // Also called by Config, so can be removed here
#ifdef ESP32
  this->server = new WebServer(80);
#else
  this->server = new ESP8266WebServer(80);
#endif
	this->server->on("/setcolor", std::bind(&WebServerClass::handleSetColor, this));
	this->server->on("/info", std::bind(&WebServerClass::handleInfo, this));
	this->server->on("/saveconfig", std::bind(&WebServerClass::handleSaveConfig, this));
	this->server->on("/loadconfig", std::bind(&WebServerClass::handleLoadConfig, this));
	this->server->on("/setheartbeat", std::bind(&WebServerClass::handleSetHeartbeat, this));
	this->server->on("/setntpserver", std::bind(&WebServerClass::handleSetNtpServer, this));
  this->server->on("/setbrightness", std::bind(&WebServerClass::handleSetBrightness, this));
  this->server->on("/setbluecorrection", std::bind(&WebServerClass::handleSetBlueCorrection, this));
	this->server->on("/getadc", std::bind(&WebServerClass::handleGetADC, this));
	this->server->on("/setmode", std::bind(&WebServerClass::handleSetMode, this));
  this->server->on("/setanimspeed", std::bind(&WebServerClass::handleSetAnimSpeed, this));
	this->server->on("/settimezone", std::bind(&WebServerClass::handleSetTimeZone, this));
  this->server->on("/resetwificredentials", std::bind(&WebServerClass::handleResetWifiCredentials, this));
  this->server->on("/factoryreset", std::bind(&WebServerClass::handleFactoryReset, this));
  this->server->on("/reset", std::bind(&WebServerClass::handleReset, this));
  this->server->on("/setnightmode", std::bind(&WebServerClass::handleSetNightMode, this));
  this->server->on("/getconfig", std::bind(&WebServerClass::handleGetConfig, this));
  this->server->on("/ledstate", HTTP_GET, std::bind(&WebServerClass::handleLedState, this));
  this->server->on("/setpreviewinterval", HTTP_POST, std::bind(&WebServerClass::handleSetPreviewInterval, this));
  this->server->on("/config.json", std::bind(&WebServerClass::handleGetConfig, this));
  this->server->on("/setalarm", std::bind(&WebServerClass::handleSetAlarm, this));
  this->server->on("/sethostname", std::bind(&WebServerClass::handleSetHostname, this));
  this->server->on("/upload", HTTP_GET, std::bind(&WebServerClass::sendUploadForm, this));  
  this->server->on("/upload", HTTP_POST, std::bind(&WebServerClass::finishFileUpload, this), std::bind(&WebServerClass::handleFileUpload, this));
  this->server->on("/api/files", HTTP_GET, std::bind(&WebServerClass::handleFileList, this));
  this->server->on("/api/files/download", HTTP_GET, std::bind(&WebServerClass::handleFileDownload, this));
  this->server->on("/api/files/rename", HTTP_POST, std::bind(&WebServerClass::handleFileRename, this));
  this->server->on("/api/files/delete", HTTP_POST, std::bind(&WebServerClass::handleFileDelete, this));


#ifdef DEBUG
  this->server->on("/h", std::bind(&WebServerClass::handleH, this));
  this->server->on("/m", std::bind(&WebServerClass::handleM, this));
  this->server->on("/r", std::bind(&WebServerClass::handleR, this));
  this->server->on("/g", std::bind(&WebServerClass::handleG, this));
  this->server->on("/b", std::bind(&WebServerClass::handleB, this));
  this->server->on("/showcrashlog", std::bind(&WebServerClass::handleShowCrashLog, this));
  this->server->on("/clearcrashlog", std::bind(&WebServerClass::handleClearCrashLog, this));
  this->server->on("/debug", std::bind(&WebServerClass::handleDebug, this));
#endif
  

	this->server->onNotFound(std::bind(&WebServerClass::handleNotFound, this));

  // Generic code which passess all webrequeststs.
#ifndef ESP32
  this->server->addHook([](const String & method, const String & url, WiFiClient * client, ESP8266WebServer::ContentTypeFunction contentType) {
    /* (void)method;      // GET, PUT, ...
    (void)url;         // example: /root/myfile.html
    (void)client;      // the webserver tcp client connection
    (void)contentType; // contentType(".html") => "text/html" */

    if (url != "/ledstate") Serial.printf("%s called\n\r",url.c_str());

    return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
  });
#endif
 
	this->server->begin();
}

void WebServerClass::handleLedState()
{
  this->server->sendHeader("Cache-Control", "no-store");
  this->server->sendHeader("X-Preview-Interval-Ms", String(Config.previewIntervalMs));
  uint8_t colors[NUM_PIXELS * 3];
  if (!LED.getDisplayedColors(colors))
  {
    this->server->send(503, "text/plain", "LED display unavailable");
    return;
  }

  this->server->sendHeader("X-Display-Mode", String(static_cast<int>(LED.getMode())));
  this->server->send(200, "application/octet-stream", colors, sizeof(colors));
}

void WebServerClass::handleSetPreviewInterval()
{
  String value = this->server->arg("value");
  if (value.length() == 0 || value.length() > 8) {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldige interval."));
    return;
  }
  for (unsigned int i = 0; i < value.length(); i++) {
    if (value[i] < '0' || value[i] > '9') {
      this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldige interval."));
      return;
    }
  }
  unsigned long interval = value.toInt();
  if (interval > PREVIEW_INTERVAL_MAX_MS) {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Interval moet tussen 0 en 86400000 ms liggen."));
    return;
  }
  Config.previewIntervalMs = interval;
  Config.saveDelayed();
  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

void WebServerClass::handleFileList()
{
  String path = this->server->hasArg("dir") ? this->server->arg("dir") : "/";
  if (!validFilePath(path.c_str(), true)) {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldige map."));
    return;
  }
  File directory = LittleFS.open(path, "r");
  if (!directory || !directory.isDirectory()) {
    this->server->send(404, FPSTR(CT_TEXT_PLAIN), F("Map niet gevonden."));
    return;
  }
  directory.close();

  JsonDocument doc;
  JsonArray entries = doc.to<JsonArray>();
  Dir dir = LittleFS.openDir(path);
  while (dir.next()) {
    JsonObject entry = entries.add<JsonObject>();
    entry["name"] = dir.fileName();
    entry["directory"] = dir.isDirectory();
    if (!dir.isDirectory()) entry["size"] = dir.fileSize();
  }
  if (doc.overflowed()) {
    this->server->send(500, FPSTR(CT_TEXT_PLAIN), F("Bestandslijst past niet in het geheugen."));
    return;
  }
  String response;
  if (serializeJson(doc, response) != measureJson(doc)) {
    this->server->send(500, FPSTR(CT_TEXT_PLAIN), F("Bestandslijst kon niet worden gemaakt."));
    return;
  }
  this->server->sendHeader("Cache-Control", "no-store");
  this->server->send(200, FPSTR(CT_APP_JSON), response);
}

void WebServerClass::handleFileDownload()
{
  String path = this->server->arg("path");
  if (!validFilePath(path.c_str())) {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldig bestandspad."));
    return;
  }
  File file = LittleFS.open(path, "r");
  if (!file || file.isDirectory()) {
    this->server->send(404, FPSTR(CT_TEXT_PLAIN), F("Bestand niet gevonden."));
    return;
  }
  this->server->sendHeader("Content-Disposition", "attachment");
  if (path == CONFIGFILE) {
    file.close();
    handleGetConfig();
    return;
  }
  this->server->streamFile(file, FPSTR(CT_APP_OCTET));
  file.close();
}

void WebServerClass::handleFileRename()
{
  String path = this->server->arg("path");
  String name = this->server->arg("name");
  int slash = path.lastIndexOf('/');
  String target = path.substring(0, slash + 1) + name;
  if (!validFilePath(path.c_str()) || name.indexOf('/') >= 0 ||
      !validFilePath(target.c_str()) || name == "." || name == "..") {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldige bestandsnaam."));
    return;
  }
  File file = LittleFS.open(path, "r");
  if (!file || file.isDirectory()) {
    this->server->send(404, FPSTR(CT_TEXT_PLAIN), F("Bestand niet gevonden."));
    return;
  }
  file.close();
  if (LittleFS.exists(target)) {
    this->server->send(409, FPSTR(CT_TEXT_PLAIN), F("Deze naam bestaat al."));
    return;
  }
  if (!LittleFS.rename(path, target)) {
    this->server->send(500, FPSTR(CT_TEXT_PLAIN), F("Hernoemen mislukt."));
    return;
  }
  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

void WebServerClass::handleFileDelete()
{
  String path = this->server->arg("path");
  if (!validFilePath(path.c_str())) {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldig bestandspad."));
    return;
  }
  File file = LittleFS.open(path, "r");
  if (!file || file.isDirectory()) {
    this->server->send(404, FPSTR(CT_TEXT_PLAIN), F("Bestand niet gevonden."));
    return;
  }
  file.close();
  if (!LittleFS.remove(path)) {
    this->server->send(500, FPSTR(CT_TEXT_PLAIN), F("Verwijderen mislukt."));
    return;
  }
  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// finishFileUpload
//
// Sends 200 code to user
//
//---------------------------------------------------------------------------------------
void WebServerClass::finishFileUpload()
{
  if (uploadFailed || !uploadCompleted) {
    uploadFailed = false;
    uploadCompleted = false;
    this->server->send(500, FPSTR(CT_TEXT_PLAIN), F("Upload mislukt: bestand kon niet worden opgeslagen."));
    return;
  }
  uploadCompleted = false;
  HTTPUpload& upload = this->server->upload();
  String location = "/upload?success=1&name=";
  const char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < upload.filename.length(); i++) {
    uint8_t c = static_cast<uint8_t>(upload.filename[i]);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      location += static_cast<char>(c);
    } else {
      location += '%';
      location += hex[c >> 4];
      location += hex[c & 0x0f];
    }
  }
  location += "&bytes=";
  location += String(upload.totalSize);
  this->server->sendHeader("Location", location);
  this->server->send(303);
}

//---------------------------------------------------------------------------------------
// sendUploadForm
//
// Sends uploadform back to user
//
//---------------------------------------------------------------------------------------
void WebServerClass::sendUploadForm()
{
  Serial.println(F("sendUploadForm"));

  this->server->send_P(200, CT_TEXT_HTML, HTTP_UPLOAD_PAGE);
}

//---------------------------------------------------------------------------------------
// handleFileUpload
//
// Store file on LittleFS 
//
//---------------------------------------------------------------------------------------
void WebServerClass::handleFileUpload(){ // upload a new file to the LittleFS
  HTTPUpload& upload = this->server->upload();
  if(upload.status == UPLOAD_FILE_START){
    uploadFailed = false;
    uploadCompleted = false;
    Serial.println(F("Upload file start"));
    String filename = upload.filename;
    if(!filename.startsWith("/")) filename = "/"+filename;
    Serial.print(F("handleFileUpload Name: ")); Serial.println(filename);
    Serial.println(F("HandleFileUpload Name ")+filename);
    fsUploadFile = LittleFS.open(filename, "w");            // Open the file for writing in LittleFS (create if it doesn't exist)
    if (!fsUploadFile) {
      uploadFailed = true;
      Serial.println(F("Upload failed: couldn't create file"));
    }
    filename = String();
  } else if(upload.status == UPLOAD_FILE_WRITE){
    Serial.println(F("Upload file write"));
    if(fsUploadFile && fsUploadFile.write(upload.buf, upload.currentSize) != upload.currentSize) {
      uploadFailed = true;
      Serial.println(F("Upload failed: couldn't write file"));
    }
  } else if(upload.status == UPLOAD_FILE_END){
    Serial.println(F("Upload file end"));
    if(fsUploadFile) {                                    // If the file was successfully created
      fsUploadFile.close();                               // Close the file again
      Serial.print(F("handleFileUpload Size: ")); 
      Serial.println(upload.totalSize);
      uploadCompleted = !uploadFailed;
    } else {
      uploadFailed = true;
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (fsUploadFile) fsUploadFile.close();
    uploadFailed = true;
    Serial.println(F("Upload aborted"));
  }
}


//---------------------------------------------------------------------------------------
// process
//
// Must be called repeatedly from main loop
//
// ->
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::process()
{
	this->server->handleClient();
}

//---------------------------------------------------------------------------------------
// serveFile
//
// Looks up a given file name in internal flash file system, streams the file if found
//
// -> path: name of the file; "index.html" will be added if name ends with "/"
// <- true: file was found and served to client
//	false: file not found
//---------------------------------------------------------------------------------------
bool WebServerClass::serveFile(const char url[])
{
	Serial.printf("WebServerClass::serveFile(): %s\n\rE",url);

  String path(url);
  if (path.endsWith("/")) path += "index.html";
	if (LittleFS.exists(path))
	{
		File file = LittleFS.open(path, "r");
    if (this->server->hasArg("download")) this->server->streamFile(file, FPSTR(CT_APP_OCTET));
		else if (path.endsWith(".htm") || path.endsWith(".html")) this->server->streamFile(file, FPSTR(CT_TEXT_HTML));
    else if (path.endsWith(".css")) this->server->streamFile(file, FPSTR(CT_TEXT_CSS));
    else if (path.endsWith(".js")) this->server->streamFile(file, FPSTR(CT_TEXT_JS));
    else if (path.endsWith(".png")) this->server->streamFile(file, FPSTR(CT_IMAGE_PNG));
    else if (path.endsWith(".gif")) this->server->streamFile(file, FPSTR(CT_IMAGE_GIF));
    else if (path.endsWith(".jpg")) this->server->streamFile(file, FPSTR(CT_IMAGE_JPEG));
    else if (path.endsWith(".ico")) this->server->streamFile(file, FPSTR(CT_IMAGE_ICON));
    else if (path.endsWith(".xml")) this->server->streamFile(file, FPSTR(CT_TEXT_XML));
    else if (path.endsWith(".pdf")) this->server->streamFile(file, FPSTR(CT_APP_PDF));
    else if (path.endsWith(".zip")) this->server->streamFile(file, FPSTR(CT_APP_ZIP));
    else if (path.endsWith(".gz")) this->server->streamFile(file, FPSTR(CT_APP_GZIP));
    else if (path.endsWith(".json")) this->server->streamFile(file, FPSTR(CT_APP_JSON));
     else this->server->streamFile(file, FPSTR(CT_TEXT_PLAIN));
		file.close();
		return true;
	}
	return false;
}

//---------------------------------------------------------------------------------------
// handleFactoryReset
//
// Handles the /factoryreset request, reset wifi credentials, reset config and reboot
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleFactoryReset() 
{
  Serial.println(F("Reset Config"));
  Config.reset();
  Config.save();

  /* Serial.println("Resetting Wifi Credentials");
  WiFiManager wifiManager;
  wifiManager.resetSettings(); */

  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK)); 
  MQTT.PublishStatus("offline");

  delay(500); // wait half a second, then reset
#ifdef ESP32
  ESP.restart();
#else
  ESP.reset();
#endif
}

//---------------------------------------------------------------------------------------
// handleReset
//
// Handles the /reset request, just reboot the device
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleReset() 
{
  Serial.println(F("Manual reboot"));
  MQTT.PublishStatus("offline");

  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK)); 
  
  delay(500); // wait half a second, then reset
#ifdef ESP32
  ESP.restart();
#else
  ESP.reset();
#endif
}


//---------------------------------------------------------------------------------------
// handleResetWifiCredentials
//
// Handles the /resetWifiCredentials request, reset wifi credentials and reboot, so wifimanager will take over
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleResetWifiCredentials() 
{
  Serial.println(F("Resetting Wifi Credentials"));
  WiFiManager wifiManager;
  wifiManager.resetSettings();
  MQTT.PublishStatus("offline");
  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));

#ifdef ESP32
  ESP.restart();
#else 
  ESP.reset();
#endif
}

#ifdef DEBUG
void WebServerClass::handleDebug()
{
  if(this->server->hasArg("led") &&
         this->server->hasArg("r") &&
         this->server->hasArg("g") &&
         this->server->hasArg("b"))
  {
    int led = this->server->arg("led").toInt();
    int r = this->server->arg("r").toInt();
    int g = this->server->arg("g").toInt();
    int b = this->server->arg("b").toInt();
    if(led < 0) led = 0;
    if(led >= NUM_PIXELS) led = NUM_PIXELS - 1;
    if(r < 0) r = 0;
    if(r > 255) r = 255;
    if(g < 0) g = 0;
    if(g > 255) g = 255;
    if(b < 0) b = 0;
    if(b > 255) b = 255;

    LED.currentValues[led*3+0] = r;
    LED.currentValues[led*3+1] = g;
    LED.currentValues[led*3+2] = b;
    LED.show();
    Config.debugMode = 1;
  }

  if(this->server->hasArg("clear"))
  {
    for(int i=0; i<3*NUM_PIXELS; i++) LED.currentValues[i] = 0;
    LED.show();
  }

  if(this->server->hasArg("end"))
  {
    Config.debugMode = 0;
  }
  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// handleM
//
// Handles the /m request, increments the minutes counter (for testing purposes)
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleM()
{
	if (NTP.incrementMinute())
		this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
	else
		this->server->send(500, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_ERR));
}

//---------------------------------------------------------------------------------------
// handleH
//
// Handles the /h request, increments the hours counter (for testing purposes)
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleH()
{
	if (NTP.incrementHour())
		this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
	else
		this->server->send(500, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_ERR));
}

//---------------------------------------------------------------------------------------
// handleR
//
// Handles the /r request, sets LED matrix to all red (for testing purposes)
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleR()
{
	LED.setMode(DisplayMode::red);
	this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// handleG
//
// Handles the /g request, sets LED matrix to all green (for testing purposes)
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleG()
{
	LED.setMode(DisplayMode::green);
	this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// handleB
//
// Handles the /b request, sets LED matrix to all blue (for testing purposes)
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleB()
{
	LED.setMode(DisplayMode::blue);
	this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// handleCrashLog()
//
// Outputs the crashlog
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleShowCrashLog()
{
  char buffer[2048]="";
  SaveCrash.print(buffer,sizeof(buffer));
  this->server->send(200, "text/plain", buffer);
}

//---------------------------------------------------------------------------------------
// clearCrashLog()
//
// clears the crashlog
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleClearCrashLog()
{
  SaveCrash.clear();
  this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

#endif

//---------------------------------------------------------------------------------------
// handleSetBrightness
//
// Handles the /setbrightness request, sets LED matrix to selected brightness, 256 = auto
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetBrightness()
{
	if(this->server->hasArg("value"))
	{
    Serial.println(F("SetBrightness"));
		Brightness.brightnessOverride = this->server->arg("value").toInt();
    Config.save();
		this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
	}
}

//---------------------------------------------------------------------------------------
// handleSetBlueCorrection
//
// Handles the /setbluecorrection request, boosts blue for "het is" letters
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetBlueCorrection()
{
  if(this->server->hasArg("value"))
  {
    int value = this->server->arg("value").toInt();
    if(value < 0) value = 0;
    if(value > 100) value = 100;
    Config.blueCorrection = value;
    Config.saveDelayed();
    this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
  }
}

//---------------------------------------------------------------------------------------
// handleSetNightMode
//
// Handles the /setnightmode request, sets LED matrix to night mode palette
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetNightMode()
{
  Serial.println(F("SetNightMode"));
  if(this->server->hasArg("value"))
  {
    Config.nightmode = (this->server->hasArg("value") && this->server->arg("value") == "1");
    Config.saveDelayed();
    this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
  }
}


void WebServerClass::handleGetADC()
{
  
	int __attribute__ ((unused)) temp = Brightness.value(); // to trigger A/D conversion

  char buf[318];
  sprintf(buf,"%f",Brightness.avg);
	this->server->send(200, "text/plain", buf);
}

//---------------------------------------------------------------------------------------
// handleSetTimeZone
//
// Handles the /settimezone request. Saves the time zone
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetTimeZone()
{
  int newTimeZone = -999;
	if(this->server->hasArg("value"))
	{
		newTimeZone = this->server->arg("value").toInt();
		if(newTimeZone < - 12 || newTimeZone > 14)
		{
			this->server->send(400, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_ERR));
		}
		else
		{
			Config.timeZone = newTimeZone;
			Config.save();
			NTP.setTimeZone(Config.timeZone);
			this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
		}
	}
}


//---------------------------------------------------------------------------------------
// handleSetAnimspeed
//
// Handles the /setanimspeed request. Sets the animationspeed between 1..100
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetAnimSpeed()
{
  if(this->server->hasArg("value"))
  {
    // get value
    byte animspeed=this->server->arg("value").toInt();
    
    // Check value
    if (animspeed>0&&animspeed<=100)
    {
      Config.animspeed=animspeed;
      Config.saveDelayed();
      this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
    } else {
      this->server->send(200, FPSTR(CT_TEXT_PLAIN), F("Value should be min 1 or max 100"));
    }
  } else {
    this->server->send(200, FPSTR(CT_TEXT_PLAIN), F("Missing value"));
  }
}


//---------------------------------------------------------------------------------------
// handleSetMode
//
// Handles the /setmode request. Sets the display mode to one of the allowed values,
// saves it as the new default mode.
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetMode()
{
	DisplayMode mode = DisplayMode::invalid;

	if(this->server->hasArg("value"))
	{
		// handle each allowed value for safety
		if(this->server->arg("value") == "0") mode = DisplayMode::plain;
		if(this->server->arg("value") == "1") mode = DisplayMode::fade;
		if(this->server->arg("value") == "2") mode = DisplayMode::flyingLettersVerticalUp;
		if(this->server->arg("value") == "3") mode = DisplayMode::flyingLettersVerticalDown;
		if(this->server->arg("value") == "4") mode = DisplayMode::explode;
    if(this->server->arg("value") == "5") mode = DisplayMode::plasma;
    if(this->server->arg("value") == "6") mode = DisplayMode::matrix;
    if(this->server->arg("value") == "7") mode = DisplayMode::heart;
    if(this->server->arg("value") == "8") mode = DisplayMode::fire;
    if(this->server->arg("value") == "9") mode = DisplayMode::stars;
    if(this->server->arg("value") == "10") mode = DisplayMode::random;
    if(this->server->arg("value") == "11") mode = DisplayMode::HorizontalStripes;
    if(this->server->arg("value") == "12") mode = DisplayMode::VerticalStripes;
    if(this->server->arg("value") == "13") mode = DisplayMode::RandomDots;
    if(this->server->arg("value") == "14") mode = DisplayMode::RandomStripes;
    if(this->server->arg("value") == "15") 
    {
      mode = DisplayMode::RotatingLine;
      LED.X1=0;
      LED.Y1=0;
    }
    if(this->server->arg("value") == "16") mode = DisplayMode::christmastree;
    if(this->server->arg("value") == "17") mode = DisplayMode::jinglebells;
    if(this->server->arg("value") == "18") mode = DisplayMode::merryChristmas;
    if(this->server->arg("value") == "19") mode = DisplayMode::happyNewYear;
    if(this->server->arg("value") == "20") mode = DisplayMode::pong;
    if(this->server->arg("value") == "21") mode = DisplayMode::ripple;
    if(this->server->arg("value") == "22") mode = DisplayMode::rippleColor;
    if(this->server->arg("value") == "23") mode = DisplayMode::polarLights;
    if(this->server->arg("value") == "24") mode = DisplayMode::dnaSpiral;
    if(this->server->arg("value") == "25") mode = DisplayMode::spaceships;
	}

	if(mode == DisplayMode::invalid)
	{
		this->server->send(400, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_ERR));
	}
	else
	{
		LED.setMode(mode);
    LED.lastOffset=0; // in case of moving effects, reset from start
		Config.defaultMode = mode;
		Config.save();
		this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
	}
}

//---------------------------------------------------------------------------------------
// handleNotFound
//
// Handles all requests not bound to other handlers, tries to serve a file if found in
// flash, responds with 404 otherwise
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleNotFound()
{
  const String uri = this->server->uri();
  const String previewPrefix = "/file-preview";
  if (uri.startsWith(previewPrefix + "/")) {
    String path = this->server->urlDecode(uri.substring(previewPrefix.length()));
    if (!validFilePath(path.c_str())) {
      this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Ongeldig bestandspad."));
      return;
    }
    File file = LittleFS.open(path, "r");
    if (!file || file.isDirectory()) {
      this->server->send(404, FPSTR(CT_TEXT_PLAIN), F("Bestand niet gevonden."));
      return;
    }
    file.close();
    if (path == CONFIGFILE) {
      handleGetConfig();
      return;
    }
    if (!serveFile(path.c_str())) {
      this->server->send(500, FPSTR(CT_TEXT_PLAIN), F("Bestand kon niet worden geopend."));
    }
    return;
  }

  // first, try to serve the requested file from flash
  if (!serveFile(uri.c_str()))
  {
    this->server->send(404, "text/html",
      F("<html><body>File Not Found<br>Upload page: <a href=\"/upload\">/upload</a></body></html>"));
  }
}

//---------------------------------------------------------------------------------------
// handleSetNtpServer
//
// Sets a new IP address for the NTP client
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetNtpServer()
{
	if (this->server->hasArg("ip"))
	{
		IPAddress ip;
		if (ip.fromString(this->server->arg("ip")))
		{
			// set IP address in config
			Config.ntpserver = ip;
			Config.save();

			// set IP address in client
			NTP.setServer(ip);
		}
	}
	this->server->send(200, "application/json", "OK");
}

//---------------------------------------------------------------------------------------
// handleInfo
//
// Handles requests to "/info", replies with JSON structure containing system status
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleInfo()
{
	JsonDocument json;
	const uint32_t freeHeap = ESP.getFreeHeap();
	json["heap"] = freeHeap;
	json["freeheap"] = freeHeap;
	json["sketchsize"] = ESP.getSketchSize();
	json["sketchspace"] = ESP.getFreeSketchSpace();
	json["cpufrequency"] = ESP.getCpuFreqMHz();
	json["sdkversion"] = ESP.getSdkVersion();
  json["usedledlibrary"] = LED.UsedLedLib;
#ifdef ESP32
  json["chiprevision"] = ESP.getChipRevision();
#else
  json["heapfragmentation"] = ESP.getHeapFragmentation();
  json["resetreason"] = ESP.getResetReason();
  json["resetinfo"] = ESP.getResetInfo();
  json["chipid"] = ESP.getChipId();
  json["coreversion"] = ESP.getCoreVersion ();
  json["bootversion"] = ESP.getBootVersion();
  json["bootmode"] = ESP.getBootMode();
  json["flashid"] = ESP.getFlashChipId();
  json["flashspeed"] = ESP.getFlashChipSpeed();
  json["flashsize"] = ESP.getFlashChipRealSize();
#endif
  json["configsize"] = Config.Configsize();
  json["MQTTConnected"] = MQTT.connected(); // ? "Yes " : "No" ;

  switch (NTP.weekday)
  {
    case 0:
      json["CurrentDay"]="Sunday"; break;
    case 1:
      json["CurrentDay"]="Monday"; break;
    case 2:
      json["CurrentDay"]="Tuesday"; break;
    case 3:
      json["CurrentDay"]="Wednesday"; break;
    case 4:
      json["CurrentDay"]="Thursday"; break;
    case 5:
      json["CurrentDay"]="Friday"; break;
    case 6:
      json["CurrentDay"]="Saturday"; break;
    default:
      json["CurrentDay"]="Unknown"; 
  }

  // 64 bit, so the uptime does not wrap after 49 days
#ifdef ESP32
  uint64_t milliseconds = esp_timer_get_time() / 1000;
#else
  uint64_t milliseconds = micros64() / 1000;
#endif
  long seconds=milliseconds/1000;
  int msecs = milliseconds % 1000;
  int secs = seconds % 60;
  int mins = (seconds/60) % 60;
  int hrs = (seconds/3600) % 24;
  int days = (seconds/(3600*24));

#ifdef ESP32
  // for some reasons ESP32 crashes when using char buffers
  json["uptime"] = String(days)+" days, "+String(hrs)+" hours, "+String(mins)+" mins, "+String(secs)+" seconds, "+String(msecs)+" milliseconds";
  json["CurrentTime"] = String(NTP.h)+":"+String(NTP.m)+":"+String(NTP.s)+"."+String(NTP.ms);
  json["CurrentDate"] = String(NTP.day)+"/"+String(NTP.month)+"/"+String(NTP.year);
#else
  char buffer[100];
  sprintf(buffer, "%i days, %i hours, %i mins, %i seconds, %i milliseconds", days, hrs, mins, secs, msecs);
  json["uptime"] = buffer;
  sprintf(buffer, "%02i:%02i:%02i.%03i",NTP.h,NTP.m,NTP.s,NTP.ms);
  json["CurrentTime"] = buffer;
  sprintf(buffer, "%i/%i/%i",NTP.day, NTP.month,NTP.year);
  json["CurrentDate"] = buffer;
#endif

  String buf;
  serializeJsonPretty(json,buf);
	this->server->send(200, "application/json", buf);
}

//---------------------------------------------------------------------------------------
// extractColor
//
// Converts the given web server argument to a color struct
// -> argName: Name of the web server argument
//	result: Pointer to palette_entry struct to receive result
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::extractColor(char argName[], palette_entry& result)
{
	char c[3];


	if (this->server->hasArg(argName) && this->server->arg(argName).length() == 6)
	{
		String color = this->server->arg(argName);
		color.substring(0, 2).toCharArray(c, sizeof(c));
		result.r = strtol(c, NULL, 16);
		color.substring(2, 4).toCharArray(c, sizeof(c));
		result.g = strtol(c, NULL, 16);
		color.substring(4, 6).toCharArray(c, sizeof(c));
		result.b = strtol(c, NULL, 16);
	}
}

//---------------------------------------------------------------------------------------
// handleSetColor
//
// Handles the "/setcolor" request, expects arguments:
//	/setcolor?fg=xxxxxx&bg=yyyyyy&s=zzzzzz
//	with xxxxxx, yyyyyy and zzzzzz being hexadecimal HTML colors (without leading '#')
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetColor()
{
  this->extractColor((char *)"fg", Config.fg);
  // Update enabled state: ON if color is not 0,0,0, OFF if it is 0,0,0
  Config.fg_enabled = (Config.fg.r != 0 || Config.fg.g != 0 || Config.fg.b != 0);
  
	this->extractColor((char *)"bg", Config.bg);
  // Update enabled state: ON if color is not 0,0,0, OFF if it is 0,0,0
  Config.bg_enabled = (Config.bg.r != 0 || Config.bg.g != 0 || Config.bg.b != 0);
  
	this->extractColor((char *)"s", Config.s);
  // Update enabled state: ON if color is not 0,0,0, OFF if it is 0,0,0
  Config.s_enabled = (Config.s.r != 0 || Config.s.g != 0 || Config.s.b != 0);
  
	this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
	Config.saveDelayed();
}

//---------------------------------------------------------------------------------------
// handleSaveConfig
//
// Saves the current configuration to EEPROM
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSaveConfig()
{
  Serial.println(F("handleSaveConfig"));
  String Message;
  
  // for Debugging purposes
  Serial.println(String(F("Handling Command: Number of args received: "))+this->server->args());
  for (int i = 0; i < this->server->args(); i++) {
    Serial.println (String(F("Argument "))+String(i)+F(" -> ")+this->server->argName(i)+F(": ")+this->server->arg(i));
  } 

  // try to deserialize
  JsonDocument json;
  DeserializationError error = deserializeJson(json, this->server->arg("plain"));
  if (error) {
    Message=String("Invalid JSON: ")+error.f_str();
    this->server->send(500, "text/plain", Message.c_str());
    return;
  } else {
    const char* hostname = json["hostname"].as<const char*>();
    const char* mqttserver = json["mqttserver"].as<const char*>();
    const char* mqttuser = json["mqttuser"].as<const char*>();
    const char* mqttpass = json["mqttpass"].as<const char*>();
    if (!hostname || !mqttserver || !mqttuser || !mqttpass ||
        strlen(hostname) >= CONFIGSTRINGSIZE || strlen(mqttserver) >= CONFIGSTRINGSIZE ||
        strlen(mqttuser) >= CONFIGSTRINGSIZE || strlen(mqttpass) >= CONFIGSTRINGSIZE) {
      this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Invalid or oversized configuration string"));
      return;
    }
    //save the custom parameters to FS
    Serial.println(F("saving config"));

    // hostname
    strcpy(Config.hostname, hostname);
    // ntp server    
    IPAddress ip;
		if (ip.fromString(String(json["ntpserver"])))
		{
			// set IP address in config
			Config.ntpserver = ip;

			// set IP address in client
			NTP.setServer(ip);
		}

    // mqttsettings
    Config.usemqtt=json["usemqtt"];
    Config.usemqttauthentication=json["usemqttauthentication"];
    strcpy(Config.mqttserver, mqttserver);
    Config.mqttport=json["mqttport"];
    strcpy(Config.mqttuser, mqttuser);
    if (strcmp(mqttpass, "*****") != 0) strcpy(Config.mqttpass, mqttpass);
    Config.mqttpersistence=json["mqttretained"];

    Config.save();
    MQTT.PublishStatus("offline");

    this->server->send(200, "text/plain", "New Config Saved");
    delay(500); // wait for server send to finish
#ifdef ESP32
    ESP.restart();
#else
    ESP.reset();
#endif

  }
}

//---------------------------------------------------------------------------------------
// handleLoadConfig
//
// Loads the current configuration from EEPROM
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleLoadConfig()
{
	Config.load();
	this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// handleSetHeartbeat
//
// Sets or resets the heartbeat flag in the configuration based on argument "state"
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetHeartbeat()
{
	Config.heartbeat = (this->server->hasArg("value") && this->server->arg("value") == "1");
	Config.save();
	this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
}

//---------------------------------------------------------------------------------------
// handleSetAlarm
//
// Sets an alarm
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetAlarm()
{
  String number = this->server->arg("number");
  if (this->server->hasArg("number") && number.length() == 1 &&
      number[0] >= '0' && number[0] <= '4') {
    int i = number[0] - '0';

    if (this->server->hasArg("time")) {
      // set time
      int index=this->server->arg("time").indexOf(":");
      int length=this->server->arg("time").length();
      Config.alarm[i].h=this->server->arg("time").substring(0,index).toInt();
      Config.alarm[i].m=this->server->arg("time").substring(index+1,length).toInt();
    }

    if (this->server->hasArg("duration")) {
      Config.alarm[i].duration=server->arg("duration").toInt();
    }

    
    if (this->server->hasArg("enabled") && this->server->arg("enabled").equalsIgnoreCase("On")) {
      Config.alarm[i].enabled=true;
    } else {
      Config.alarm[i].enabled=false;
    }

    if (this->server->hasArg("mode")) {
      if (this->server->arg("mode").equalsIgnoreCase("matrix")) 
        Config.alarm[i].mode = DisplayMode::matrix; 
      else if (this->server->arg("mode").equalsIgnoreCase("plasma"))
        Config.alarm[i].mode = DisplayMode::plasma; 
      else if (this->server->arg("mode").equalsIgnoreCase("fire"))
        Config.alarm[i].mode = DisplayMode::fire; 
      else if (this->server->arg("mode").equalsIgnoreCase("heart"))
        Config.alarm[i].mode = DisplayMode::heart;
      else if (this->server->arg("mode").equalsIgnoreCase("stars"))
        Config.alarm[i].mode = DisplayMode::stars;
      else if (this->server->arg("mode").equalsIgnoreCase("wakeup"))
        Config.alarm[i].mode = DisplayMode::wakeup;
      else
        Config.alarm[i].mode = DisplayMode::plasma;  // default
    }

    if (this->server->hasArg("type")) {
      if (this->server->arg("type").equalsIgnoreCase("eenmalig")) 
        Config.alarm[i].type = AlarmType::oneoff; 
      else if (this->server->arg("type").equalsIgnoreCase("altijd")) 
        Config.alarm[i].type = AlarmType::always; 
      else if (this->server->arg("type").equalsIgnoreCase("werkdagen")) 
        Config.alarm[i].type = AlarmType::workingdays; 
      else if (this->server->arg("type").equalsIgnoreCase("weekend")) 
        Config.alarm[i].type = AlarmType::weekend; 
      else
        Config.alarm[i].type = AlarmType::oneoff;  // default
    }
    
    this->server->send(200, FPSTR(CT_TEXT_PLAIN), FPSTR(HTTP_OK));
  } else {
    this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Invalid alarm number"));
    return;
  }

  Config.saveDelayed();
}

//---------------------------------------------------------------------------------------
// handleSetHostname
//
// Sets the currently active hostname
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleSetHostname()
{
  if(this->server->hasArg("value"))
  {
    String hostname = this->server->arg("value");
    if (hostname.length() >= CONFIGSTRINGSIZE) {
      this->server->send(400, FPSTR(CT_TEXT_PLAIN), F("Hostname too long"));
      return;
    }
    strcpy(Config.hostname, hostname.c_str());
    MQTT.PublishStatus("offline");

    Config.save();
#ifdef ESP32
    ESP.restart();
#else
    ESP.reset();
#endif
    this->server->send(200, FPSTR(CT_TEXT_PLAIN), Config.hostname);
  } else {
    this->server->send(200, FPSTR(CT_TEXT_PLAIN), F("invalid arg")); 
  }
}



//---------------------------------------------------------------------------------------
// handleGetConfig
//
// Outputs the currently active config in JSON
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void WebServerClass::handleGetConfig()
{
  // Get Config
  JsonDocument json = Config.json();

  // Overrulle password with 5 stars
  json["mqttpass"] = "*****"; 

  String buf;
  serializeJsonPretty(json, buf);
  this->server->send(200, "application/json", buf); 
}
