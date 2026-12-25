#include "game.hpp"
#include <mudmux/comm.h>
#include <mudmux/mudmux.h>
#include <csignal>
#include <iostream>
#include <set>

static std::set<int> browsers;

void state(int slot, const std::string& data) {
    if (browsers.contains(slot)) sendText(slot, "@state " + data);
}

void sendText(int slot, const std::string& text) {
    std::string wire;
    for (char c : text) {
        if (c == '\n') wire += '\r';
        wire += c;
    }
    wire += "\r\n";
    comm_add_message(slot, wire.data(), wire.size());
}

int main(int argc, char** argv) try {
    // An abruptly disconnected peer must not terminate other sessions.
#ifdef SIGPIPE
    std::signal(SIGPIPE, SIG_IGN);
#endif
    int port = argc > 1 ? std::stoi(argv[1]) : 4000;
    if (port < 1024 || port > 65534) return 1;
    auto ws = std::to_string(port + 1);
    auto config = "transport:\n  console: false\n  accept:\n    - \"tcp://127.0.0.1:" +
        std::to_string(port) + "\"\n    - \"tcp://127.0.0.1:" + ws + "\"\n";
    std::cout << script("title", 4) << " | TCP " << port << " | WebSocket " << ws << std::endl;
    if (!mudmux_init(config.c_str())) return 1;
    mudmux_register_hook(HOOK_CONNECT, [](void* ctx, int slot, void* buf, size_t len) {
        std::string_view entry(static_cast<char*>(buf), len);
        if (entry.ends_with(":" + *static_cast<std::string*>(ctx))) {
            browsers.insert(slot);
            return comm_enable_websocket(nullptr) ? 0 : -1;
        }
        return 0;
    });
    mudmux_register_hook(HOOK_TRANSPORT_READY, [](void*, int slot, void*, size_t) {
        comm_set_line_input(slot, false);
        join(slot);
        return 0;
    });
    mudmux_register_hook(HOOK_MESSAGE_INBOUND, [](void*, int slot, void* buf, size_t len) {
        std::string line(static_cast<char*>(buf), len);
        std::erase_if(line, [](unsigned char c){return c < 32 || c > 126;});
        if (line == "quit") comm_close(nullptr, slot);
        else if (len > 256) sendText(slot,"Keep it under 256 characters.");
        else command(slot, line);
        return 0;
    });
    mudmux_register_hook(HOOK_MESSAGE_OUTBOUND, [](void*, int slot, void* buf, size_t len) {
        comm_buffered_write(slot, buf, len);
        return 0;
    });
    mudmux_register_hook(HOOK_DISCONNECT, [](void*, int slot, void*, size_t) {
        leave(slot);
        browsers.erase(slot);
        return 0;
    });
    std::signal(SIGINT, [](int){mudmux_shutdown();});
    int result = mudmux_run(&ws);
    mudmux_deinit();
    return result;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
