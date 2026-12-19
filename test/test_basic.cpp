// This serves as simple build test as well as memory/ub checking if asan and ubsan is enabled.
#include <cassert>
#include <cstdio>
#include <thread>
#include <wswrap.hpp>
#include "base.hpp"

#ifndef __EMSCRIPTEN__ // we can not run WebSocket server in wasm
#include <websocketpp/server.hpp>
#include <websocketpp/config/asio_no_tls.hpp>

typedef websocketpp::server<websocketpp::config::asio> Server;

namespace {
class PingServer final : public test::PingServerBase<Server> {
public:
    explicit PingServer(const uint16_t preferredPort, const uint16_t maxPort = 0)
        : PingServerBase(preferredPort, maxPort)
    {}
};
}
#endif // ndef __EMSCRIPTEN__

int main(int, char**)
{
#ifndef __EMSCRIPTEN__ // we can not run WebSocket server in wasm
    printf("Starting server...\n");
    PingServer server{5000, 5009};
    std::thread serverThread(&PingServer::run, &server);
    const auto port = server.wait_listening();
#else // !ndef __EMSCRIPTEN__
    const uint16_t port = 5000;
#endif // ndef __EMSCRIPTEN__

    // Test connection failure
    const auto failureResult = test::testFailing("ws://localhost:" + std::to_string(port + 1));

    // Test successful connection, sending and receiving
    const auto successResult = test::testSuccess("ws://localhost:" + std::to_string(port), [&] {
#ifndef __EMSCRIPTEN__
        server.close_all(websocketpp::close::status::normal, "done");
        return true;
#else
        return false;
#endif
    });

    // Shut down
#ifndef __EMSCRIPTEN__ // we did not start the server in wasm
    if (server.is_listening()) {
        printf("Stopping server...\n");
        server.stop();
    }
    assert(!server.is_listening());
    serverThread.join();
#endif // ndef __EMSCRIPTEN__

    // Check result
    if (!successResult.check()) return 1;
    if (!failureResult.check()) return 1;
    printf("SUCCESS\n");
    return 0;
}
