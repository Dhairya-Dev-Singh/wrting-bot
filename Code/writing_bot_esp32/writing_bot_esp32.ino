#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include "page.h"

const char WIFI_NAME[] = "WritingBot";
const char WIFI_PASSWORD[] = "writingbot";
const int PIN_RX = 16, PIN_TX = 17;
const char JOB[] = "/job.txt";
const unsigned long ANSWER_LIMIT = 60000;

WebServer server(80);
File job, upload;
bool uploadOk = false;
uint32_t uploadLines = 0;

bool running = false, stopping = false, waiting = false, origin = false;
uint32_t lineNo = 0, total = 0;
unsigned long sentAt = 0, seenAt = 0, askedAt = 0, stopAt = 0;
bool seen = false;
String fromUno, message;

bool online() { return seen && millis() - seenAt < 4000; }

void sendLine(const String &s) {
  Serial2.print(s); Serial2.print('\n');
  waiting = true; sentAt = millis();
}

void endJob(const String &why) {
  running = false; message = why;
  if (job) job.close();
}

void askStop(const String &why) {
  endJob(why);
  Serial2.print('!');
  stopping = true; stopAt = millis();
}

void unoSays(const String &s) {
  if (s == "ok") { waiting = false; }
  else if (s.startsWith("error:")) {
    waiting = false;
    if (running) askStop("The UNO refused line " + String(lineNo) + ": " + s.substring(6));
    else message = s.substring(6);
  }
  else if (s == "stopped") { stopping = waiting = false; }
  else if (s == "ready") {
    if (running) endJob("The UNO restarted, drawing cancelled");
    waiting = stopping = origin = false;
  }
  else if (s.startsWith("<") && s.endsWith(">")) {
    int c = 0;
    for (unsigned i = 0; i < s.length(); i++)
      if (s[i] == ',' && ++c == 3) origin = s[i + 1] == '1';
    if (c != 4) return;
  }
  else return;
  seen = true; seenAt = millis();
}

void readUno() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') { fromUno.trim(); unoSays(fromUno); fromUno = ""; }
    else if (fromUno.length() < 80) fromUno += c;
  }
}

void feedJob() {
  if (stopping && millis() - stopAt > 5000) { stopping = waiting = false; message = "The UNO did not confirm the stop. Switch off the motor power"; }
  if (waiting && !stopping && millis() - sentAt > ANSWER_LIMIT) {
    waiting = false;
    if (running) askStop("The UNO stopped answering");
  }
  if (!running || waiting || stopping) return;
  while (job.available()) {
    String s = job.readStringUntil('\n'); s.trim(); lineNo++;
    if (s.length()) { sendLine(s); return; }
  }
  endJob("Finished");
}

void reply(int code, const char *text) { server.send(code, "text/plain", text); }

void handleStatus() {
  String m = message; m.replace("\\", " "); m.replace("\"", "'");
  String s = "{\"online\":" + String(online() ? "true" : "false") + ",\"running\":" + String(running || stopping ? "true" : "false") +
             ",\"origin\":" + String(origin ? "true" : "false") + ",\"line\":" + String(lineNo) + ",\"total\":" + String(total) +
             ",\"message\":\"" + m + "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

void handleCommand() {
  String c = server.arg("c"); c.trim();
  if (!c.length() || c.length() > 40) return reply(400, "Bad command");
  for (unsigned i = 0; i < c.length(); i++)
    if (!isalnum(c[i]) && !strchr(" .-", c[i])) return reply(400, "Bad command");
  if (!online()) return reply(503, "The UNO is not answering");
  if (running || stopping) return reply(409, "The bot is drawing. Press Stop first.");
  if (waiting) return reply(409, "Still doing the last command");
  message = "";
  sendLine(c);
  unsigned long t = millis();
  while (waiting && millis() - t < 1500) { readUno(); delay(1); }
  if (message.length()) { String m = message; message = ""; return reply(400, m.c_str()); }
  if (c == "G92" && !waiting) origin = true;
  if (c == "M18" && !waiting) origin = false;
  reply(200, "ok");
}

void handleUploadData() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    uploadOk = false; uploadLines = 0;
    if (running || stopping) return;
    upload = LittleFS.open(JOB, "w");
    uploadOk = (bool)upload;
  } else if (u.status == UPLOAD_FILE_WRITE && uploadOk) {
    if (upload.write(u.buf, u.currentSize) != u.currentSize) uploadOk = false;
    for (size_t i = 0; i < u.currentSize; i++) if (u.buf[i] == '\n') uploadLines++;
  } else if (u.status == UPLOAD_FILE_END) {
    if (upload) upload.close();
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (upload) upload.close();
    uploadOk = false;
  }
}

void handleUploadDone() {
  if (running || stopping) return reply(409, "The bot is drawing. Press Stop first.");
  if (!uploadOk || !uploadLines) { uploadOk = false; return reply(507, "The drawing did not fit on the ESP32. Use a smaller width."); }
  total = uploadLines;
  reply(200, "ok");
}

void handleStart() {
  if (running || stopping || waiting) return reply(409, "The bot is busy");
  if (!online()) return reply(503, "The UNO is not answering");
  if (!origin) return reply(409, "Set the corner first");
  if (!uploadOk) return reply(409, "Add an image first");
  job = LittleFS.open(JOB, "r");
  if (!job) return reply(500, "Could not open the drawing");
  lineNo = 0; message = ""; running = true;
  reply(200, "ok");
}

void handleStop() {
  askStop(running ? "Stopped" : "");
  reply(200, "ok");
}

void setup() {
  Serial.begin(115200);
  Serial2.setRxBufferSize(512);
  Serial2.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX);
  if (!LittleFS.begin(true)) Serial.println("Storage problem: drawings cannot be saved");
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NAME, WIFI_PASSWORD);
  Serial.print("Join WiFi "); Serial.print(WIFI_NAME);
  Serial.print(" and open http://"); Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", PAGE); });
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/cmd", HTTP_POST, handleCommand);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUploadData);
  server.on("/start", HTTP_POST, handleStart);
  server.on("/stop", HTTP_POST, handleStop);
  server.onNotFound([] { reply(404, "Not found"); });
  server.begin();
  Serial2.print('\n');
}

void loop() {
  readUno();
  feedJob();
  if (millis() - askedAt > 1000) { askedAt = millis(); Serial2.print('?'); }
  server.handleClient();
}
