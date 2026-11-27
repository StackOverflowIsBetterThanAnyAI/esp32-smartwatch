#pragma once
#include <Arduino.h>

// The built-in LVGL fonts only cover ASCII (plus the degree sign).
// Umlauts are transliterated, emojis and other special characters are removed.
inline String toDisplayText(const String& in, size_t maxLen = 0) {
  String out;
  out.reserve(in.length());
  const uint8_t* s = (const uint8_t*)in.c_str();
  const size_t n = in.length();
  size_t i = 0;
  while (i < n) {
    if (maxLen && out.length() >= maxLen) {
      out += "...";
      break;
    }
    const uint8_t c = s[i];
    if (c < 0x80) {
      if (c != '\r') out += (char)c;
      i++;
      continue;
    }
    if (c == 0xC3 && i + 1 < n) {
      switch (s[i + 1]) {
        case 0xA4: out += "ae"; break;
        case 0xB6: out += "oe"; break;
        case 0xBC: out += "ue"; break;
        case 0x84: out += "Ae"; break;
        case 0x96: out += "Oe"; break;
        case 0x9C: out += "Ue"; break;
        case 0x9F: out += "ss"; break;
        case 0xA0: case 0xA1: case 0xA2: out += 'a'; break;
        case 0xA8: case 0xA9: case 0xAA: out += 'e'; break;
        case 0xB3: case 0xB2: out += 'o'; break;
        case 0xB1: out += 'n'; break;
        default: out += '?'; break;
      }
      i += 2;
      continue;
    }
    if (c == 0xC2 && i + 1 < n && s[i + 1] == 0xB0) {  // the degree sign is in the font
      out += "\xC2\xB0";
      i += 2;
      continue;
    }
    if (c == 0xE2 && i + 2 < n) {
      const uint8_t c2 = s[i + 1], c3 = s[i + 2];
      if (c2 == 0x80) {
        if (c3 == 0x98 || c3 == 0x99) out += '\'';
        else if (c3 == 0x9C || c3 == 0x9D || c3 == 0x9E) out += '"';
        else if (c3 == 0xA6) out += "...";
        else if (c3 == 0x93 || c3 == 0x94) out += '-';
      } else if (c2 == 0x82 && c3 == 0xAC) {
        out += "EUR";
      }
    }
    // Skip any other multi-byte character (e.g. emojis)
    const size_t len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
    i += len;
  }
  return out;
}

inline bool containsIgnoreCase(const String& haystack, const char* needle) {
  String h = haystack;
  h.toLowerCase();
  return h.indexOf(needle) >= 0;
}
