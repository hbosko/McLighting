/*
  AsyncWebServerCrypto.c - mbedTLS 4.x / PSA compatibility shims
  part of the vendored ESPAsyncWebServer (Aircoookie WLED fork) used by wmanager
*/

#include "AsyncWebServerCrypto.h"

#include "psa/crypto.h"

static bool asyncws_hash(psa_algorithm_t alg, const void* data, size_t len, uint8_t* out, size_t outLen) {
  size_t olen = 0;
  if (psa_crypto_init() != PSA_SUCCESS) {
    return false;
  }
  if (psa_hash_compute(alg, (const uint8_t*)data, len, out, outLen, &olen) != PSA_SUCCESS) {
    return false;
  }
  return olen == outLen;
}

bool asyncws_sha1(const void* data, size_t len, uint8_t out[20]) {
  return asyncws_hash(PSA_ALG_SHA_1, data, len, out, 20);
}

bool asyncws_md5(const void* data, size_t len, uint8_t out[16]) {
  return asyncws_hash(PSA_ALG_MD5, data, len, out, 16);
}
