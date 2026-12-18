// Host check of firmware/cc1101_bridge/tado_core.h against the Go parser: reads the golden
// file of TestCoreGolden (frame hex, then the expected summary) and compares line by line.
// Build: g++ -O2 -I firmware/cc1101_bridge core_host.cpp -lcrypto
#include <openssl/aes.h>
#include <stdio.h>
#include <string>
#include "tado_core.h"

static void aesBlock(void *ctx, const uint8_t in[16], uint8_t out[16]) {
  AES_encrypt(in, out, (const AES_KEY *)ctx);
}

static std::string hex(const uint8_t *p, size_t n) {
  static const char *d = "0123456789abcdef";
  std::string s;
  for (size_t i = 0; i < n; i++) {
    s += d[p[i] >> 4];
    s += d[p[i] & 15];
  }
  return s;
}

static std::string summary(tado_core::Result r, const tado_core::Frame &f) {
  static const char *names[] = {"OK", "NOT_DATA", "TOO_SHORT", "MIC_FAIL", "MAC_FCS", "NO_COAP", "FRAGMENT"};
  if (r != tado_core::OK) return names[r];
  static const char *types[] = {"CON", "NON", "ACK", "RST"};
  char buf[512];
  snprintf(buf, sizeof(buf), "OK seq=%02x ctr=%u %s %u.%02u mid=%04x tok=%s path=%s query=%s pay=%s", f.seq,
           f.counter, types[f.coap.type], f.coap.code >> 5, f.coap.code & 31, f.coap.mid,
           hex(f.coap.token, f.coap.tokenLen).c_str(), f.coap.path, f.coap.query,
           hex(f.coap.payload, f.coap.payloadLen).c_str());
  return buf;
}

int main(int argc, char **argv) {
  static const uint8_t key[16] = {0x0f, 0x1e, 0x2d, 0x3c, 0x4b, 0x5a, 0x69, 0x78,
                                  0x87, 0x96, 0xa5, 0xb4, 0xc3, 0xd2, 0xe1, 0xf0};  // fixture key
  AES_KEY k;
  AES_set_encrypt_key(key, 128, &k);
  FILE *in = fopen(argv[1], "r");
  if (!in) return 2;
  char line[2048];
  int n = 0, bad = 0;
  while (fgets(line, sizeof(line), in)) {
    std::string s(line);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
    size_t sp = s.find(' ');
    std::string hx = s.substr(0, sp), want = s.substr(sp + 1);
    uint8_t fr[256];
    size_t len = hx.size() / 2;
    if (len > tado_core::MAX_FRAME) len = tado_core::MAX_FRAME;
    for (size_t i = 0; i < len; i++) fr[i] = (uint8_t)std::stoi(hx.substr(2 * i, 2), nullptr, 16);
    tado_core::Frame f;
    std::string got = summary(tado_core::parseData(aesBlock, &k, fr, hx.size() / 2 > 127 ? 0 : len, &f), f);
    n++;
    if (got != want) {
      if (bad++ < 5) printf("MISMATCH %s\n  want %s\n  got  %s\n", hx.substr(0, 24).c_str(), want.c_str(), got.c_str());
    }
  }
  printf("%d frames, %d mismatches\n", n, bad);
  return bad != 0;
}
