// This serves as simple build test as well as memory/ub checking if asan and ubsan is enabled.
#include <cassert>
#include <cstdio>
#include <thread>
#include <wswrap.hpp>
#include "base.hpp"

#ifndef __EMSCRIPTEN__ // we can not run WebSocket server in wasm
#include <websocketpp/server.hpp>
#include <websocketpp/config/asio.hpp>

typedef websocketpp::server<websocketpp::config::asio_tls> Server;
typedef websocketpp::lib::shared_ptr<asio::ssl::context> context_ptr;

namespace {
class TLSPingServer final : public test::PingServerBase<Server> {
public:
    explicit TLSPingServer(const std::string& certFile, const std::string& keyFile,
            const uint16_t preferredPort, const uint16_t maxPort = 0)
        : PingServerBase(preferredPort, maxPort)
    {
        server.set_tls_init_handler([certFile, keyFile](const websocketpp::connection_hdl&)
        {
            auto ctx = websocketpp::lib::make_shared<asio::ssl::context>(asio::ssl::context::sslv23);
            /*
            openssl req -nodes -x509 -days 3650 -sha256 -newkey rsa:3072 \
                -keyout .../key.pem -out .../cert.pem \
                -subj "/CN=localhost" \
                -addext "subjectAltName=DNS:localhost"
            */
            ctx->use_certificate_chain_file(certFile);
            ctx->use_private_key_file(keyFile, asio::ssl::context::pem);
            #if 0
            /*
            openssl dhparam -out .../dh.pem 2048
            */
            ctx->use_tmp_dh_file("test/dh.pem");
            #endif
            return ctx;
        });
    }

private:
    std::string private_key_pem;
    std::string public_key_pem;
};
}
#endif // ndef __EMSCRIPTEN__

static bool runTest(const bool expectSuccess, const std::string& host, const uint16_t portOffset,
        const std::string& certFile, const std::string& keyFile, const std::string& certStore)
{
    static int subtest = 0;
    subtest++;
    printf("Subtest %d: expect %s\n", subtest, expectSuccess ? "success" : "failure");
#ifndef __EMSCRIPTEN__ // we can not run WebSocket server in wasm
    printf("Starting server...\n");
    TLSPingServer server{certFile, keyFile, 5100, 5109};
    std::thread serverThread(&TLSPingServer::run, &server);
    const auto port = server.wait_listening();
#else // !ndef __EMSCRIPTEN__
    const uint16_t port = 5100;
#endif // ndef __EMSCRIPTEN__

    test::FailureResult failureResult;
    test::SuccessResult successResult;

    const std::string uri = std::string("wss://") + host + ":" + std::to_string(port + portOffset);
    if (expectSuccess) {
        // Test successful connection, sending and receiving
        successResult = test::testSuccess(uri, [&] {
    #ifndef __EMSCRIPTEN__
            server.close_all(websocketpp::close::status::normal, "done");
            return true;
    #else
            return false;
    #endif
        }, certStore);
    } else {
        // Test connection failure
        failureResult = test::testFailing(uri, certStore);
    }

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
    if (expectSuccess && !successResult.check()) return false;
    if (!expectSuccess && !failureResult.check()) return false;
    return true;
}

int main(int, char**)
{
    const std::string goodCert = "cert.pem";
    const std::string goodKey = "key.pem";
    const std::string badCert = "bad-cert.pem";
    const std::string badKey = "bad-key.pem";

    if (!runTest(false, "localhost", 1, goodCert, goodKey, goodCert))
        return 1;
    if (!runTest(true, "localhost", 0, goodCert, goodKey, goodCert))
        return 1;
    if (!runTest(false, "localhost", 0, goodCert, goodKey, badCert))
        return 1;
    if (!runTest(false, "localhost", 0, badCert, badKey, badCert))
        return 1;

    printf("SUCCESS\n");
    return 0;
}
