# ESPAsyncWebServer vendored for wmanager — ESP32 core 4.0.0 fix

## What is in this folder

`wmanager/src/ESPAsyncWebServer/` is the Aircoookie (WLED) fork of ESPAsyncWebServer
(v2.4.2, from https://github.com/Aircoookie/ESPAsyncWebServer), copied in and patched
for **Arduino-ESP32 core 4.0.0** (which ships mbedTLS 4.1.x / TF-PSA-Crypto).
The original SPIFFSEditor is **not** included — wmanager uses its own
`src/SPIFFSEditor_MOD/`.

## The error

```
AsyncWebSocket.cpp:27: fatal error: mbedtls/sha1.h: No such file or directory
```

In core 4.0.0 the legacy hash modules (`mbedtls/sha1.h`, `mbedtls/md5.h`) are gone;
everything is behind the PSA Crypto API (`psa/crypto.h`).

## Changes made

1. **New files** `AsyncWebServerCrypto.h` / `AsyncWebServerCrypto.c`
   Thin wrappers `asyncws_sha1()` / `asyncws_md5()` over `psa_crypto_init()` +
   `psa_hash_compute()` (`PSA_ALG_SHA_1`, `PSA_ALG_MD5`).
   *Implemented in .c because the PSA headers are only complete from C.*
2. **AsyncWebSocket.cpp** — `#include "mbedtls/sha1.h"` → `AsyncWebServerCrypto.h`;
   the WebSocket `Sec-WebSocket-Accept` hash now uses `asyncws_sha1()`.
   (Also: the original mutated the caller's `const String&` key with a cast — that
   hack is replaced by a local copy, and `<cstring>`/`<cstdio>`/`<string.h>` are
   included explicitly.)
3. **WebAuthentication.cpp** — `#include "mbedtls/md5.h"` → `AsyncWebServerCrypto.h`;
   `getMD5()` uses `asyncws_md5()`.
4. **Library include guards renamed** — `_ESPAsyncWebServer_H_` → `_ESPAsyncWebServer_WM_H_`,
   and internal `#include <ESPAsyncWebServer.h>` → `#include "ESPAsyncWebServer.h"`,
   so the vendored copy never mixes headers with a copy installed in
   `Documents/Arduino/libraries/ESPAsyncWebServer`.
5. **`#ifdef ESP32` → `#if defined(ESP32)`** throughout (core defines `ESP32=ESP32`,
   so `#ifdef` breaks on every second inclusion).
6. `library.json` gets `"build": {"srcFilter": "-<*>", "flags": "-I."}` so the
   sketch-local folder is treated as a source folder, not a library, and its own
   headers resolve. `library.properties`/`library.json` name it
   "…(wmanager vendored)", version `2.4.2-wm1`.

## Sketch-side changes

* `library_state.h` now does `#include "src/ESPAsyncWebServer/ESPAsyncWebServer.h"`.
  Arduino only adds `src/` to the include path when the sketch uses a `src/` folder,
  and `library.h` is parsed *before* `library_state.h`, so the server type has to be
  available by the time `library_state.h` declares `AsyncWebServer server(...)`.
* `library.h` no longer includes `ESPAsyncWebServer.h` directly (comment explains).
* `src/ESPAsyncHTTPUpdateServer/ESPAsyncHTTPUpdateServer.h` and
  `src/SPIFFSEditor_MOD/SPIFFSEditor_MOD.h` include `"../ESPAsyncWebServer/ESPAsyncWebServer.h"`.

## Build status

All the mbedTLS/sha1 errors are gone; the remaining errors when compiling the files
by hand with the core 4.0.0 toolchain are **toolchain-plumbing artefacts of my
manual command line** (I could not reproduce Arduino's exact include list, so
`FS.h`/`File` from the core's FS library did not resolve, and `ESP32` had to be
defined by hand). No library source error of that kind should appear in the IDE.

## Do this in the Arduino IDE 2.3.x

1. Keep the copy in `Documents/Arduino/libraries/ESPAsyncWebServer` — it is no longer
   used by wmanager, and leaving it installed does no harm (guards are renamed).
   If you ever see "multiple libraries were found", the vendored one wins because it
   is in the sketch's `src/`.
2. Tools → Board: XIAO_ESP32C3, esp32 core 4.0.0 → **Verify**.
3. If a stale build bites: Sketch → "Clean Build Folder" (Ctrl+Shift+Alt+S is not it —
   it is under the Sketch menu) and rebuild.

### If `psa_crypto.h` is still not found

The header lives in
`…/packages/esp32/tools/esp32c3-libs/4.0.0/include/mbedtls/mbedtls/tf-psa-crypto/include/psa/crypto.h`.
If the IDE cannot see it, add to the sketch folder a `sketch.yaml`-independent fallback:
put the following at the top of `AsyncWebServerCrypto.c` (uncomment):

```c
/* #include "psa/crypto.h" */
```

and instead the plain mbedTLS-free path (SHA-1 by hand) can be used — say the word and
I will add a small built-in SHA-1/MD5 implementation that needs no crypto headers at all.

## Fixes applied on top of the WLED fork v2.4.2 (batch 2)

- `AsyncWebSocket`: `printf_P` is a macro for `printf` on ESP32 core 4.x, so the real
  `printf_P` methods are now compiled only `#if !defined(printf_P)`. Both `printf` and
  `printf_P` delegate to one new helper `AsyncWebSocketClient::_printf_P(PGM_P, va_list)`.
- `AsyncWebSocket::printf` passed a `va_list` into a variadic call (undefined behaviour);
  it now calls `_printf_P` directly.
- `printfAll` / `printfAll_P` sized their buffer one byte short (no room for the NUL);
  now `len + 1` and `vsnprintf(..., len + 1, ...)`.
- `AsyncWebSocketClient::_runQueue()`: `len() - 1` underflowed to `SIZE_MAX` for a
  zero-length control frame; now guarded with a ternary.
- `WebAuthentication::checkBasicAuthentication()`: buffers were one byte short of the
  NUL, `sprintf_P` was unbounded and the `delete[]` paths leaked on early return. Now
  `new (std::nothrow) char[... + 1]`, `snprintf_P`, single `ok` result and one cleanup.
- `WebAuthentication::genRandomMD5()`: used unseeded `rand()` (same value on every
  boot). On ESP32 it now uses `esp_random()`.
- `WebHandlers.cpp`: `setLastModified(struct tm*)` used `strftime`, which this
  toolchain's `<time.h>` wrapper does not reliably declare (the header chain can leave
  `struct tm` incomplete). It now formats the RFC 1123 date by hand into a local
  `asyncws_tm` struct with the SDK's field layout.

All nine `.cpp` files plus `AsyncWebServerCrypto.c` compile clean with the core 4.0.0
toolchain (riscv32-esp-elf-g++ 15.2.0). The IDE build is the final word.
