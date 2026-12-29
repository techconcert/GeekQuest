// Tiny portability layer so the same game core builds for the ESP8266
// firmware and for the WebAssembly browser preview.
#pragma once

#if defined(ARDUINO_ARCH_ESP8266)
  #include <Arduino.h>
  #include <pgmspace.h>
  #define GC_ROM_ATTR PROGMEM
  #define GC_RD8(p)  pgm_read_byte(p)
  #define GC_RD16(p) pgm_read_word(p)
  #define GC_RD32(p) pgm_read_dword(p)
#else
  #include <stdint.h>
  #include <stddef.h>
  #define GC_ROM_ATTR
  #define GC_RD8(p)  (*(const uint8_t*)(p))
  #define GC_RD16(p) (*(const uint16_t*)(p))
  #define GC_RD32(p) (*(const uint32_t*)(p))
#endif

// The display-test scene (colour bars, walking hero, FPS) is only compiled where asked for:
// env:test passes -DGQ_TEST_SCENE=1; the quest firmware build does not contain its code or text.
// Host tests and the browser preview always have it.
#ifndef GQ_TEST_SCENE
  #if defined(ARDUINO_ARCH_ESP8266)
    #define GQ_TEST_SCENE 0
  #else
    #define GQ_TEST_SCENE 1
  #endif
#endif

// The inner drawing loops are worth more code on the clock; the rest of the game is built for size. (clang knows no optimize attribute.)
#if defined(__GNUC__) && !defined(__clang__)
  #define GC_HOT __attribute__((optimize("O2"), noinline))
  #define GC_INLINE __attribute__((always_inline))
  #define GC_NOINLINE __attribute__((noinline))
#else
  #define GC_HOT
  #define GC_INLINE
  #define GC_NOINLINE
#endif
