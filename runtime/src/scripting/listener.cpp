#include "scripting/listener.h"

#include "scripting/scripting_ctl.h"
#include "core/env.h"
#include "core/runtime.h"
#include "mods/mod_json.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <algorithm>
#include <system_error>
#include <thread>

#ifndef _WIN32
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace scripting_listener {
#ifndef NDEBUG
namespace {

std::atomic<bool> g_stop{false};
std::thread g_thread;
int g_listen = -1;
int g_port = 0;

constexpr int kPort0 = 47616;
constexpr int kPortCount = 32;

// A named session writes its own URL file so two games do not share one listener.
std::string url_filename() {
    const char* session = env::SESSION();
    if (!session || !*session || std::strcmp(session, "default") == 0) return "scripting.url";
    const size_t n = std::strlen(session);
    if (n > 32) return "scripting.url";
    for (size_t i = 0; i < n; i++) {
        const char c = session[i];
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                        c == '.' || c == '_' || c == '-';
        if (!ok || (i == 0 && (c == '.' || c == '_' || c == '-'))) return "scripting.url";
    }
    return std::string("scripting-") + session + ".url";
}

std::filesystem::path temp_dir() {
    std::filesystem::path dir = std::filesystem::temp_directory_path() / "nsmbu-recomp";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

int next_id() {
    static std::atomic<int> id{1};
    return id.fetch_add(1);
}

int timeout_for(const std::string& cmd) {
    if (cmd == "screenshot" || cmd == "picture") return 30000;
    if (cmd == "press" || cmd == "stick" || cmd == "rstick" || cmd == "touch" || cmd == "log") return 5000;
    if (cmd == "player_connect" || cmd == "player_disconnect") return 10000;
    return 10000;
}

std::string http_response(int status, const std::string& body) {
    const char* text = status == 200 ? "OK" : status == 400 ? "Bad Request" : status == 403 ? "Forbidden" : "Not Found";
    return "HTTP/1.1 " + std::to_string(status) + " " + text +
           "\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) +
           "\r\nConnection: close\r\n\r\n" + body;
}

bool host_ok(const std::string& host) {
    return host.rfind("127.0.0.1", 0) == 0 || host.rfind("localhost", 0) == 0 || host.rfind("[::1]", 0) == 0;
}

#ifndef _WIN32
void serve(int fd) {
    std::string buf;
    char chunk[4096];
    while (buf.find("\r\n\r\n") == std::string::npos && buf.size() < 16384) {
        ssize_t n = ::read(fd, chunk, sizeof chunk);
        if (n <= 0) {
            ::close(fd);
            return;
        }
        buf.append(chunk, chunk + n);
    }
    const auto hdr_end = buf.find("\r\n\r\n");
    if (hdr_end == std::string::npos) {
        ::close(fd);
        return;
    }
    const std::string head = buf.substr(0, hdr_end);
    std::string body = buf.substr(hdr_end + 4);
    size_t length = 0;
    std::string host;
    std::string method, target;
    {
        const auto line_end = head.find("\r\n");
        const std::string req = head.substr(0, line_end);
        const auto sp1 = req.find(' ');
        const auto sp2 = sp1 == std::string::npos ? std::string::npos : req.find(' ', sp1 + 1);
        if (sp1 != std::string::npos) {
            method = req.substr(0, sp1);
            target = sp2 == std::string::npos ? req.substr(sp1 + 1) : req.substr(sp1 + 1, sp2 - sp1 - 1);
        }
    }
    size_t pos = 0;
    while (pos < head.size()) {
        auto nl = head.find("\r\n", pos);
        if (nl == std::string::npos) nl = head.size();
        const std::string line = head.substr(pos, nl - pos);
        const auto colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 1);
            while (!val.empty() && val[0] == ' ') val.erase(val.begin());
            for (char& c : key)
                if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
            if (key == "content-length") length = size_t(std::strtoul(val.c_str(), nullptr, 10));
            else if (key == "host") host = val;
        }
        if (nl == head.size()) break;
        pos = nl + 2;
    }
    if (length > (1 << 20)) length = 0;
    while (body.size() < length) {
        ssize_t n = ::read(fd, chunk, sizeof chunk);
        if (n <= 0) break;
        body.append(chunk, chunk + n);
    }
    body.resize(std::min(body.size(), length));
    std::string out;
    if (method != "POST" || target != "/cmd")
        out = http_response(404, "{\"ok\":false,\"error\":\"not found\"}");
    else if (!host_ok(host))
        out = http_response(403, "{\"ok\":false,\"error\":\"host\"}");
    else {
        try {
            mods::json::Value msg = mods::json::parse(body);
            if (msg.type != mods::json::Value::Object) throw std::runtime_error("expected object");
            const std::string cmd = msg.get("cmd").string();
            if (cmd.empty()) throw std::runtime_error("missing cmd");
            msg.object["id"] = next_id();
            out = http_response(200, scripting_ctl::exchange(mods::json::dump(msg), timeout_for(cmd)));
        } catch (const std::exception& e) {
            out = http_response(400, std::string("{\"ok\":false,\"error\":\"") + e.what() + "\"}");
        }
    }
    size_t off = 0;
    while (off < out.size()) {
        ssize_t n = ::write(fd, out.data() + off, out.size() - off);
        if (n <= 0) break;
        off += size_t(n);
    }
    ::close(fd);
}

#endif

void thread_main() {
#ifndef _WIN32
    g_listen = ::socket(AF_INET, SOCK_STREAM, 0);
    if (g_listen < 0) {
        LOG("[scripting] socket failed");
        return;
    }
    int opt = 1;
    setsockopt(g_listen, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    g_port = 0;
    for (int port = kPort0; port < kPort0 + kPortCount; port++) {
        addr.sin_port = htons(uint16_t(port));
        if (::bind(g_listen, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0) {
            g_port = port;
            break;
        }
    }
    if (!g_port || ::listen(g_listen, 4) < 0) {
        LOG("[scripting] bind failed");
        ::close(g_listen);
        g_listen = -1;
        return;
    }
    {
        const std::string file = url_filename();
        std::ofstream url((temp_dir() / file).string(), std::ios::trunc);
        url << "http://127.0.0.1:" << g_port << "/cmd\n";
    }
    LOG("[scripting] %s http://127.0.0.1:%d/cmd", url_filename().c_str(), g_port);
    while (!g_stop.load()) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(g_listen, &fds);
        timeval tv{0, 200000};
        int r = ::select(g_listen + 1, &fds, nullptr, nullptr, &tv);
        if (r <= 0) continue;
        int fd = ::accept(g_listen, nullptr, nullptr);
        if (fd < 0) continue;
        serve(fd);
    }
    ::close(g_listen);
    g_listen = -1;
#else
    LOG("[scripting] the command listener is not implemented on Windows");
#endif
}

}

void start() {
    if (g_thread.joinable()) return;
    g_stop.store(false);
    g_thread = std::thread(thread_main);
}

void stop() {
    g_stop.store(true);
#ifndef _WIN32
    if (g_listen >= 0) ::shutdown(g_listen, SHUT_RDWR);
#endif
    if (g_thread.joinable()) g_thread.join();
}

#else
void start() {}
void stop() {}
#endif

}
