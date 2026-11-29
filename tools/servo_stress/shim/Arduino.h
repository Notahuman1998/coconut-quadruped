// Tiny stand-in for the Arduino core so the robot's movement code runs on a laptop.
// Only what include/movements/*.h needs. Time is virtual (no real waiting).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <string>

typedef uint8_t byte;
#define F(x) (x)
#define PROGMEM
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define PI M_PI
#define DEG_TO_RAD (M_PI / 180.0)
#define RAD_TO_DEG (180.0 / M_PI)
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1

extern unsigned long simNowMs;
inline unsigned long millis() { return simNowMs; }
inline unsigned long micros() { return simNowMs * 1000UL; }
inline void delay(unsigned long ms) { simNowMs += ms; }
inline void yield() {}

template <class A, class B, class C> inline A constrain(A x, B lo, C hi) { return x < (A)lo ? (A)lo : (x > (A)hi ? (A)hi : x); }
template <class A, class B> inline auto min(A a, B b) -> decltype(a + b) { return a < b ? a : b; }
template <class A, class B> inline auto max(A a, B b) -> decltype(a + b) { return a > b ? a : b; }
inline long map(long x, long inMin, long inMax, long outMin, long outMax) { return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin; }
inline long random(long n) { return n > 0 ? std::rand() % n : 0; }
inline long random(long a, long b) { return b > a ? a + std::rand() % (b - a) : a; }

class String : public std::string {
 public:
  String() {}
  String(const char* s) : std::string(s ? s : "") {}
  String(const std::string& s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(long v) : std::string(std::to_string(v)) {}
  String(unsigned long v) : std::string(std::to_string(v)) {}
  String(float v, int d = 2) { char b[32]; snprintf(b, sizeof b, "%.*f", d, v); assign(b); }
  bool startsWith(const String& p) const { return compare(0, p.size(), p) == 0; }
  bool endsWith(const String& p) const { return size() >= p.size() && compare(size() - p.size(), p.size(), p) == 0; }
  bool equals(const String& o) const { return *this == o; }
  bool equalsIgnoreCase(const String& o) const { return strcasecmp(c_str(), o.c_str()) == 0; }
  int indexOf(const String& s) const { size_t p = find(s); return p == npos ? -1 : (int)p; }
  int indexOf(const String& s, int from) const { size_t p = find(s, from); return p == npos ? -1 : (int)p; }
  int indexOf(char c, int from = 0) const { size_t p = find(c, from); return p == npos ? -1 : (int)p; }
  void trim() { size_t a = find_first_not_of(" \t\r\n"); if (a == npos) { clear(); return; } *this = String(substr(a, find_last_not_of(" \t\r\n") - a + 1)); }
  String substring(size_t a) const { return String(substr(a)); }
  String substring(size_t a, size_t b) const { return String(substr(a, b - a)); }
  int toInt() const { return atoi(c_str()); }
  float toFloat() const { return (float)atof(c_str()); }
};
inline String operator+(const String& a, const char* b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const char* a, const String& b) { return String(a + static_cast<const std::string&>(b)); }
inline String operator+(const String& a, const String& b) { return String(static_cast<const std::string&>(a) + static_cast<const std::string&>(b)); }

struct SimSerial {
  bool quiet = true;
  template <class T> void print(const T&) {}
  template <class T> void println(const T&) {}
  void println() {}
  void printf(const char*, ...) {}
  int available() { return 0; }
  int read() { return -1; }
};
extern SimSerial Serial;
