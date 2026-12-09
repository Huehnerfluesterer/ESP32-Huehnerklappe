// Minimaler Arduino-Ersatz, nur damit die Web-Seiten der Firmware auf dem PC laufen.
#pragma once
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <ostream>

typedef uint8_t byte;
#define PROGMEM
#define RTC_NOINIT_ATTR
#define IRAM_ATTR
#define F(x) x
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define DEC 10
#define HEX 16
#define pgm_read_byte(p) (*(const uint8_t *)(p))

unsigned long millis();
inline void delay(unsigned long) {}
inline void yield() {}
template <class T, class L, class H> auto constrain(T x, L l, H h) -> decltype(x + l + h) { return x < l ? l : (x > h ? h : x); }
using std::min; using std::max; using std::isfinite;
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
inline int digitalRead(int) { return 0; }
inline int analogRead(int) { return 0; }

class String {
public:
    std::string s;
    String() {}
    String(const char *c) : s(c ? c : "") {}
    String(const std::string &x) : s(x) {}
    String(char c) : s(1, c) {}
    String(int v, unsigned char base = 10) { char b[40]; if (base == 16) snprintf(b, sizeof b, "%x", v); else snprintf(b, sizeof b, "%d", v); s = b; }
    String(unsigned int v, unsigned char base = 10) { char b[40]; if (base == 16) snprintf(b, sizeof b, "%x", v); else snprintf(b, sizeof b, "%u", v); s = b; }
    String(long v, unsigned char base = 10) { char b[40]; if (base == 16) snprintf(b, sizeof b, "%lx", v); else snprintf(b, sizeof b, "%ld", v); s = b; }
    String(unsigned long v, unsigned char base = 10) { char b[40]; if (base == 16) snprintf(b, sizeof b, "%lx", v); else snprintf(b, sizeof b, "%lu", v); s = b; }
    String(long long v) : s(std::to_string(v)) {}
    String(unsigned long long v) : s(std::to_string(v)) {}
    String(unsigned char v, unsigned char base = 10) : String((unsigned int)v, base) {}
    String(float v, int dec = 2) { char b[64]; snprintf(b, sizeof b, "%.*f", dec, (double)v); s = b; }
    String(double v, int dec = 2) { char b[64]; snprintf(b, sizeof b, "%.*f", dec, v); s = b; }
    String(bool) = delete;
    const char *c_str() const { return s.c_str(); }
    unsigned int length() const { return s.size(); }
    bool isEmpty() const { return s.empty(); }
    void reserve(size_t n) { s.reserve(n); }
    String &operator+=(const String &o) { s += o.s; return *this; }
    String &operator+=(const char *o) { s += o; return *this; }
    String &operator+=(char c) { s += c; return *this; }
    String &operator+=(int v) { s += String(v).s; return *this; }
    String &operator+=(unsigned int v) { s += String(v).s; return *this; }
    String &operator+=(long v) { s += String(v).s; return *this; }
    String &operator+=(unsigned long v) { s += String(v).s; return *this; }
    String &operator+=(float v) { s += String(v).s; return *this; }
    String &operator+=(double v) { s += String(v).s; return *this; }
    bool concat(const String &o) { s += o.s; return true; }
    bool operator==(const String &o) const { return s == o.s; }
    bool operator==(const char *o) const { return s == o; }
    bool operator!=(const String &o) const { return s != o.s; }
    bool operator!=(const char *o) const { return s != o; }
    bool operator<(const String &o) const { return s < o.s; }
    bool equals(const String &o) const { return s == o.s; }
    char operator[](unsigned i) const { return i < s.size() ? s[i] : 0; }
    char &operator[](unsigned i) { return s[i]; }
    char charAt(unsigned i) const { return (*this)[i]; }
    int indexOf(char c, unsigned from = 0) const { auto p = s.find(c, from); return p == std::string::npos ? -1 : (int)p; }
    int indexOf(const String &t, unsigned from = 0) const { auto p = s.find(t.s, from); return p == std::string::npos ? -1 : (int)p; }
    int lastIndexOf(char c) const { auto p = s.rfind(c); return p == std::string::npos ? -1 : (int)p; }
    String substring(unsigned a) const { return a >= s.size() ? String() : String(s.substr(a)); }
    String substring(unsigned a, unsigned b) const { if (a > b) std::swap(a, b); if (a >= s.size()) return String(); return String(s.substr(a, b - a)); }
    void replace(const String &f, const String &r) {
        if (f.s.empty()) return; size_t p = 0;
        while ((p = s.find(f.s, p)) != std::string::npos) { s.replace(p, f.s.size(), r.s); p += r.s.size(); }
    }
    void remove(unsigned i) { if (i < s.size()) s.erase(i); }
    void remove(unsigned i, unsigned n) { if (i < s.size()) s.erase(i, n); }
    long toInt() const { return atol(s.c_str()); }
    float toFloat() const { return atof(s.c_str()); }
    void trim() { size_t a = s.find_first_not_of(" \t\r\n"); if (a == std::string::npos) { s.clear(); return; } size_t b = s.find_last_not_of(" \t\r\n"); s = s.substr(a, b - a + 1); }
    void toLowerCase() { for (auto &c : s) c = tolower(c); }
    void toUpperCase() { for (auto &c : s) c = toupper(c); }
    bool startsWith(const String &p) const { return s.rfind(p.s, 0) == 0; }
    bool endsWith(const String &p) const { return s.size() >= p.s.size() && s.compare(s.size() - p.s.size(), p.s.size(), p.s) == 0; }
    // ArduinoJson-Schnittstelle
    size_t write(uint8_t c) { s += (char)c; return 1; }
    size_t write(const uint8_t *b, size_t n) { s.append((const char *)b, n); return n; }
    int read() { return -1; }
};
inline String operator+(const String &a, const String &b) { return String(a.s + b.s); }
inline String operator+(const String &a, const char *b) { return String(a.s + b); }
inline String operator+(const char *a, const String &b) { return String(a + b.s); }
inline String operator+(const String &a, char b) { return String(a.s + b); }
inline String operator+(const String &a, int b) { return a + String(b); }
inline String operator+(const String &a, unsigned int b) { return a + String(b); }
inline String operator+(const String &a, long b) { return a + String(b); }
inline String operator+(const String &a, unsigned long b) { return a + String(b); }
inline String operator+(const String &a, float b) { return a + String(b); }
inline String operator+(const String &a, double b) { return a + String(b); }
inline std::ostream &operator<<(std::ostream &o, const String &x) { return o << x.s; }

struct SerialStub { template <class T> void print(T) {} template <class T> void println(T) {} void println() {} void printf(const char *, ...) {} };
extern SerialStub Serial;

struct EspStub { uint32_t getFreeHeap(); uint32_t getMinFreeHeap(); uint32_t getMaxAllocHeap(); uint32_t getFreePsram(); uint32_t getPsramSize(); uint32_t getHeapSize(); void restart() {} };
extern EspStub ESP;
