// Exploration only: the receive side of the tado radio core (tado/frame.go, ccm.go, coap.go,
// tlv.go) in C++, to measure what it costs on the bridge itself. It decrypts a Data frame,
// checks the MIC and the inner MAC FCS, and walks 6LoWPAN IPHC, UDP NHC and CoAP down to the
// URI and the payload. No allocation: every result points into the caller's buffers.
//
// The AES block function is the only platform part. The sketch uses mbedTLS (the ESP32 AES
// accelerator), the host test uses OpenSSL.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace tado_core {

typedef void (*AesBlock)(void *ctx, const uint8_t in[16], uint8_t out[16]);

static const size_t HEADER_LEN = 16;  // FCF(2) seq(1) dst(8) src prefix(5)
static const size_t NONCE_LEN = 13;
static const size_t MIC_LEN = 4;
static const size_t MAX_FRAME = 127;

enum Result : uint8_t { OK = 0, NOT_DATA, TOO_SHORT, MIC_FAIL, MAC_FCS, NO_COAP, FRAGMENT };

struct Coap {
  uint8_t type;  // 0 CON, 1 NON, 2 ACK, 3 RST
  uint8_t code;
  uint16_t mid;
  uint8_t tokenLen;
  const uint8_t *token;
  char path[64];
  char query[48];
  const uint8_t *payload;
  uint8_t payloadLen;
};

struct Frame {
  uint8_t seq;
  const uint8_t *dst;  // 8 bytes, wire order
  const uint8_t *src;  // 5-byte prefix
  uint8_t pt[MAX_FRAME];
  uint8_t ptLen;
  uint32_t counter;
  Coap coap;
};

static uint16_t macFcs(const uint8_t *a, size_t na, const uint8_t *b, size_t nb) {
  uint16_t crc = 0;
  for (size_t k = 0; k < na + nb; k++) {
    crc ^= k < na ? a[k] : b[k - na];
    for (uint8_t i = 0; i < 8; i++) crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0x8408) : (uint16_t)(crc >> 1);
  }
  return crc;
}

// CCM* with M=4, L=2: CTR from counter 1, CBC-MAC over B0, the AAD and the plaintext.
static bool ccmDecrypt(AesBlock aes, void *ctx, const uint8_t *nonce, const uint8_t *aad, size_t aadLen,
                       const uint8_t *ct, size_t n, const uint8_t *tag, uint8_t *pt) {
  uint8_t a[16], s[16];
  a[0] = 1;
  memcpy(a + 1, nonce, NONCE_LEN);
  for (size_t off = 0, i = 1; off < n; off += 16, i++) {
    a[14] = (uint8_t)(i >> 8);
    a[15] = (uint8_t)i;
    aes(ctx, a, s);
    for (size_t k = 0; k < 16 && off + k < n; k++) pt[off + k] = ct[off + k] ^ s[k];
  }
  uint8_t x[16] = {0}, blk[16];
  blk[0] = 0x49;
  memcpy(blk + 1, nonce, NONCE_LEN);
  blk[14] = (uint8_t)(n >> 8);
  blk[15] = (uint8_t)n;
  for (uint8_t k = 0; k < 16; k++) x[k] ^= blk[k];
  aes(ctx, x, x);
  // The AAD with its 2-byte length, zero padded.
  size_t total = 2 + aadLen;
  for (size_t off = 0; off < total; off += 16) {
    for (uint8_t k = 0; k < 16; k++) {
      size_t p = off + k;
      uint8_t v = 0;
      if (p == 0) v = (uint8_t)(aadLen >> 8);
      else if (p == 1) v = (uint8_t)aadLen;
      else if (p < total) v = aad[p - 2];
      x[k] ^= v;
    }
    aes(ctx, x, x);
  }
  for (size_t off = 0; off < n; off += 16) {
    for (uint8_t k = 0; k < 16; k++) x[k] ^= off + k < n ? pt[off + k] : 0;
    aes(ctx, x, x);
  }
  a[14] = a[15] = 0;
  aes(ctx, a, s);
  uint8_t diff = 0;
  for (uint8_t k = 0; k < MIC_LEN; k++) diff |= (uint8_t)((x[k] ^ s[k]) ^ tag[k]);
  return diff == 0;
}

static int srcInline(uint8_t ac, uint8_t am) {
  if (ac == 0) return am == 0 ? 16 : am == 1 ? 8 : am == 2 ? 2 : 0;
  return am == 1 ? 8 : am == 2 ? 2 : 0;
}

static int dstInline(uint8_t ac, uint8_t am, uint8_t mcast) {
  if (!mcast) return srcInline(ac, am);
  if (ac == 0) return am == 0 ? 16 : am == 1 ? 6 : am == 2 ? 4 : 1;
  return am == 0 ? 6 : 0;
}

