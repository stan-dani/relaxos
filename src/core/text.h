// Fixed-size text buffer and UTF-8 decoding; no heap.
#pragma once
#include <stdint.h>

namespace relax {

template <int N>
struct TextBuf {
    char buf[N];
    int len = 0;
    TextBuf() { buf[0] = 0; }
    TextBuf& add(const char* s) {
        while (*s && len < N - 1) buf[len++] = *s++;
        buf[len] = 0;
        return *this;
    }
    TextBuf& num(int v, int minDigits = 1) {
        char t[12];
        int k = 0;
        bool neg = v < 0;
        if (neg) v = -v;
        do { t[k++] = char('0' + v % 10); v /= 10; } while (v);
        while (k < minDigits) t[k++] = '0';
        if (neg && len < N - 1) buf[len++] = '-';
        while (k && len < N - 1) buf[len++] = t[--k];
        buf[len] = 0;
        return *this;
    }
    const char* c_str() const { return buf; }
};

// Reads one code point from UTF-8 and advances the pointer. Invalid bytes come back as '?'.
inline uint32_t nextCodepoint(const char*& s) {
    uint8_t c = (uint8_t)*s++;
    if (c < 0x80) return c;
    int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    if (!extra) return '?';
    uint32_t cp = c & (0x3F >> extra);
    while (extra--) {
        uint8_t n = (uint8_t)*s;
        if ((n & 0xC0) != 0x80) return '?';
        cp = (cp << 6) | (n & 0x3F);
        s++;
    }
    return cp;
}

inline int textLength(const char* s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

}  // namespace relax
