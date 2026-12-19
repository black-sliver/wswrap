#pragma once

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>

#ifndef __EMSCRIPTEN__ // we can not run WebSocket server in wasm
#include <websocketpp/server.hpp>
#endif

#define usleep(usec) std::this_thread::sleep_for(std::chrono::microseconds(usec))

namespace test {

#ifndef __EMSCRIPTEN__ // we can not run WebSocket server in wasm
template<class Server>
class PingServerBase {
public:
    explicit PingServerBase(const uint16_t preferredPort, const uint16_t maxPort=0)
        : port(preferredPort), maxPort(maxPort == 0 ? preferredPort : maxPort)
    {
        server.set_error_channels(websocketpp::log::elevel::fatal);
        server.set_access_channels(websocketpp::log::alevel::none);
        server.init_asio();

        server.set_open_handler([this](const websocketpp::connection_hdl& hdl){
            on_open(hdl);
        });

        server.set_message_handler([this](const websocketpp::connection_hdl& hdl, const typename Server::message_ptr& msg){
            on_message(hdl, msg);
        });
    }

    ~PingServerBase()
    {
        try {
            if (running)
                stop();
        } catch (...) {}
    }

    void run()
    {
        running = true;
        while (true) {
            try {
                server.listen(port);
                break;
            } catch (const websocketpp::exception&) {
                if (port == maxPort || port == std::numeric_limits<uint16_t>::max())
                    throw;
                port += 1;
            }
        }
        server.start_accept();
        server.run(); // this runs until listening is stopped and all connections are closed
        printf("Server: done\n");
    }

    void close_all(const websocketpp::close::status::value reason, const char* message)
    {
        // FIXME: this is unsafe, because it doesn't run on the ASIO thread, but it works for the test.
        for (const auto& hdl: connections) {
            printf("Server: closing connection ...");
            try {
                server.close(hdl, reason, message);
                printf(" OK\n");
            } catch (...) {
                // ignore
                printf(" ignore\n");
            }
        }
        connections.clear();
    }

    void stop()
    {
        server.stop_listening();
        close_all(websocketpp::close::status::going_away, "Going away");
        connections.clear();
        running = false;
    }

    bool is_listening() const
    {
        return server.is_listening();
    }

    uint16_t get_port() const
    {
        return port;
    }

    uint16_t wait_listening(const int timeoutMs = 20) const
    {
        for (int i = 0; i < timeoutMs; i+=2) {
            if (server.is_listening())
                break;
            usleep(2000);
        }
        if (!server.is_listening())
            throw std::runtime_error("Timeout starting server");
        const auto res = get_port();
        printf("Server: listening on %d\n", static_cast<int>(res));
        return res;
    }

protected:
    Server server;
    uint16_t port;
    uint16_t maxPort;
    bool running = false;
    std::vector<websocketpp::connection_hdl> connections;

    void on_open(const websocketpp::connection_hdl& hdl)
    {
        connections.emplace_back(hdl);
    }

    void on_message(const websocketpp::connection_hdl& hdl, const typename Server::message_ptr& msg)
    {
        server.send(hdl, msg->get_payload(), msg->get_opcode());
    }
};
#endif

struct FailureResult {
    bool unexpectedConnect = false;
    bool expectedFailure = false;

    bool check() const
    {
        if (unexpectedConnect) {
            fprintf(stderr, "FAIL: Connected on connection that should've failed\n");
        } else if (!expectedFailure) {
            fprintf(stderr, "FAIL: Did not receive error on failed connect\n");
        } else {
            return true;
        }
        return false;
    }
};

struct SuccessResult {
    bool connected = false;
    bool error = false;
    bool pong = false;
    bool closed = false;

    bool check() const
    {
        if (!connected) {
            fprintf(stderr, "FAIL: Could not connect socket\n");
        } else if (error) {
            fprintf(stderr, "FAIL: Received an error\n");
        } else if (!pong) {
            fprintf(stderr, "FAIL: Did not receive pong\n");
        } else if (!closed) {
            fprintf(stderr, "FAIL: Did not receive close\n");
        } else {
            return true;
        }
        return false;
    }
};

inline FailureResult testFailing(const std::string& uri, const std::string& certStore = "")
{
    FailureResult res;
    printf("Starting client for %s...\n", uri.c_str());
    wswrap::WS ws{
        uri,
        [&res]() {
            res.unexpectedConnect = true;
        },
        []() {
        },
        [](const std::string&) {
        },
        [&res](const std::string&) {
            res.expectedFailure = true;
        },
        certStore,
        wswrap::WS::ValidationMode::VALIDATE,
    };
    for (int i = 0; i < 1000; ++i) {
        ws.poll();
        if (res.expectedFailure || res.unexpectedConnect)
            break;
        usleep(1000);
    }

    printf("Stopping client...\n");
    return res;
}

typedef std::function<bool()> DoneFunc;

inline SuccessResult testSuccess(const std::string& uri, const DoneFunc& done, const std::string& certStore = "")
{
    SuccessResult res;
    printf("Starting client for %s...\n", uri.c_str());
    wswrap::WS ws{
        uri,
        [&res, &ws]() {
            res.connected = true;
            ws.send_text("ping");
        },
        [&res]() {
            printf("Connection closed\n");
            res.closed = true;
        },
        [&res](const std::string& msg) {
            if (res.connected && msg == "ping") {
                res.pong = true;
            }
        },
        [&res](const std::string& msg) {
            printf("Error: %s\n", msg.c_str());
            res.error = true;
        },
        certStore,
        wswrap::WS::ValidationMode::VALIDATE,
    };
    for (int i = 0; i < 1000; ++i) {
        ws.poll();
        if (res.closed)
            break;
        if (res.pong) {
            if (!done()) { // try to trigger disconnect
                break; // TODO: ignore res.closed in case of Emscripten where we don't control the server
            }
        }
        usleep(1000);
    }

    printf("Stopping client...\n");
    ws.stop();
    return res;
}

}
