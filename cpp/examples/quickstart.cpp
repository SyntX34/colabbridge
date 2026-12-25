#include "colabbridge/colab_bridge.hpp"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    const std::string config_path = (argc > 1) ? argv[1] : "config.json";
    colabbridge::Client client(config_path);

    auto health = client.CheckHealth();
    std::cout << "Health (" << health.status_code << "): "
              << (health.ok ? health.body : health.error) << "\n";

    auto gpu = client.GetGpuInfo();
    if (gpu.ok) {
        std::cout << "GPU: " << gpu.name
                  << " | VRAM: " << gpu.used_vram_mb << "/" << gpu.total_vram_mb << " MB"
                  << " | Temp: " << gpu.temperature_c << " C\n";
    } else {
        std::cout << "GPU info failed: " << gpu.error << "\n";
    }

    auto task_resp = client.RunTask("echo", R"({"message":"hello from C++20"})");
    std::cout << "Task (" << task_resp.status_code << ", attempts=" << task_resp.attempts << "): "
              << (task_resp.ok ? task_resp.body : task_resp.error) << "\n";

    return task_resp.ok ? 0 : 1;
}
