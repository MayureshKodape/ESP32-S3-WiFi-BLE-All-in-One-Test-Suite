/*
 * ESP32-S3  WiFi + BLE  ALL-IN-ONE TEST SUITE  v13
 *
 * SETUP INSTRUCTIONS:
 *   1. FOLDER   : Keep ESP32_S3_TestSuite.ino + dashboard.h in the SAME folder
 *   2. PARTITION: Tools > Partition Scheme > "Huge APP (3MB No OTA / 1MB SPIFFS)"
 *   3. BOARD    : Tools > Board > ESP32S3 Dev Module
 *   4. SERIAL   : 115200 baud, No Line Ending
 *
 * LIBRARIES (Arduino Library Manager):
 *   - ArduinoJson  by Benoit Blanchon
 *   - PubSubClient by Nick O'Leary
 *
 * TWO-FILE STRUCTURE - WHY:
 *   The Arduino IDE preprocessor scans .ino files for C++ prototypes.
 *   It misreads JavaScript inside raw string literals as C++, causing:
 *     error: 'asyncfunction' does not name a type
 *   Putting HTML in dashboard.h bypasses this scan completely.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <esp_wifi.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include "dashboard.h"   // HTML lives here — avoids Arduino preprocessor JS parse bug

// ── USER CONFIG ────────────────────────────────────────────────────────────
#define AP_SSID         "ESP32-S3-TestSuite"
#define AP_PASS         "test12345"
#define BLE_DEVICE_NAME "ESP32-S3-Test"
#define SERVICE_UUID    "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_TX_UUID    "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_RX_UUID    "6e400002-b5a3-f393-e0a9-e50e24dcca9e"

String g_sta_ssid  = "";
String g_sta_pass  = "";
String g_mqtt_host = "broker.hivemq.com";
int    g_mqtt_port = 1883;
int    g_wifi_mode = 2;

#define RSSI_EXCELLENT  -50
#define RSSI_GOOD       -65
#define RSSI_FAIR       -75
#define RSSI_POOR       -85
#define RSSI_OOR        -95

// ── GLOBALS ────────────────────────────────────────────────────────────────
WebServer    server(80);
DNSServer    dnsServer;
WiFiClient   wifiTcpClient;
WiFiUDP      udp;
PubSubClient mqttClient(wifiTcpClient);

BLEServer*         pServer   = nullptr;
BLECharacteristic* pTxChar   = nullptr;
BLECharacteristic* pRxChar   = nullptr;
bool               bleConnected = false;
String             bleRxBuffer  = "";
bool               bleNewData   = false;

struct TestResult { char name[50]; char status[12]; char detail[180]; unsigned long tsMs; };
#define MAX_RESULTS 50
TestResult results[MAX_RESULTS];
int        resultCount = 0;

String liveLog = "";

int           wifi_rssi = 0, wifi_last_rssi = 0;
bool          wifi_oor  = false;
unsigned long wifi_last_ts = 0;
unsigned long ble_last_connected_ts = 0;
bool          ble_oor = false;

bool          wStress_run = false;
unsigned long wStress_start=0,wStress_sent=0,wStress_ok=0,wStress_err=0,wStress_nextTx=0;
bool          bStress_run = false;
unsigned long bStress_start=0,bStress_sent=0,bStress_err=0,bStress_nextTx=0;

bool   bFileActive  = false;
size_t bFileTotalSz = 0;
int    bFileTotalCh = 0, bFileRxCh = 0;
File   bFileOut;
String bFileRxPath  = "/ble_rx.bin";

bool   serialConfigMode = false;
int    serialConfigStep = 0;
String serialInput      = "";

// ── UTILITY ────────────────────────────────────────────────────────────────
// addLog NEVER calls Serial.print — monitorRSSI calls it every 2s,
// which would flood the monitor and swallow all keyboard input.
void addLog(const String& msg) {
  liveLog += "[" + String(millis()/1000) + "s] " + msg + "\n";
  if ((int)liveLog.length() > 14000)
    liveLog = liveLog.substring(liveLog.length() - 14000);
}

void upsertResult(const char* name, const char* status, const char* detail) {
  for (int i = 0; i < resultCount; i++) {
    if (strcmp(results[i].name, name) == 0) {
      strncpy(results[i].status, status, 11);
      strncpy(results[i].detail, detail, 179);
      results[i].tsMs = millis();
      addLog(String(name)+" ["+status+"] "+detail);
      return;
    }
  }
  if (resultCount < MAX_RESULTS) {
    strncpy(results[resultCount].name,   name,   49);
    strncpy(results[resultCount].status, status, 11);
    strncpy(results[resultCount].detail, detail, 179);
    results[resultCount].tsMs = millis();
    resultCount++;
    addLog(String(name)+" ["+status+"] "+detail);
  }
}

const char* rssiLabel(int r) {
  if (r >= RSSI_EXCELLENT) return "Excellent";
  if (r >= RSSI_GOOD)      return "Good";
  if (r >= RSSI_FAIR)      return "Fair";
  if (r >= RSSI_POOR)      return "Poor";
  if (r < RSSI_OOR)        return "Out-of-Range";
  return "Very Poor";
}
passpass100
// ── RSSI MONITOR ──────────────────────────────────────────────────────────
void monitorRSSI() {
  if (WiFi.status() == WL_CONNECTED) {
    int r = WiFi.RSSI(); wifi_rssi = r;
    if (r >= RSSI_OOR) {
      wifi_last_rssi=r; wifi_last_ts=millis();
      if (wifi_oor) { wifi_oor=false;
        char b[80]; snprintf(b,sizeof(b),"Back in range! RSSI:%ddBm (%s)",r,rssiLabel(r));
        upsertResult("WiFi Range","PASS",b); }
    } else if (!wifi_oor) { wifi_oor=true;
      char b[160]; snprintf(b,sizeof(b),"OUT OF RANGE! Last good:%ddBm (%s) at %lus",
        wifi_last_rssi,rssiLabel(wifi_last_rssi),wifi_last_ts/1000);
      upsertResult("WiFi Range","WARN",b); }
  } else { wifi_rssi=0; }
  if (bleConnected) { ble_last_connected_ts=millis(); ble_oor=false; }
  else if (ble_last_connected_ts>0 && !ble_oor) { ble_oor=true;
    char b[80]; snprintf(b,sizeof(b),"BLE out of range. Last seen at %lus",ble_last_connected_ts/1000);
    upsertResult("BLE Range","WARN",b); }
}

// ── WIFI STA ───────────────────────────────────────────────────────────────
void doSTAConnect() {
  if (g_sta_ssid.length()==0) {
    upsertResult("WiFi STA","FAIL","No SSID — use 'W' on Serial or Config tab.");
    Serial.println(F("[STA] FAIL: no SSID configured.")); return;
  }
  Serial.print("[STA] Connecting: "); Serial.println(g_sta_ssid);
  char msg[100]; snprintf(msg,sizeof(msg),"Connecting: %s",g_sta_ssid.c_str());
  upsertResult("WiFi STA","RUNNING",msg);
  WiFi.disconnect(false); delay(300);
  WiFi.begin(g_sta_ssid.c_str(),g_sta_pass.c_str());
  unsigned long t=millis();
  while (WiFi.status()!=WL_CONNECTED&&millis()-t<12000){delay(300);Serial.print(".");}
  Serial.println();
  char buf[160];
  if (WiFi.status()==WL_CONNECTED) {
    int r=WiFi.RSSI(); wifi_rssi=r; wifi_last_rssi=r; wifi_last_ts=millis();
    snprintf(buf,sizeof(buf),"Connected! IP:%s GW:%s RSSI:%ddBm (%s)",
      WiFi.localIP().toString().c_str(),WiFi.gatewayIP().toString().c_str(),r,rssiLabel(r));
    upsertResult("WiFi STA","PASS",buf); Serial.println("[STA] PASS: "+String(buf));
  } else {
    snprintf(buf,sizeof(buf),"FAILED '%s'. Check SSID/password.",g_sta_ssid.c_str());
    upsertResult("WiFi STA","FAIL",buf); Serial.println("[STA] FAIL: "+String(buf));
  }
}

// ── WIFI MODE ──────────────────────────────────────────────────────────────
void setWifiMode(int mode) {
  g_wifi_mode=mode;
  const char* n[]={"AP-Only","STA-Only","AP+STA"};
  Serial.println(String("[MODE] -> ")+n[mode]);
  WiFi.disconnect(false); WiFi.softAPdisconnect(false); delay(300);
  if (mode==0) {
    WiFi.mode(WIFI_AP); WiFi.softAP(AP_SSID,AP_PASS); delay(300);
    dnsServer.stop(); dnsServer.start(53,"*",WiFi.softAPIP());
    char b[80]; snprintf(b,sizeof(b),"AP-Only | IP:%s",WiFi.softAPIP().toString().c_str());
    upsertResult("WiFi Mode","INFO",b);
  } else if (mode==1) {
    if (g_sta_ssid.length()==0){upsertResult("WiFi Mode","FAIL","Set SSID first! Use 'W'.");g_wifi_mode=2;return;}
    WiFi.mode(WIFI_STA); WiFi.begin(g_sta_ssid.c_str(),g_sta_pass.c_str());
    unsigned long t=millis();
    while(WiFi.status()!=WL_CONNECTED&&millis()-t<12000){delay(300);Serial.print(".");}
    Serial.println();
    char b[120];
    if (WiFi.status()==WL_CONNECTED){snprintf(b,sizeof(b),"STA-Only | IP:%s RSSI:%ddBm",WiFi.localIP().toString().c_str(),WiFi.RSSI());upsertResult("WiFi Mode","PASS",b);}
    else{upsertResult("WiFi Mode","FAIL","STA-Only failed. Reverting AP+STA.");g_wifi_mode=2;WiFi.mode(WIFI_AP_STA);WiFi.softAP(AP_SSID,AP_PASS);delay(300);dnsServer.stop();dnsServer.start(53,"*",WiFi.softAPIP());}
  } else {
    WiFi.mode(WIFI_AP_STA); WiFi.softAP(AP_SSID,AP_PASS); delay(300);
    dnsServer.stop(); dnsServer.start(53,"*",WiFi.softAPIP());
    if(g_sta_ssid.length()>0){WiFi.begin(g_sta_ssid.c_str(),g_sta_pass.c_str());unsigned long t=millis();while(WiFi.status()!=WL_CONNECTED&&millis()-t<10000){delay(300);Serial.print(".");}Serial.println();}
    char b[140]; bool wok=(WiFi.status()==WL_CONNECTED);
    snprintf(b,sizeof(b),"AP+STA | AP:%s | STA:%s",WiFi.softAPIP().toString().c_str(),wok?WiFi.localIP().toString().c_str():"not connected");
    upsertResult("WiFi Mode","PASS",b);
  }
  Serial.println("[MODE] Done.");
}

// ── WIFI TESTS ─────────────────────────────────────────────────────────────
void testWifiAP(){char b[140];snprintf(b,sizeof(b),"SSID:%s Pass:%s IP:%s Clients:%d",AP_SSID,AP_PASS,WiFi.softAPIP().toString().c_str(),WiFi.softAPgetStationNum());upsertResult("WiFi AP Mode","PASS",b);Serial.println("[AP] "+String(b));}
void testWifiAPSTA(){bool ok=(WiFi.status()==WL_CONNECTED);char b[180];snprintf(b,sizeof(b),"AP IP:%s | STA:%s | Clients:%d",WiFi.softAPIP().toString().c_str(),ok?WiFi.localIP().toString().c_str():"not connected",WiFi.softAPgetStationNum());upsertResult("WiFi AP+STA",ok?"PASS":"WARN",b);Serial.println("[AP+STA] "+String(b));}
void testHTTP(){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("HTTP Test","FAIL","STA not connected.");return;}
  upsertResult("HTTP Test","RUNNING","Connecting httpbin.org:80...");
  WiFiClient c;unsigned long t0=millis();
  if(c.connect("httpbin.org",80,6000)){
    c.print("GET /get HTTP/1.1\r\nHost: httpbin.org\r\nConnection: close\r\n\r\n");
    String resp="";unsigned long t=millis();
    while((c.connected()||c.available())&&millis()-t<6000) while(c.available()) resp+=(char)c.read();
    c.stop();char b[80];
    if(resp.indexOf("200 OK")>=0){snprintf(b,sizeof(b),"HTTP 200 OK in %lums",millis()-t0);upsertResult("HTTP Test","PASS",b);Serial.println("[HTTP] PASS "+String(b));}
    else{upsertResult("HTTP Test","FAIL","No 200 OK");}
  }else upsertResult("HTTP Test","FAIL","TCP connect failed");
}
void testTCP(){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("TCP Test","FAIL","STA not connected.");return;}
  WiFiClient c;unsigned long t0=millis();
  if(c.connect("example.com",80,5000)){
    c.print("GET / HTTP/1.0\r\nHost: example.com\r\n\r\n");
    unsigned long t=millis();while(!c.available()&&millis()-t<4000);
    String line=c.readStringUntil('\n');c.stop();
    char b[100];snprintf(b,sizeof(b),"TCP OK %lums | %.40s",millis()-t0,line.c_str());
    upsertResult("TCP Test","PASS",b);Serial.println("[TCP] "+String(b));
  }else upsertResult("TCP Test","FAIL","TCP connect failed");
}
void testUDP(){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("UDP Test","FAIL","STA not connected.");return;}
  udp.begin(2390);uint8_t buf[48]={0};buf[0]=0b11100011;buf[1]=0;buf[2]=6;buf[3]=0xEC;buf[12]=49;buf[13]=0x4E;buf[14]=49;buf[15]=52;
  udp.beginPacket("pool.ntp.org",123);udp.write(buf,48);udp.endPacket();
  delay(1600);int sz=udp.parsePacket();udp.stop();
  if(sz>=48){upsertResult("UDP Test","PASS","NTP reply 48B OK");Serial.println(F("[UDP] PASS"));}
  else upsertResult("UDP Test","WARN","UDP sent, no reply");
}
void testMQTT(){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("MQTT Test","FAIL","STA not connected.");return;}
  char msg[80];snprintf(msg,sizeof(msg),"Connecting %s:%d...",g_mqtt_host.c_str(),g_mqtt_port);
  upsertResult("MQTT Test","RUNNING",msg);
  mqttClient.setServer(g_mqtt_host.c_str(),g_mqtt_port);
  mqttClient.setCallback([](char* topic,byte* payload,unsigned int len){
    String m="";for(unsigned int i=0;i<len;i++) m+=(char)payload[i];
    char b[120];snprintf(b,sizeof(b),"SUB on %s: %.50s",topic,m.c_str());
    upsertResult("MQTT Subscribe","PASS",b);
    Serial.println("┌─[MQTT RX]────────────");Serial.println("│ Topic: "+String(topic));Serial.println("│ Data : "+m);Serial.println("└──────────────────────");
  });
  String cid="ESP32S3-"+String((uint32_t)ESP.getEfuseMac(),HEX);
  unsigned long t0=millis();
  if(mqttClient.connect(cid.c_str())){
    char b[100];snprintf(b,sizeof(b),"Connected to %s in %lums",g_mqtt_host.c_str(),millis()-t0);
    upsertResult("MQTT Connect","PASS",b);
    mqttClient.subscribe("esp32s3/test/sub");
    String payload="{\"device\":\"ESP32-S3\",\"uptime\":"+String(millis()/1000)+"}";
    if(mqttClient.publish("esp32s3/test/pub",payload.c_str())){
      upsertResult("MQTT Publish","PASS","Published to esp32s3/test/pub");
      Serial.println("┌─[MQTT TX]────────────");Serial.println("│ Topic: esp32s3/test/pub");Serial.println("│ Data : "+payload);Serial.println("└──────────────────────");
    }
    for(int i=0;i<30;i++){mqttClient.loop();delay(50);}
  }else{char b[80];snprintf(b,sizeof(b),"FAILED (state=%d)",mqttClient.state());upsertResult("MQTT Test","FAIL",b);Serial.println("[MQTT] FAIL "+String(b));}
}
void testFileTransfer(){
  if(LittleFS.exists("/testfile.txt")) LittleFS.remove("/testfile.txt");
  File f=LittleFS.open("/testfile.txt","w");
  if(!f){upsertResult("File Transfer","FAIL","LittleFS open failed — check partition scheme");Serial.println(F("[FILE] FAIL: Tools > Partition Scheme > Huge APP (3MB)"));return;}
  for(int i=0;i<300;i++) f.println("LINE"+String(i)+":ESP32-S3-ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
  f.close();
  File r=LittleFS.open("/testfile.txt","r");size_t sz=r.size();r.close();
  size_t tot=LittleFS.totalBytes(),used=LittleFS.usedBytes();
  char buf[140];snprintf(buf,sizeof(buf),"Created %dB | LittleFS:%uKB/%uKB | GET /download",(int)sz,(unsigned)(used/1024),(unsigned)(tot/1024));
  upsertResult("File Transfer","PASS",buf);Serial.println("[FILE] "+String(buf));
}
void testWifiRange(){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("WiFi Range","FAIL","STA not connected.");return;}
  int r=WiFi.RSSI();wifi_rssi=r;char b[120];
  if(r>=RSSI_OOR){wifi_last_rssi=r;wifi_last_ts=millis();wifi_oor=false;snprintf(b,sizeof(b),"RSSI:%ddBm|Quality:%s|In Range",r,rssiLabel(r));upsertResult("WiFi Range","PASS",b);}
  else{snprintf(b,sizeof(b),"OUT OF RANGE! RSSI:%d|Last good:%d at %lus",r,wifi_last_rssi,wifi_last_ts/1000);upsertResult("WiFi Range","WARN",b);}
  Serial.println("[RANGE] "+String(b));
}
void testReconnect(){
  if(g_sta_ssid.length()==0){upsertResult("WiFi Reconnect","FAIL","No SSID.");return;}
  upsertResult("WiFi Reconnect","RUNNING","Reconnecting...");
  WiFi.disconnect(false);delay(500);WiFi.begin(g_sta_ssid.c_str(),g_sta_pass.c_str());
  unsigned long t=millis();while(WiFi.status()!=WL_CONNECTED&&millis()-t<12000) delay(300);
  if(WiFi.status()==WL_CONNECTED){int r=WiFi.RSSI();wifi_rssi=r;char b[100];snprintf(b,sizeof(b),"Reconnected! IP:%s RSSI:%ddBm",WiFi.localIP().toString().c_str(),r);upsertResult("WiFi Reconnect","PASS",b);Serial.println("[RECON] "+String(b));}
  else{upsertResult("WiFi Reconnect","FAIL","Could not reconnect in 12s");Serial.println(F("[RECON] FAIL"));}
}
void testMultiDevice(){char b[80];snprintf(b,sizeof(b),"AP clients:%d|AP IP:%s",WiFi.softAPgetStationNum(),WiFi.softAPIP().toString().c_str());upsertResult("Multi-Device AP","INFO",b);Serial.println("[MULTI] "+String(b));}
void testOTA(){upsertResult("OTA Update","INFO","POST /ota-update (raw .bin) | POST /ota/url?url=http://...");Serial.println(F("[OTA] Use /ota-update (file upload) or /ota/url (URL)"));}
void testPing(){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("Ping/IP","FAIL","STA not connected");return;}
  char b[160];snprintf(b,sizeof(b),"IP:%s GW:%s DNS:%s RSSI:%ddBm",WiFi.localIP().toString().c_str(),WiFi.gatewayIP().toString().c_str(),WiFi.dnsIP().toString().c_str(),WiFi.RSSI());
  upsertResult("Ping / IP","PASS",b);Serial.println("[PING] "+String(b));
}
void testPower(){
  char b[140];snprintf(b,sizeof(b),"FreeHeap:%luB MinHeap:%luB Temp:%.1fC FS:%uKB/%uKB",ESP.getFreeHeap(),ESP.getMinFreeHeap(),(float)temperatureRead(),(unsigned)(LittleFS.usedBytes()/1024),(unsigned)(LittleFS.totalBytes()/1024));
  upsertResult("Power/Health","INFO",b);Serial.println("[HEALTH] "+String(b));
}

// ── URL DOWNLOAD → LittleFS ────────────────────────────────────────────────
void downloadFileFromURL(const String& url,const String& saveName){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("URL Download","FAIL","WiFi not connected");return;}
  size_t freeB=LittleFS.totalBytes()-LittleFS.usedBytes();
  if(freeB<8192){upsertResult("URL Download","FAIL","LittleFS almost full");return;}
  char msg[120];snprintf(msg,sizeof(msg),"Fetching: %.80s",url.c_str());upsertResult("URL Download","RUNNING",msg);
  HTTPClient http;http.begin(url);http.setTimeout(15000);int code=http.GET();
  if(code!=200){snprintf(msg,sizeof(msg),"HTTP error: %d",code);upsertResult("URL Download","FAIL",msg);http.end();return;}
  String fp="/"+saveName;if(LittleFS.exists(fp)) LittleFS.remove(fp);
  File f=LittleFS.open(fp,"w");if(!f){upsertResult("URL Download","FAIL","Cannot open file");http.end();return;}
  WiFiClient* s=http.getStreamPtr();uint8_t cb[512];int tw=0;unsigned long t0=millis();
  while(http.connected()||s->available()){int av=s->available();if(av>0){int tr=min(av,(int)sizeof(cb));int br=s->readBytes(cb,tr);f.write(cb,br);tw+=br;}if(millis()-t0>10000&&tw==0){upsertResult("URL Download","FAIL","Timeout");f.close();http.end();return;}delay(1);}
  f.close();http.end();
  snprintf(msg,sizeof(msg),"Saved %s %dB in %lums",saveName.c_str(),tw,millis()-t0);upsertResult("URL Download","PASS",msg);
}

// ── OTA FROM URL ───────────────────────────────────────────────────────────
void otaFromURL(const String& url){
  if(WiFi.status()!=WL_CONNECTED){upsertResult("OTA URL","FAIL","WiFi not connected");return;}
  char msg[120];snprintf(msg,sizeof(msg),"OTA: %.80s",url.c_str());upsertResult("OTA URL","RUNNING",msg);
  WiFiClient client;
  httpUpdate.onProgress([](int cur,int total){static int lp=-1;if(total>0){int p=(cur*100)/total;if(p/10!=lp/10){lp=p;char b[50];snprintf(b,sizeof(b),"OTA %d%% (%d/%dB)",p,cur,total);addLog(b);}}});
  t_httpUpdate_return ret=httpUpdate.update(client,url);
  switch(ret){
    case HTTP_UPDATE_FAILED:snprintf(msg,sizeof(msg),"OTA FAILED: %s",httpUpdate.getLastErrorString().c_str());upsertResult("OTA URL","FAIL",msg);break;
    case HTTP_UPDATE_NO_UPDATES:upsertResult("OTA URL","INFO","No update available");break;
    case HTTP_UPDATE_OK:upsertResult("OTA URL","PASS","OTA OK — rebooting!");delay(500);ESP.restart();break;
  }
}

// ── BLE TESTS ──────────────────────────────────────────────────────────────
void testBLEAdv(){
  BLEAdvertising* adv=BLEDevice::getAdvertising();adv->addServiceUUID(SERVICE_UUID);adv->setScanResponse(true);adv->setMinPreferred(0x06);adv->setMaxPreferred(0x12);BLEDevice::startAdvertising();
  char b[100];snprintf(b,sizeof(b),"Advertising as '%s' | Open nRF Connect",BLE_DEVICE_NAME);
  upsertResult("BLE Advertising","PASS",b);Serial.println("[BLE ADV] "+String(b));
}
void testBLESendMsg(const String& msg){
  if(!bleConnected){upsertResult("BLE Send MSG","FAIL","No BLE client — connect with nRF Connect");Serial.println(F("[BLE TX] FAIL: no client"));return;}
  String m=msg.isEmpty()?"Hello from ESP32-S3!":msg;
  pTxChar->setValue(m.c_str());pTxChar->notify();
  char b[100];snprintf(b,sizeof(b),"Sent %dB: %.60s",(int)m.length(),m.c_str());
  upsertResult("BLE Send MSG","PASS",b);
  Serial.println("┌─[BLE TX]────────────");Serial.println("│ Len : "+String(m.length())+"B");Serial.println("│ Data: "+m);Serial.println("└──────────────────────");
}
void testBLELongMsg(){
  if(!bleConnected){upsertResult("BLE Long MSG","FAIL","No BLE client");return;}
  String pl="";for(int i=0;i<10;i++) pl+="CHK"+String(i)+":ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789|";
  int csz=200,tot=(pl.length()+csz-1)/csz;
  Serial.println("[BLE LONG] "+String(pl.length())+"B in "+String(tot)+" chunks");
  for(int i=0;i<tot;i++){String c=pl.substring(i*csz,min((int)pl.length(),(i+1)*csz));pTxChar->setValue(c.c_str());pTxChar->notify();delay(20);}
  char b[80];snprintf(b,sizeof(b),"Sent %dB in %d chunks",(int)pl.length(),tot);upsertResult("BLE Long MSG","PASS",b);Serial.println("[BLE LONG] Done");
}
void testBLEEdgeCases(){
  if(!bleConnected){upsertResult("BLE Edge Cases","FAIL","No BLE client");return;}
  pTxChar->setValue("");pTxChar->notify();delay(60);
  String sp="!@#$%^&*()<>?~-=[]\\;',./EDGE";pTxChar->setValue(sp.c_str());pTxChar->notify();delay(60);
  for(int i=0;i<10;i++){String m="BURST:"+String(i);pTxChar->setValue(m.c_str());pTxChar->notify();}
  upsertResult("BLE Edge Cases","PASS","Empty+Special+10-burst sent");Serial.println(F("[BLE EDGE] Done"));
}
void testBLEFile(){
  if(!bleConnected){upsertResult("BLE File TX","FAIL","No BLE client");return;}
  String data="";bool fromFS=false;
  if(LittleFS.exists("/testfile.txt")){File f=LittleFS.open("/testfile.txt","r");if(f){data=f.readString();f.close();fromFS=true;}}
  if(data.isEmpty()){for(int i=0;i<50;i++) data+="L"+String(i)+":ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789\n";}
  if((int)data.length()>20000) data=data.substring(0,20000);
  int csz=200,tot=(data.length()+csz-1)/csz;
  String hdr="FILE:SIZE="+String(data.length())+":CHUNKS="+String(tot)+":NAME="+(fromFS?"testfile.txt":"testdata.txt");
  pTxChar->setValue(hdr.c_str());pTxChar->notify();delay(120);
  Serial.println("[BLE FILE TX] "+String(tot)+" chunks src:"+(fromFS?"LittleFS":"generated"));
  for(int i=0;i<tot;i++){String c=data.substring(i*csz,min((int)data.length(),(i+1)*csz));pTxChar->setValue(c.c_str());pTxChar->notify();delay(20);if(i%50==0) Serial.println("  chunk "+String(i)+"/"+String(tot));}
  pTxChar->setValue("FILE:END");pTxChar->notify();
  char buf[120];snprintf(buf,sizeof(buf),"Sent %dB in %d chunks|%s|FILE:END",(int)data.length(),tot,fromFS?"LittleFS":"generated");
  upsertResult("BLE File TX","PASS",buf);Serial.println("[BLE FILE TX] Done: "+String(buf));
}
void testBLERange(){
  char b[140];
  if(bleConnected) snprintf(b,sizeof(b),"Client connected. Walk away to test range.");
  else if(ble_last_connected_ts>0) snprintf(b,sizeof(b),"Gone. Last seen %lus ago. OOR:%s",(millis()-ble_last_connected_ts)/1000,ble_oor?"YES":"NO");
  else snprintf(b,sizeof(b),"No client has connected yet.");
  upsertResult("BLE Range",bleConnected?"PASS":(ble_oor?"WARN":"INFO"),b);Serial.println("[BLE RANGE] "+String(b));
}
void testBLESecurity(){upsertResult("BLE Security","INFO","No pairing/bonding (open). Add BLESecurity for production.");Serial.println(F("[BLE SEC] Open mode"));}
void testBLEPerf(){
  if(!bleConnected){upsertResult("BLE Perf","FAIL","No BLE client");return;}
  unsigned long t0=millis();int N=50;
  for(int i=0;i<N;i++){String m="PERF:"+String(i)+":"+String(millis());pTxChar->setValue(m.c_str());pTxChar->notify();delayMicroseconds(600);}
  unsigned long el=millis()-t0;float bps=(N*20.0f*1000.0f)/el;
  char b[100];snprintf(b,sizeof(b),"%d pkts|%lums|~%.0fB/s|~%.1fms/pkt",N,el,bps,(float)el/N);
  upsertResult("BLE Perf","PASS",b);Serial.println("[BLE PERF] "+String(b));
}
void testBLEReconnect(){upsertResult("BLE Reconnect","INFO","Turn phone BT off+on — ESP32 re-advertises.");Serial.println(F("[BLE RECON] Re-advertises on disconnect"));}
void testCombined(){
  upsertResult("WiFi+BLE Combined","RUNNING","Testing both simultaneously...");
  bool wOK=(WiFi.status()==WL_CONNECTED),bOK=(pServer!=nullptr),httpOK=false;
  if(wOK){if(bleConnected){pTxChar->setValue("WiFi+BLE:OK");pTxChar->notify();}
    WiFiClient c;if(c.connect("httpbin.org",80,4000)){c.print("GET /get HTTP/1.1\r\nHost: httpbin.org\r\nConnection: close\r\n\r\n");unsigned long t=millis();String resp="";while((c.connected()||c.available())&&millis()-t<4000) while(c.available()) resp+=(char)c.read();c.stop();httpOK=resp.indexOf("200 OK")>=0;}}
  char b[180];snprintf(b,sizeof(b),"WiFi STA:%s|AP:OK|BLE init:%s|BLE client:%s|HTTP+BLE:%s",wOK?"OK":"FAIL",bOK?"OK":"FAIL",bleConnected?"YES":"NO",httpOK?"OK":(wOK?"FAIL":"N/A"));
  upsertResult("WiFi+BLE Combined",(wOK&&bOK)?"PASS":"WARN",b);Serial.println("[COMBINED] "+String(b));
}
void startWifiStress(){if(WiFi.status()!=WL_CONNECTED){upsertResult("WiFi Stress","FAIL","STA not connected");return;}wStress_run=true;wStress_start=millis();wStress_sent=wStress_ok=wStress_err=0;upsertResult("WiFi Stress","RUNNING","Started");Serial.println(F("[STRESS] WiFi started"));}
void stopWifiStress(){wStress_run=false;char b[120];snprintf(b,sizeof(b),"Stopped %lus|Sent:%lu OK:%lu Err:%lu",(millis()-wStress_start)/1000,wStress_sent,wStress_ok,wStress_err);upsertResult("WiFi Stress","INFO",b);Serial.println("[STRESS] WiFi stopped: "+String(b));}
void startBLEStress(){if(!bleConnected){upsertResult("BLE Stress","FAIL","No BLE client");return;}bStress_run=true;bStress_start=millis();bStress_sent=bStress_err=0;upsertResult("BLE Stress","RUNNING","Started");Serial.println(F("[STRESS] BLE started"));}
void stopBLEStress(){bStress_run=false;char b[100];snprintf(b,sizeof(b),"Stopped %lus|Sent:%lu Err:%lu",(millis()-bStress_start)/1000,bStress_sent,bStress_err);upsertResult("BLE Stress","INFO",b);Serial.println("[STRESS] BLE stopped: "+String(b));}
void runWifiStress(){
  if(!wStress_run||millis()<wStress_nextTx) return;wStress_nextTx=millis()+200;
  WiFiClient c;if(c.connect("example.com",80,2000)){c.print("GET / HTTP/1.0\r\nHost: example.com\r\n\r\n");delay(150);bool ok=c.available()>0;c.stop();wStress_sent++;ok?wStress_ok++:wStress_err++;}else{wStress_sent++;wStress_err++;}
  if(wStress_sent%100==0){char b[120];snprintf(b,sizeof(b),"Running %lus|Sent:%lu OK:%lu Err:%lu|RSSI:%d",(millis()-wStress_start)/1000,wStress_sent,wStress_ok,wStress_err,wifi_rssi);upsertResult("WiFi Stress","RUNNING",b);}
}
void runBLEStress(){
  if(!bStress_run||!bleConnected||millis()<bStress_nextTx) return;bStress_nextTx=millis()+25;
  String m="BS:"+String(bStress_sent);pTxChar->setValue(m.c_str());pTxChar->notify();bStress_sent++;
  if(bStress_sent%500==0){char b[80];snprintf(b,sizeof(b),"Running %lus|Sent:%lu",(millis()-bStress_start)/1000,bStress_sent);upsertResult("BLE Stress","RUNNING",b);}
}

// ── BLE CALLBACKS ──────────────────────────────────────────────────────────
class MyServerCB: public BLEServerCallbacks {
  void onConnect(BLEServer*) override {
    bleConnected=true;ble_last_connected_ts=millis();ble_oor=false;
    upsertResult("BLE Connection","PASS","Client connected");BLEDevice::stopAdvertising();
    Serial.println(F("\n[BLE] Client CONNECTED"));
  }
  void onDisconnect(BLEServer*) override {
    bleConnected=false;upsertResult("BLE Disconnect","INFO","Disconnected — re-advertising");
    BLEDevice::startAdvertising();Serial.println(F("[BLE] Client DISCONNECTED — re-advertising"));
  }
};

class MyRxCB: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pC) override {
    String val=String(pC->getValue().c_str());bleRxBuffer=val;bleNewData=true;
    Serial.println("┌─[BLE RX]────────────");Serial.println("│ Len : "+String(val.length())+"B");Serial.println("│ Data: "+val.substring(0,60));Serial.println("└──────────────────────");
    if(val.startsWith("FILE:SIZE=")){
      int si=val.indexOf("SIZE=")+5,ci=val.indexOf(":CHUNKS="),ni=val.indexOf(":NAME=");
      bFileTotalSz=val.substring(si,ci).toInt();
      bFileTotalCh=val.substring(ci+8,ni>0?ni:val.length()).toInt();
      bFileRxPath=ni>0?"/"+val.substring(ni+6):"/ble_rx.bin";
      bFileRxCh=0;bFileActive=true;
      if(LittleFS.exists(bFileRxPath)) LittleFS.remove(bFileRxPath);
      bFileOut=LittleFS.open(bFileRxPath,"w");
      char msg[120];snprintf(msg,sizeof(msg),"Receiving %s %dB in %d chunks",bFileRxPath.c_str(),(int)bFileTotalSz,bFileTotalCh);
      upsertResult("BLE File RX","RUNNING",msg);Serial.println("[BLE FILE] Start: "+String(msg));
    } else if(bFileActive&&val=="FILE:END"){
      size_t written=0;if(bFileOut){written=bFileOut.size();bFileOut.close();}
      bool ok=(written>0&&abs((int)written-(int)bFileTotalSz)<=10);
      char buf[120];snprintf(buf,sizeof(buf),"Saved %dB to %s — %s",(int)written,bFileRxPath.c_str(),ok?"INTACT":"SIZE MISMATCH");
      upsertResult("BLE File RX",ok?"PASS":"WARN",buf);bFileActive=false;Serial.println("[BLE FILE] Done: "+String(buf));
    } else if(bFileActive){
      if(bFileOut) bFileOut.print(val);bFileRxCh++;
      if(bFileRxCh%50==0) Serial.println("[BLE FILE] chunk "+String(bFileRxCh)+"/"+String(bFileTotalCh));
    }
    String ack="ACK:"+val.substring(0,16);pTxChar->setValue(ack.c_str());pTxChar->notify();
  }
};

// ── STATUS JSON ────────────────────────────────────────────────────────────
void handleStatus(){
  if(WiFi.status()==WL_CONNECTED){wifi_rssi=WiFi.RSSI();if(wifi_rssi>=RSSI_OOR){wifi_last_rssi=wifi_rssi;wifi_last_ts=millis();}}
  DynamicJsonDocument doc(14000);
  JsonObject w=doc.createNestedObject("wifi");
  w["sta"]=(WiFi.status()==WL_CONNECTED);w["sta_ip"]=WiFi.localIP().toString();w["sta_ssid"]=g_sta_ssid;
  w["sta_rssi"]=wifi_rssi;w["sta_rssi_q"]=rssiLabel(wifi_rssi);w["sta_oor"]=wifi_oor;
  w["sta_last_r"]=wifi_last_rssi;w["sta_last_ts"]=wifi_last_ts/1000;
  w["ap_ip"]=WiFi.softAPIP().toString();w["ap_clients"]=WiFi.softAPgetStationNum();w["mode"]=g_wifi_mode;
  JsonObject b=doc.createNestedObject("ble");
  b["connected"]=bleConnected;b["advertising"]=!bleConnected;b["oor"]=ble_oor;b["last_ts"]=ble_last_connected_ts/1000;
  JsonObject ws=doc.createNestedObject("ws");ws["run"]=wStress_run;ws["sent"]=wStress_sent;ws["ok"]=wStress_ok;ws["err"]=wStress_err;ws["dur"]=wStress_run?(millis()-wStress_start)/1000:0;
  JsonObject bs=doc.createNestedObject("bs");bs["run"]=bStress_run;bs["sent"]=bStress_sent;bs["err"]=bStress_err;bs["dur"]=bStress_run?(millis()-bStress_start)/1000:0;
  doc["uptime"]=millis()/1000;doc["heap"]=ESP.getFreeHeap();doc["min_heap"]=ESP.getMinFreeHeap();doc["chip_temp"]=(float)temperatureRead();
  doc["fs_used"]=LittleFS.usedBytes();doc["fs_total"]=LittleFS.totalBytes();
  JsonArray arr=doc.createNestedArray("tests");
  for(int i=0;i<resultCount;i++){JsonObject o=arr.createNestedObject();o["name"]=results[i].name;o["status"]=results[i].status;o["detail"]=results[i].detail;o["ts"]=results[i].tsMs/1000;}
  String out;serializeJson(doc,out);server.sendHeader("Access-Control-Allow-Origin","*");server.send(200,"application/json",out);
}

// ── WEB SERVER ─────────────────────────────────────────────────────────────
void setupWebServer(){
  server.on("/",HTTP_GET,[](){ server.send_P(200,"text/html",DASHBOARD); });
  auto redir=[](){ server.sendHeader("Location","http://192.168.4.1/",true);server.send(302,"text/plain",""); };
  server.on("/hotspot-detect.html",HTTP_GET,redir);server.on("/library/test/success.html",HTTP_GET,redir);
  server.on("/generate_204",HTTP_GET,redir);server.on("/gen_204",HTTP_GET,redir);
  server.on("/connecttest.txt",HTTP_GET,redir);server.on("/ncsi.txt",HTTP_GET,redir);server.on("/success.txt",HTTP_GET,redir);
  server.on("/status",HTTP_GET,handleStatus);
  server.on("/logs",HTTP_GET,[](){ server.sendHeader("Access-Control-Allow-Origin","*");server.send(200,"text/plain",liveLog); });
  server.on("/clearresults",HTTP_POST,[](){ resultCount=0;liveLog="";server.send(200,"text/plain","Cleared"); });
  server.on("/test/wifi/sta",HTTP_POST,[](){ doSTAConnect();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/ap",HTTP_POST,[](){ testWifiAP();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/apsta",HTTP_POST,[](){ testWifiAPSTA();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/http",HTTP_POST,[](){ testHTTP();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/tcp",HTTP_POST,[](){ testTCP();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/udp",HTTP_POST,[](){ testUDP();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/mqtt",HTTP_POST,[](){ testMQTT();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/file",HTTP_POST,[](){ testFileTransfer();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/range",HTTP_POST,[](){ testWifiRange();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/reconnect",HTTP_POST,[](){ testReconnect();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/ping",HTTP_POST,[](){ testPing();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/multidevice",HTTP_POST,[](){ testMultiDevice();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/ota",HTTP_POST,[](){ testOTA();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/stress/start",HTTP_POST,[](){ startWifiStress();server.send(200,"text/plain","OK"); });
  server.on("/test/wifi/stress/stop",HTTP_POST,[](){ stopWifiStress();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/adv",HTTP_POST,[](){ testBLEAdv();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/msg",HTTP_POST,[](){ testBLESendMsg("");server.send(200,"text/plain","OK"); });
  server.on("/test/ble/sendmsg",HTTP_POST,[](){String m="";if(server.hasArg("msg"))m=server.arg("msg");else if(server.hasArg("plain"))m=server.arg("plain");if(m.isEmpty())m="Hello!";testBLESendMsg(m);server.send(200,"text/plain","OK");});
  server.on("/test/ble/sendmsg",HTTP_GET,[](){testBLESendMsg(server.hasArg("msg")?server.arg("msg"):"Hello!");server.send(200,"text/plain","OK");});
  server.on("/test/ble/longmsg",HTTP_POST,[](){ testBLELongMsg();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/edge",HTTP_POST,[](){ testBLEEdgeCases();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/file",HTTP_POST,[](){ testBLEFile();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/range",HTTP_POST,[](){ testBLERange();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/reconnect",HTTP_POST,[](){ testBLEReconnect();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/security",HTTP_POST,[](){ testBLESecurity();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/perf",HTTP_POST,[](){ testBLEPerf();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/stress/start",HTTP_POST,[](){ startBLEStress();server.send(200,"text/plain","OK"); });
  server.on("/test/ble/stress/stop",HTTP_POST,[](){ stopBLEStress();server.send(200,"text/plain","OK"); });
  server.on("/test/combined",HTTP_POST,[](){ testCombined();server.send(200,"text/plain","OK"); });
  server.on("/test/power",HTTP_POST,[](){ testPower();server.send(200,"text/plain","OK"); });
  server.on("/wifi/mode/ap",HTTP_POST,[](){ setWifiMode(0);server.send(200,"text/plain","AP-Only"); });
  server.on("/wifi/mode/sta",HTTP_POST,[](){ setWifiMode(1);server.send(200,"text/plain","STA-Only"); });
  server.on("/wifi/mode/apsta",HTTP_POST,[](){ setWifiMode(2);server.send(200,"text/plain","AP+STA"); });
  server.on("/config/wifi",HTTP_POST,[](){
    String ssid=server.hasArg("ssid")?server.arg("ssid"):"",pass=server.hasArg("pass")?server.arg("pass"):"";
    if(ssid.length()==0){server.send(400,"text/plain","ERROR: SSID is empty!");return;}
    g_sta_ssid=ssid;g_sta_pass=pass;server.send(200,"text/plain","Saved! SSID="+g_sta_ssid+" — connecting...");delay(100);doSTAConnect();
  });
  server.on("/config/mqtt",HTTP_POST,[](){
    if(server.hasArg("host")) g_mqtt_host=server.arg("host");
    if(server.hasArg("port")) g_mqtt_port=server.arg("port").toInt();
    server.send(200,"text/plain","MQTT saved: "+g_mqtt_host+":"+String(g_mqtt_port));
  });
  server.on("/download",HTTP_GET,[](){
    File f=LittleFS.open("/testfile.txt","r");if(!f){server.send(404,"text/plain","No file — run File Transfer first");return;}
    server.sendHeader("Content-Length",String(f.size()));server.sendHeader("Content-Disposition","attachment; filename=esp32_test.txt");server.streamFile(f,"application/octet-stream");f.close();
  });
  server.on("/download/ble",HTTP_GET,[](){
    File f=LittleFS.open(bFileRxPath,"r");if(!f){server.send(404,"text/plain","No BLE file — send a file via BLE first");return;}
    server.sendHeader("Content-Length",String(f.size()));server.sendHeader("Content-Disposition","attachment; filename=ble_received.bin");server.streamFile(f,"application/octet-stream");f.close();
  });
  server.on("/download/any",HTTP_GET,[](){
    if(!server.hasArg("name")){server.send(400,"text/plain","Missing ?name=");return;}
    String fn="/"+server.arg("name");File f=LittleFS.open(fn,"r");if(!f){server.send(404,"text/plain","File not found: "+fn);return;}
    server.sendHeader("Content-Length",String(f.size()));server.sendHeader("Content-Disposition","attachment; filename="+server.arg("name"));server.streamFile(f,"application/octet-stream");f.close();
  });
  server.on("/fsinfo",HTTP_GET,[](){
    size_t total=LittleFS.totalBytes(),used=LittleFS.usedBytes();char buf[160];
    snprintf(buf,sizeof(buf),"LittleFS: %uKB total | %uKB used | %uKB free",(unsigned)(total/1024),(unsigned)(used/1024),(unsigned)((total-used)/1024));
    server.send(200,"text/plain",buf);
  });
  server.on("/files",HTTP_GET,[](){
    String json="[";File root=LittleFS.open("/");File f=root.openNextFile();bool first=true;
    while(f){if(!first) json+=",";json+="{\"name\":\""+String(f.name())+"\",\"size\":"+String(f.size())+"}";first=false;f=root.openNextFile();}
    json+="]";server.sendHeader("Access-Control-Allow-Origin","*");server.send(200,"application/json",json);
  });
  server.on("/delete",HTTP_POST,[](){
    if(!server.hasArg("name")){server.send(400,"text/plain","Missing ?name=");return;}
    String fn="/"+server.arg("name");
    if(LittleFS.exists(fn)){LittleFS.remove(fn);server.send(200,"text/plain","Deleted: "+fn);}
    else server.send(404,"text/plain","Not found: "+fn);
  });
  server.on("/download/url",HTTP_POST,[](){
    String url=server.hasArg("url")?server.arg("url"):"",name=server.hasArg("name")?server.arg("name"):"downloaded.bin";
    if(url.isEmpty()){server.send(400,"text/plain","Missing url=");return;}
    server.send(200,"text/plain","Download started — check Results tab");downloadFileFromURL(url,name);
  });
  server.on("/ota/url",HTTP_POST,[](){
    String url=server.hasArg("url")?server.arg("url"):"";
    if(url.isEmpty()){server.send(400,"text/plain","Missing url=");return;}
    server.send(200,"text/plain","OTA started — board reboots when done");delay(200);otaFromURL(url);
  });
  server.on("/upload",HTTP_POST,
    [](){server.sendHeader("Access-Control-Allow-Origin","*");server.send(200,"text/plain","Upload complete — file saved to LittleFS");},
    [](){
      HTTPUpload& u=server.upload();static File uf;
      if(u.status==UPLOAD_FILE_START){
        String fn="/"+u.filename;int sl=fn.lastIndexOf('/');if(sl>0) fn="/"+fn.substring(sl+1);
        size_t freeB=LittleFS.totalBytes()-LittleFS.usedBytes();
        if(freeB<4096){upsertResult("File Upload","FAIL","LittleFS full");return;}
        if(LittleFS.exists(fn)) LittleFS.remove(fn);uf=LittleFS.open(fn,"w");
        Serial.println("┌─[UPLOAD]────────────");Serial.println("│ File: "+fn+" (free:"+String(freeB/1024)+"KB)");
      } else if(u.status==UPLOAD_FILE_WRITE){if(uf) uf.write(u.buf,u.currentSize);}
      else if(u.status==UPLOAD_FILE_END){
        if(uf) uf.close();char buf[80];snprintf(buf,sizeof(buf),"Saved: %s (%dB)",u.filename.c_str(),(int)u.totalSize);
        upsertResult("File Upload","PASS",buf);Serial.println("│ Done: "+String(u.totalSize)+"B ✓");Serial.println("└──────────────────────");
      } else if(u.status==UPLOAD_FILE_ABORTED){if(uf) uf.close();Serial.println("│ ABORTED ✗\n└──────────────────────");}
    }
  );
  server.on("/ota-update",HTTP_POST,
    [](){server.sendHeader("Connection","close");server.send(200,"text/plain",Update.hasError()?"OTA FAILED":"OTA OK — rebooting");delay(500);ESP.restart();},
    [](){HTTPUpload& u=server.upload();
      if(u.status==UPLOAD_FILE_START){Update.begin(UPDATE_SIZE_UNKNOWN);}
      else if(u.status==UPLOAD_FILE_WRITE){Update.write(u.buf,u.currentSize);}
      else if(u.status==UPLOAD_FILE_END){if(Update.end(true)){char b[60];snprintf(b,sizeof(b),"Flashed %dB OK",(int)u.totalSize);upsertResult("OTA Update","PASS",b);}else upsertResult("OTA Update","FAIL","Update.end() failed");}
    }
  );
  server.onNotFound([](){ server.sendHeader("Location","http://192.168.4.1/",true);server.send(302,"text/plain",""); });
}

// ── SERIAL ─────────────────────────────────────────────────────────────────
void printMenu(){
  Serial.println(F("\n╔════════════════════════════════════════════════════════╗"));
  Serial.println(F("║     ESP32-S3 Test Suite v13  —  Serial Menu            ║"));
  Serial.println(F("╠═══════════════ WiFi Tests ═════════════════════════════╣"));
  Serial.println(F("║  1 STA Connect   2 AP Info   3 AP+STA   4 HTTP         ║"));
  Serial.println(F("║  5 TCP           6 UDP/NTP   7 MQTT     8 File Create  ║"));
  Serial.println(F("║  9 Range/RSSI    0 Reconnect P Ping/IP  M Multi-Device ║"));
  Serial.println(F("║  O OTA Info      H Power/Health                        ║"));
  Serial.println(F("╠═══════════════ BLE Tests ══════════════════════════════╣"));
  Serial.println(F("║  a Advertising   b Short MSG  c Long MSG  d Edge Cases ║"));
  Serial.println(F("║  e File TX       f Range      g Security  h Perf       ║"));
  Serial.println(F("║  j Reconnect info                                      ║"));
  Serial.println(F("╠═══════════════ Other ══════════════════════════════════╣"));
  Serial.println(F("║  i Combined WiFi+BLE     s/S WiFi Stress start/stop    ║"));
  Serial.println(F("║  t/T BLE Stress start/stop                             ║"));
  Serial.println(F("║  W WiFi Config Wizard  N AP-Only  V STA-Only  B AP+STA ║"));
  Serial.println(F("║  r Status    m Menu    X Clear results                 ║"));
  Serial.println(F("╠════════════════════════════════════════════════════════╣"));
  Serial.println(F("║  Web: http://192.168.4.1                               ║"));
  Serial.println(F("╚════════════════════════════════════════════════════════╝\n"));
}
void printStatus(){
  bool wok=(WiFi.status()==WL_CONNECTED);
  Serial.println(F("\n====== STATUS ======"));
  Serial.println("WiFi STA : "+(wok?"Connected IP="+WiFi.localIP().toString()+" RSSI="+String(WiFi.RSSI())+"dBm":"Disconnected SSID="+g_sta_ssid));
  Serial.println("WiFi AP  : IP="+WiFi.softAPIP().toString()+" Clients="+String(WiFi.softAPgetStationNum()));
  Serial.println("BLE      : "+(bleConnected?String("Client connected"):String("Advertising")));
  Serial.println("WiFi OOR : "+(wifi_oor?String("YES last=")+wifi_last_rssi+"dBm":String("No")));
  Serial.println("BLE  OOR : "+(ble_oor?String("YES last_ts=")+ble_last_connected_ts/1000+"s":String("No")));
  Serial.println("Heap     : "+String(ESP.getFreeHeap()/1024)+"KB/min="+String(ESP.getMinFreeHeap()/1024)+"KB");
  Serial.println("LittleFS : "+String(LittleFS.usedBytes()/1024)+"KB/"+String(LittleFS.totalBytes()/1024)+"KB");
  Serial.println("Uptime   : "+String(millis()/1000)+"s | Results:"+String(resultCount));
  if(wStress_run) Serial.println("WStress  : RUNNING Sent="+String(wStress_sent)+" OK="+String(wStress_ok)+" Err="+String(wStress_err));
  if(bStress_run) Serial.println("BStress  : RUNNING Sent="+String(bStress_sent));
  Serial.println("====================\n");
}
void startWifiWizard(){serialConfigMode=true;serialConfigStep=0;serialInput="";Serial.println(F("\n── WiFi Wizard ──────────────────────────"));Serial.println(F("Type Router SSID then press Enter:"));}
void handleSerialConfig(char c){
  if(c=='\r') return;
  if(c!='\n'){serialInput+=c;Serial.print(c);return;}
  Serial.println();
  if(serialConfigStep==0){g_sta_ssid=serialInput;serialInput="";Serial.println("SSID set: ["+g_sta_ssid+"]");Serial.println(F("Type Password then Enter (blank=open):"));serialConfigStep=1;}
  else{g_sta_pass=serialInput;serialInput="";Serial.println(F("Password saved."));serialConfigMode=false;doSTAConnect();}
}
void handleSerial(){
  while(Serial.available()){
    char c=(char)Serial.read();
    if(serialConfigMode){handleSerialConfig(c);continue;}
    if(c=='\r'||c=='\n'||c==' ') continue;
    Serial.print(F("\r\n>>> '")); Serial.print(c); Serial.println(F("'"));
    switch(c){
      case '1':Serial.println(F("[Running] STA Connect..."));    doSTAConnect();     break;
      case '2':Serial.println(F("[Running] AP Info..."));        testWifiAP();       break;
      case '3':Serial.println(F("[Running] AP+STA..."));         testWifiAPSTA();    break;
      case '4':Serial.println(F("[Running] HTTP GET..."));       testHTTP();         break;
      case '5':Serial.println(F("[Running] TCP..."));            testTCP();          break;
      case '6':Serial.println(F("[Running] UDP/NTP..."));        testUDP();          break;
      case '7':Serial.println(F("[Running] MQTT..."));           testMQTT();         break;
      case '8':Serial.println(F("[Running] File Create..."));    testFileTransfer(); break;
      case '9':Serial.println(F("[Running] Range/RSSI..."));     testWifiRange();    break;
      case '0':Serial.println(F("[Running] Reconnect..."));      testReconnect();    break;
      case 'P':Serial.println(F("[Running] Ping/IP/GW..."));     testPing();         break;
      case 'M':Serial.println(F("[Running] Multi-Device..."));   testMultiDevice();  break;
      case 'O':Serial.println(F("[Running] OTA Info..."));       testOTA();          break;
      case 'H':Serial.println(F("[Running] Power/Health..."));   testPower();        break;
      case 'a':Serial.println(F("[Running] BLE Advertising...")); testBLEAdv();      break;
      case 'b':Serial.println(F("[Running] BLE Short MSG..."));  testBLESendMsg("Hello from Serial!"); break;
      case 'c':Serial.println(F("[Running] BLE Long MSG..."));   testBLELongMsg();   break;
      case 'd':Serial.println(F("[Running] BLE Edge Cases...")); testBLEEdgeCases(); break;
      case 'e':Serial.println(F("[Running] BLE File TX..."));    testBLEFile();      break;
      case 'f':Serial.println(F("[Running] BLE Range..."));      testBLERange();     break;
      case 'g':Serial.println(F("[Running] BLE Security..."));   testBLESecurity();  break;
      case 'h':Serial.println(F("[Running] BLE Perf..."));       testBLEPerf();      break;
      case 'j':Serial.println(F("[Running] BLE Reconnect..."));  testBLEReconnect(); break;
      case 'i':Serial.println(F("[Running] Combined test..."));  testCombined();     break;
      case 's':Serial.println(F("[Running] Start WiFi stress...")); startWifiStress(); break;
      case 'S':Serial.println(F("[Running] Stop WiFi stress..."));  stopWifiStress();  break;
      case 't':Serial.println(F("[Running] Start BLE stress..."));  startBLEStress();  break;
      case 'T':Serial.println(F("[Running] Stop BLE stress..."));   stopBLEStress();   break;
      case 'W':startWifiWizard(); break;
      case 'N':Serial.println(F("[Mode] AP-Only..."));  setWifiMode(0); break;
      case 'V':Serial.println(F("[Mode] STA-Only...")); setWifiMode(1); break;
      case 'B':Serial.println(F("[Mode] AP+STA..."));   setWifiMode(2); break;
      case 'r':printStatus(); break;
      case 'm':printMenu();   break;
      case 'X':resultCount=0;liveLog="";Serial.println(F("[OK] All results cleared.")); break;
      default: Serial.println(F("  Unknown key — press 'm' for menu")); break;
    }
  }
}

// ── SETUP ──────────────────────────────────────────────────────────────────
void setup(){
  Serial.begin(115200); delay(800);
  Serial.println(F("\n╔════════════════════════════════════════╗"));
  Serial.println(F("║  ESP32-S3 Test Suite v13  BOOTING      ║"));
  Serial.println(F("╚════════════════════════════════════════╝"));
  if(!LittleFS.begin(true)){Serial.println(F("[WARN] LittleFS failed — Tools > Partition Scheme > Huge APP (3MB)"));}
  else Serial.println("[OK]  LittleFS "+String(LittleFS.totalBytes()/1024)+"KB total, "+String(LittleFS.usedBytes()/1024)+"KB used");
  WiFi.mode(WIFI_AP_STA); WiFi.softAP(AP_SSID,AP_PASS); delay(500);
  Serial.println("[OK]  AP: '"+String(AP_SSID)+"' IP:"+WiFi.softAPIP().toString());
  dnsServer.start(53,"*",WiFi.softAPIP()); Serial.println(F("[OK]  Captive portal DNS"));
  if(MDNS.begin("esp32test")) MDNS.addService("http","tcp",80);
  Serial.println(F("[OK]  mDNS: esp32test.local"));
  BLEDevice::init(BLE_DEVICE_NAME);pServer=BLEDevice::createServer();pServer->setCallbacks(new MyServerCB());
  BLEService* svc=pServer->createService(SERVICE_UUID);
  pTxChar=svc->createCharacteristic(CHAR_TX_UUID,BLECharacteristic::PROPERTY_READ|BLECharacteristic::PROPERTY_NOTIFY);
  pTxChar->addDescriptor(new BLE2902());pTxChar->setValue("ESP32-S3 Ready");
  pRxChar=svc->createCharacteristic(CHAR_RX_UUID,BLECharacteristic::PROPERTY_WRITE|BLECharacteristic::PROPERTY_WRITE_NR);
  pRxChar->setCallbacks(new MyRxCB());svc->start();
  BLEAdvertising* adv=BLEDevice::getAdvertising();adv->addServiceUUID(SERVICE_UUID);adv->setScanResponse(true);adv->setMinPreferred(0x06);adv->setMaxPreferred(0x12);BLEDevice::startAdvertising();
  Serial.println("[OK]  BLE: '"+String(BLE_DEVICE_NAME)+"'");
  setupWebServer(); server.begin(); Serial.println(F("[OK]  Web server port 80"));
  Serial.println(F("\n  WiFi  : ESP32-S3-TestSuite / test12345"));
  Serial.println(F("  Web   : http://192.168.4.1  (opens automatically)"));
  Serial.println(F("  Serial: press 'm' + Enter for menu\n"));
  upsertResult("Board Init","PASS","v13 Ready | AP+BLE | Web:192.168.4.1");
  printMenu();
}

// ── LOOP ───────────────────────────────────────────────────────────────────
void loop(){
  dnsServer.processNextRequest();
  server.handleClient();
  if(mqttClient.connected()) mqttClient.loop();
  handleSerial();
  static unsigned long rssiT=0;if(millis()-rssiT>2000){rssiT=millis();monitorRSSI();}
  if(bleNewData){bleNewData=false;if(!bFileActive&&!bleRxBuffer.startsWith("FILE:")&&bleRxBuffer!="FILE:END"){char buf[80];snprintf(buf,sizeof(buf),"RX %dB: %.40s",(int)bleRxBuffer.length(),bleRxBuffer.c_str());upsertResult("BLE Receive","PASS",buf);}}
  runWifiStress();if(bStress_run){bleConnected?runBLEStress():stopBLEStress();}
  static unsigned long heapT=0;if(millis()-heapT>30000){heapT=millis();if(ESP.getFreeHeap()<30000){char b[60];snprintf(b,sizeof(b),"LOW HEAP:%luB",ESP.getFreeHeap());upsertResult("Memory Watch","WARN",b);Serial.println("[WARN] "+String(b));}}
  delay(1);
}
