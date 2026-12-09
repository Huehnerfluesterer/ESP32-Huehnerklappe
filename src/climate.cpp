#include "climate.h"
#include "bme.h"
#include "mqtt.h"
#include <Preferences.h>
#include <math.h>

String climateMac = "7c:c6:b6:72:48:07";
uint8_t climateSource = 1;
unsigned long climateTimeout = 300;
static const char prefix[] = "symcon/shellyblu/";
struct Reading { bool valid=false; float temp=0, humidity=0; int battery=-1, rssi=0; bool hasRssi=false; unsigned long at=0; };
static Reading latest;
struct Candidate { String mac; Reading value; };
static Candidate candidates[12];
static bool scanning=false;
static unsigned long scanAt=0;
static bool validMac(const String &s) {
    if(s.length()!=17) return false;
    for(unsigned i=0;i<17;i++){char c=s[i];if(i%3==2){if(c!=':')return false;}else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;}
    return true;
}
String climateTopic(){return String(prefix)+climateMac;}
void climateInit(){
    Preferences p; if(!p.begin("stallclima",true))return;
    uint8_t src=p.getUChar("source",1); if(src<=2)climateSource=src;
    String mac=p.getString("mac",climateMac); if(validMac(mac)){mac.toLowerCase();climateMac=mac;}
    unsigned long t=p.getULong("timeout",300); if(t>=180&&t<=900)climateTimeout=t;
    p.end();
}
bool climateSave(uint8_t source,const String &mac,unsigned long timeout){
    if(source>2||!validMac(mac)||timeout<180||timeout>900)return false;
    String normalized=mac;normalized.toLowerCase();
    Preferences p; if(!p.begin("stallclima",false))return false;
    bool ok=p.putUChar("source",source)>0 && p.putString("mac",normalized)>0 && p.putULong("timeout",timeout)>0; p.end();
    if(!ok)return false;
    if(climateMac!=normalized||climateSource!=source)latest=Reading();
    climateMac=normalized;climateSource=source;climateTimeout=timeout;scanning=false;return true;
}
void climateScanStart(){for(auto &c:candidates)c=Candidate();scanAt=millis();scanning=true;}
bool climateScanning(){if(scanning&&millis()-scanAt>=90000UL)scanning=false;return scanning;}
static bool number(JsonVariantConst v,float &out){if(!v.is<float>()||v.is<bool>())return false;out=v.as<float>();return isfinite(out);}
void climateReceive(const char *topic,const uint8_t *data,unsigned int len){
    String mac=String(topic).substring(sizeof(prefix)-1);if(!validMac(mac))return;mac.toLowerCase();
    bool selected=climateSource==1&&mac==climateMac;bool scan=climateScanning();if(!selected&&!scan)return;
    JsonDocument doc;if(deserializeJson(doc,data,len))return;
    JsonObjectConst s=doc["service_data"].as<JsonObjectConst>();if(s.isNull()||s["encryption"].as<bool>())return;
    Reading r; if(!number(s["temperature"],r.temp)||!number(s["humidity"],r.humidity)||r.temp< -50||r.temp>100||r.humidity<0||r.humidity>100)return;
    float b; if(number(s["battery"],b)&&b>=0&&b<=100)r.battery=(int)b;
    if(number(doc["rssi"],b)&&b>=-127&&b<=0){r.rssi=(int)b;r.hasRssi=true;}
    r.valid=true;r.at=millis();if(selected)latest=r;
    if(scan){for(auto &c:candidates){if(c.mac==mac||c.mac.isEmpty()){c.mac=mac;c.value=r;break;}}}
}
void climateStatus(JsonDocument &doc){
    doc["climateSource"]=climateSource;doc["climateMqtt"]=mqttClientConnected();
    if(climateSource!=1)return;
    doc["climateSeen"]=latest.valid;
    if(!latest.valid)return;
    unsigned long age=(millis()-latest.at)/1000UL;
    doc["climateAge"]=age;doc["climateFresh"]=age<climateTimeout;
    doc["climateTemp"]=latest.temp;doc["climateHumidity"]=latest.humidity;
    if(latest.battery>=0)doc["climateBattery"]=latest.battery;
    if(latest.hasRssi)doc["climateRssi"]=latest.rssi;
}
void climateDiscovery(JsonDocument &doc){doc["scanning"]=climateScanning();doc["mqtt"]=mqttClientConnected();JsonArray a=doc["devices"].to<JsonArray>();for(auto &c:candidates){if(c.mac.isEmpty())continue;JsonObject o=a.add<JsonObject>();o["mac"]=c.mac;o["temp"]=c.value.temp;o["humidity"]=c.value.humidity;}}
