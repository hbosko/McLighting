/*
  AsyncWebServerCrypto.c - hash shims for the vendored ESPAsyncWebServer
  (Aircoookie WLED fork v2.4.2, patched for Arduino-ESP32 core 4.0.0)

  Why this file exists
  --------------------
  ESP32 Arduino core 4.0.0 ships mbedTLS 4.1.x (TF-PSA-Crypto), where the legacy
  one-shot hash headers mbedtls/sha1.h and mbedtls/md5.h no longer exist: the
  PSA Crypto API (psa/crypto.h) replaces them.

  The ESP8266 core has no PSA. It does ship BearSSL, and its SDK include
  directory (tools/sdk/include, always on the include path as
  -I{compiler.sdk.path}/include) contains bearssl/bearssl_hash.h - the plain C
  API for exactly these two hashes. That is what is used below.

  Either way the two functions keep the same signatures, so AsyncWebSocket.cpp
  and WebAuthentication.cpp do not need to know which core they are built for:
  they call asyncws_sha1() / asyncws_md5() on both.

  Note: this is a .c file on purpose - the PSA headers are only fully available
  to a C translation unit, and the BearSSL hash API is C as well, so one file
  serves both cores.
*/

#include "AsyncWebServerCrypto.h"

#if defined(ESP8266)

  /* ---- ESP8266: BearSSL hash API from the SDK ---- */
  #include <bearssl/bearssl_hash.h>

  bool asyncws_sha1(const void* data, size_t len, uint8_t out[20]) {
    br_sha1_context ctx;
    br_sha1_init(&ctx);
    br_sha1_update(&ctx, data, len);
    br_sha1_out(&ctx, out);
    return true;
  }

  bool asyncws_md5(const void* data, size_t len, uint8_t out[16]) {
    br_md5_context ctx;
    br_md5_init(&ctx);
    br_md5_update(&ctx, data, len);
    br_md5_out(&ctx, out);
    return true;
  }

#else

  /* ---- ESP32 (core 4.x): PSA Crypto ---- */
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

#endif
