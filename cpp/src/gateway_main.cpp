#include "colabbridge/colab_bridge.hpp"

#include <csignal>
#include <cstdlib>
#include <httplib.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>

namespace {

using json = nlohmann::json;
httplib::Server* g_server = nullptr;

void HandleSignal(int) {
    if (g_server) {
        g_server->stop();
    }
}

std::string GetArgValue(int argc, char* argv[], const std::string& flag, const std::string& fallback) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == flag) {
            return argv[i + 1];
        }
    }
    return fallback;
}

} /* namespace */

int main(int argc, char* argv[]) {
    const std::string config_path = GetArgValue(argc, argv, "--config", "config.json");
    const std::string host = GetArgValue(argc, argv, "--host", "127.0.0.1");
    const int port = std::atoi(GetArgValue(argc, argv, "--port", "8787").c_str());

    colabbridge::Client client(config_path);
    httplib::Server server;
    g_server = &server;

    std::signal(SIGINT, HandleSignal);
    std::signal(SIGTERM, HandleSignal);

    server.Get("/health", [&client](const httplib::Request&, httplib::Response& res) {
        auto resp = client.CheckHealth();
        res.status = resp.ok ? 200 : (resp.status_code > 0 ? resp.status_code : 502);
        res.set_content(resp.ok ? resp.body : json{{"ok", false}, {"error", resp.error}}.dump(),
                        "application/json");
    });

    server.Get("/gpu/info", [&client](const httplib::Request&, httplib::Response& res) {
        auto info = client.GetGpuInfo();
        res.status = info.ok ? 200 : 502;
        res.set_content(info.ok ? info.raw_json : json{{"ok", false}, {"error", info.error}}.dump(),
                        "application/json");
    });

    server.Post("/task/run", [&client](const httplib::Request& req, httplib::Response& res) {
        try {
            auto parsed = json::parse(req.body);
            std::string task = parsed.value("task", "");
            std::string payload = parsed.contains("payload") ? parsed["payload"].dump() : "{}";
            if (task.empty()) {
                res.status = 400;
                res.set_content(json{{"ok", false}, {"error", "Missing 'task' field"}}.dump(),
                                "application/json");
                return;
            }
            auto resp = client.RunTask(task, payload);
            res.status = resp.ok ? 200 : (resp.status_code > 0 ? resp.status_code : 502);
            res.set_content(resp.ok ? resp.body : json{{"ok", false}, {"error", resp.error}}.dump(),
                            "application/json");
        } catch (const std::exception& ex) {
            res.status = 400;
            res.set_content(json{{"ok", false}, {"error", ex.what()}}.dump(),
                            "application/json");
        }
    });

    std::cout << "ColabBridge gateway listening on http://" << host << ":" << port
              << " (config: " << config_path << ")" << std::endl;

    if (!server.listen(host, port)) {
        std::cerr << "Failed to bind gateway on " << host << ":" << port << std::endl;
        return 1;
    }

    return 0;
}
