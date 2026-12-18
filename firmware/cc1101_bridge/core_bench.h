// Exploration only: decrypts and parses the fixture frames with tado_core.h on the bridge and
// prints the cost as '#X' lines on the USB serial port, once, 15 s after the start.
#pragma once
#include <mbedtls/aes.h>
#include "tado_core.h"
#include "core_bench_frames.h"

namespace core_bench {

static void aesBlock(void *ctx, const uint8_t in[16], uint8_t out[16]) {
  mbedtls_aes_crypt_ecb((mbedtls_aes_context *)ctx, MBEDTLS_AES_ENCRYPT, in, out);
}

static uint8_t nib(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }

static void run() {
  static const uint8_t key[16] = {0x0f, 0x1e, 0x2d, 0x3c, 0x4b, 0x5a, 0x69, 0x78,
                                  0x87, 0x96, 0xa5, 0xb4, 0xc3, 0xd2, 0xe1, 0xf0};  // fixture key
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, key, 128);
  static tado_core::Frame f;
  static uint8_t fr[tado_core::MAX_FRAME];
  const size_t count = sizeof(CASES) / sizeof(CASES[0]);
  uint32_t ok = 0, bad = 0, bytes = 0;
  uint64_t us = 0, worst = 0;
  const int rounds = 20;
  for (int r = 0; r < rounds; r++) {
    for (size_t i = 0; i < count; i++) {
      size_t len = strlen(CASES[i].hex) / 2;
      if (len > sizeof(fr)) len = sizeof(fr);
      for (size_t k = 0; k < len; k++) fr[k] = (uint8_t)(nib(CASES[i].hex[2 * k]) << 4 | nib(CASES[i].hex[2 * k + 1]));
      uint64_t t0 = esp_timer_get_time();
      tado_core::Result res = tado_core::parseData(aesBlock, &aes, fr, len, &f);
      uint64_t dt = esp_timer_get_time() - t0;
      us += dt;
      if (dt > worst) worst = dt;
      bytes += len;
      if (r != 0) continue;
      if (res == CASES[i].result && (res != tado_core::OK || f.coap.mid == CASES[i].mid)) ok++;
      else bad++;
    }
  }
  mbedtls_aes_free(&aes);
  char line[200];
  snprintf(line, sizeof(line), "#X core frames=%u match=%u mismatch=%u avg_us=%.1f worst_us=%llu us_per_100B=%.1f\n",
           (unsigned)count, (unsigned)ok, (unsigned)bad, (double)us / (rounds * count),
           (unsigned long long)worst, (double)us * 100.0 / bytes);
  Serial.print(line);
  snprintf(line, sizeof(line), "#X heap free=%u min=%u largest=%u sketch=%u free_app=%u\n", (unsigned)ESP.getFreeHeap(),
           (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap(), (unsigned)ESP.getSketchSize(),
           (unsigned)ESP.getFreeSketchSpace());
  Serial.print(line);
}

}  // namespace core_bench
