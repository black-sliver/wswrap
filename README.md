# wswrap

Wrapper around [zaphoyd/websocketpp](https://github.com/zaphoyd/websocketpp)
and [black-sliver/wsjs](https://github.com/black-sliver/wsjs) that allows easy
WebSocket client use for C++ in desktop and browser (Emscripten) context.

## How to use

* Recursive add submodule to your project or dump contents of the "full source"
    * get the source with `git clone --recurse-submodules https://github.com/black-sliver/wswrap.git`
    * or add it as submodule with `git submodule add https://github.com/black-sliver/wswrap.git; git submodule update --init --recursive`
* See [test/](./test) or [black-sliver/apclientpp/test/](https://github.com/black-sliver/apclientpp/tree/main/test)
  for example CMake usage with FetchContent
* For desktop add [asio](https://github.com/chriskohlhoff/asio) or boost::asio to include paths
* For desktop define ASIO_STANDALONE when not using boost
* For desktop add [websocketpp](https://github.com/zaphoyd/websocketpp) to include paths
* Not all websocketpp versions are compatible to all asio versions.
    * Check CMake test, meson build or [try those](https://github.com/black-sliver/ap-soeclient/tree/master/subprojects) (download repo as zip and extract).
* For desktop with SSL support, link against OpenSSL (libssl and libcrypto), or `#define WSWRAP_NO_SSL` to disable SSL support
  * When using OpenSSL 4.x, use asio >= 1.16.1 and define `ASIO_SSL_RFC2818_VERIFICATION_HPP` to skip compiling that code (or patch `rfc2818_verification.ipp` for OpenSSL 4.x support).
* For desktop with compression support, link against zlib (libz), or `#define WSRWAP_NO_COMPRESSION` to disable compression support
* Include wswrap.hpp - it's header-only
* For browser
    * events will fire from js event loop
* For desktop
    * use `::run` or `::poll` on the socket for communication to occur/events to fire
* On Windows
    * you may have to `#define ASIO_NO_WIN32_LEAN_AND_MEAN` (standalone) or `BOOST_ASIO_NO_WIN32_LEAN_AND_MEAN` (boost)
      before including wswrap.hpp, move wswrap include before windows.h and define `_WIN32_WINNT` globally.
    * link against ws2_32
    * when using SSL, also link against crypt32

## API

```cpp
WS::WS(const std::string& uri, onopen_handler hopen,
       onclose_handler hclose, onmessage_handler hmessage, onerror_handler herror=nullptr,
       const std::string& cert_store="", const ValidationMode validation_mode=ValidationMode::AUTO);
```

Constructor will start connecting and at some point the object fires
* `hopen()` once the connection is established
* `hclose()` once the connection is closed or failed
* `hmessage(const std::string& msg)` when a message was received
* `herror()` when an error happened

`~WS()`

Destructor will close the socket.

By default, this can't be run from a callback (onerror, onclose, onmessage), but you can `#define WSWRAP_ASYNC_CLEANUP`
to have it create a detached thread for the cleanup.

`bool/void send(const std::string& data);`

Send data on the WebSocket. Defaults to send_text.

`bool/void send_text(const std::string& data);`

Send data as text frame on the WebSocket.

`bool/void send_binary(const std::string& data);`

Send data as binary frame on the WebSocket.

`bool poll();`

* Desktop: handle queued incoming and outgoing data, callbacks are fired from here.
* Browser: no-op

`size_t run();`

* Desktop: poll() until the socket is closed, you can call stop() to close it.
* Browser: no-op; use `#ifdef __EMSCRIPTEN__` to decide if ::run() is usable.

### Running Tests

```sh
mkdir build
cd build
cmake .. -DWSWRAP_BUILD_TESTING=ON
cmake --build .
ctest
```
or
```sh
meson setup build -Dasio_standalone=enabled -Dfetch_asio=enabled -Dfetch_websocketpp=enabled
meson test -C build
```

### Changes

See [CHANGELOG.md](CHANGELOG.md).
