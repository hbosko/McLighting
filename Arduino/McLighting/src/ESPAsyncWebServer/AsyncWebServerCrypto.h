/*
  AsyncWebServerCrypto.h - mbedTLS 4.x / PSA compatibility shims
  part of the vendored ESPAsyncWebServer (Aircoookie WLED fork) used by wmanager

  ESP32 Arduino core 4.0.0 ships mbedTLS 4.1.x (TF-PSA-Crypto), where the
  legacy one-shot hash modules mbedtls/sha1.h and mbedtls/md5.h no longer
  exist. Everything goes through the PSA Crypto API instead.

  The ESP8266 core has no PSA; there the same two functions are implemented
  with the BearSSL hash API (bearssl/bearssl_hash.h), which the ESP8266 SDK
  already puts on the include path.

  Note: the PSA API is only fully available from C, so the helper functions
  are implemented in AsyncWebServerCrypto.c - which keeps the same signatures
  on both cores, so the callers need no #if.
*/

#ifndef ASYNCWEBSERVER_CRYPTO_H_
#define ASYNCWEBSERVER_CRYPTO_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SHA1 of a buffer, 20 byte output. Returns true on success. */
bool asyncws_sha1(const void* data, size_t len, uint8_t out[20]);

/* MD5 of a buffer, 16 byte output. Returns true on success. */
bool asyncws_md5(const void* data, size_t len, uint8_t out[16]);

#ifdef __cplusplus
}
#endif

#endif /* ASYNCWEBSERVER_CRYPTO_H_ */
