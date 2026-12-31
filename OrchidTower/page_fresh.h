#pragma once
#include <Arduino.h>
#include "page.h"
#include "page_gz.h"

// The web app is stored compressed so the firmware fits the 1.25 MB update space of towers on the default partition
// scheme. page_gz.h is only used when it was made from exactly this page.h (checked here, while compiling); otherwise the
// plain page is sent, so the two can't drift apart.
#if __cplusplus >= 201703L
constexpr bool pageGzFresh() {
  if (sizeof(PAGE) - 1 != PAGE_GZ_SRC_LEN) return false;
  uint64_t h = 0xcbf29ce484222325ULL;
  for (size_t i = 0; i < sizeof(PAGE) - 1; i++) h = (h ^ (uint8_t)PAGE[i]) * 0x100000001b3ULL;
  return h == PAGE_GZ_SRC_FNV;
}
#define PAGE_IF constexpr
#else
constexpr bool pageGzFresh() { return false; }     // older ESP32 cores can't check it while compiling: plain page
#define PAGE_IF
#endif
#ifdef REQUIRE_PACKED_PAGE                          // set by the GitHub builds
static_assert(pageGzFresh(), "page_gz.h doesn't match page.h: run python3 tools/pack_page.py");
#endif
