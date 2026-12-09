#pragma once
#include <Arduino.h>
#include <map>
#define HTTP_GET 1
#define HTTP_POST 2
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
struct WiFiClientStub { void setNoDelay(bool) {} void stop() {} bool connected() { return true; } };
class WebServer {
public:
    std::map<std::string, std::string> args;
    String out; int code = 0; String type;
    String arg(const String &n) { auto i = args.find(n.s); return i == args.end() ? String() : String(i->second); }
    bool hasArg(const String &n) { return args.count(n.s) > 0; }
    void send(int c, const char *t = "", const String &body = String()) { code = c; type = t; out += body; }
    void send(int c, const String &t, const String &body) { code = c; type = t; out += body; }
    void sendHeader(const String &, const String &, bool = false) {}
    void setContentLength(size_t) {}
    void sendContent(const String &x) { out += x; }
    void sendContent(const char *x) { out += x; }
    WiFiClientStub &client() { static WiFiClientStub c; return c; }
    String uri() { return String("/"); }
};