// RFC 6282 IPHC: the offset after the header, or -1.
static int skipIphc(const uint8_t *b, int n) {
  if (n < 2 || (b[0] & 0xE0) != 0x60) return -1;
  uint8_t b0 = b[0], b1 = b[1];
  uint8_t tf = (b0 >> 3) & 3, nh = (b0 >> 2) & 1, hlim = b0 & 3;
  uint8_t cid = (b1 >> 7) & 1, sac = (b1 >> 6) & 1, sam = (b1 >> 4) & 3, m = (b1 >> 3) & 1;
  uint8_t dac = (b1 >> 2) & 1, dam = b1 & 3;
  int i = 2 + cid;
  i += tf == 0 ? 4 : tf == 1 ? 3 : tf == 2 ? 1 : 0;
  if (!nh) i++;
  if (hlim == 0) i++;
  i += srcInline(sac, sam) + dstInline(dac, dam, m);
  return i > n ? -1 : i;
}

static int skipUdpNhc(const uint8_t *b, int n, int i) {
  if (i >= n || (b[i] & 0xF8) != 0xF0) return -1;
  uint8_t h = b[i++];
  uint8_t pp = h & 3;
  i += pp == 0 ? 4 : pp == 3 ? 1 : 3;
  if (((h >> 2) & 1) == 0) i += 2;
  return i > n ? -1 : i;
}

static int optExt(const uint8_t *b, int n, int *i, int v) {
  if (v == 13) {
    if (*i >= n) return -1;
    return b[(*i)++] + 13;
  }
  if (v == 14) {
    if (*i + 2 > n) return -1;
    int r = ((b[*i] << 8) | b[*i + 1]) + 269;
    *i += 2;
    return r;
  }
  return v == 15 ? -1 : v;
}

static void appendPart(char *dst, size_t cap, char sep, const uint8_t *v, int len) {
  size_t at = strlen(dst);
  if (at != 0 && at + 1 < cap) dst[at++] = sep;
  for (int k = 0; k < len && at + 1 < cap; k++) dst[at++] = (char)v[k];
  dst[at] = 0;
}

static bool parseCoap(const uint8_t *b, int n, Coap *c) {
  if (n < 4 || (b[0] >> 6) != 1 || (b[0] & 0x0F) > 8) return false;
  int i = 4 + (b[0] & 0x0F);
  if (i > n) return false;
  c->type = (b[0] >> 4) & 3;
  c->code = b[1];
  c->mid = (uint16_t)((b[2] << 8) | b[3]);
  c->tokenLen = b[0] & 0x0F;
  c->token = b + 4;
  c->path[0] = c->query[0] = 0;
  int num = 0;
  while (i < n && b[i] != 0xFF) {
    int delta = b[i] >> 4, len = b[i] & 0x0F;
    i++;
    if ((delta = optExt(b, n, &i, delta)) < 0 || (len = optExt(b, n, &i, len)) < 0) return false;
    num += delta;
    if (num > 0xFFFF || len > n - i) return false;
    if (num == 11) appendPart(c->path, sizeof(c->path), '/', b + i, len);
    else if (num == 15) appendPart(c->query, sizeof(c->query), '&', b + i, len);
    i += len;
  }
  c->payload = i + 1 < n ? b + i + 1 : nullptr;
  c->payloadLen = i + 1 < n ? (uint8_t)(n - i - 1) : 0;
  return true;
}

// Decrypt and parse one on-air Data frame (no PHY CRC).
static Result parseData(AesBlock aes, void *ctx, const uint8_t *frame, size_t len, Frame *f) {
  if (len < HEADER_LEN + MIC_LEN + 1) return TOO_SHORT;
  if (!((frame[0] == 0x69 || frame[0] == 0x79) && frame[1] == 0xEC)) return NOT_DATA;
  size_t n = len - HEADER_LEN - MIC_LEN;
  if (!ccmDecrypt(aes, ctx, frame, frame, HEADER_LEN, frame + HEADER_LEN, n, frame + len - MIC_LEN, f->pt))
    return MIC_FAIL;
  f->ptLen = (uint8_t)n;
  if (n < 2) return MAC_FCS;
  uint16_t fcs = macFcs(frame, HEADER_LEN, f->pt, n - 2);
  if (f->pt[n - 2] != (uint8_t)fcs || f->pt[n - 1] != (uint8_t)(fcs >> 8)) return MAC_FCS;
  f->seq = frame[2];
  f->dst = frame + 3;
  f->src = frame + 11;
  if (n < 10) return NO_COAP;
  f->counter = (uint32_t)f->pt[4] | ((uint32_t)f->pt[5] << 8) | ((uint32_t)f->pt[6] << 16) |
               ((uint32_t)f->pt[7] << 24);
  // A 6LoWPAN fragment (FRAG1 11000, FRAGN 11100) needs reassembly first.
  if ((f->pt[8] & 0xF8) == 0xC0 || (f->pt[8] & 0xF8) == 0xE0) return FRAGMENT;
  const uint8_t *core = f->pt + 8;
  int coreLen = (int)n - 8 - 2;
  int i = skipIphc(core, coreLen);
  if (i < 0) return NO_COAP;
  i = skipUdpNhc(core, coreLen, i);
  if (i < 0) return NO_COAP;
  return parseCoap(core + i, coreLen - i, &f->coap) ? OK : NO_COAP;
}

}  // namespace tado_core
