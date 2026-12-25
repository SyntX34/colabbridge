#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
  #if defined(COLABBRIDGE_EXPORTS)
    #define COLABBRIDGE_API __declspec(dllexport)
  #else
    #define COLABBRIDGE_API __declspec(dllimport)
  #endif
#else
  #define COLABBRIDGE_API __attribute__((visibility("default")))
#endif

namespace colabbridge {

/* Client connection and retry settings loaded from config.json or code. */
struct ClientConfig {
    std::string base_url = "http://127.0.0.1:8000";
    std::string api_key;
    int timeout_ms = 15000;
    int max_retries = 3;
    int retry_backoff_ms = 500;
    bool hot_reload = true;
    int reload_interval_ms = 2000;
};

/* Response returned by HTTP operations against the remote GPU worker. */
struct ApiResponse {
    bool ok = false;
    int status_code = 0;
    std::string body;
    std::string error;
    int attempts = 0;
};

/* Parsed GPU telemetry from the worker's /gpu/info endpoint. */
struct GpuInfo {
    bool ok = false;
    std::string name;
    int64_t total_vram_mb = 0;
    int64_t used_vram_mb = 0;
    int temperature_c = 0;
    std::string raw_json;
    std::string error;
};

/* Thread-safe client for communicating with a remote ColabBridge Python worker. */
class COLABBRIDGE_API Client {
public:
    explicit Client(ClientConfig config);
    explicit Client(const std::filesystem::path& config_path);
    ~Client();

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    Client(Client&&) = delete;
    Client& operator=(Client&&) = delete;

    /* Loads client settings from a JSON file and replaces the active config. */
    bool LoadConfigFile(const std::filesystem::path& config_path, std::string* error_out = nullptr);

    /* Updates the active configuration in a thread-safe way. */
    void UpdateConfig(const ClientConfig& config);

    /* Returns a snapshot of the current configuration. */
    ClientConfig GetConfig() const;

    /* Calls GET /health on the remote worker. */
    ApiResponse CheckHealth();

    /* Calls GET /gpu/info and parses the first GPU entry when available. */
    GpuInfo GetGpuInfo();

    /* Calls POST /task/run synchronously with retry and exponential backoff. */
    ApiResponse RunTask(const std::string& task_name, const std::string& payload_json = "{}");

    /* Enqueues a task on the internal background worker thread. */
    std::future<ApiResponse> EnqueueTask(std::string task_name, std::string payload_json = "{}");

    /* Starts polling the configured JSON file for URL/API key updates. */
    void StartHotReload(const std::filesystem::path& config_path);

    /* Stops the background hot-reload polling thread. */
    void StopHotReload();

private:
    struct QueuedJob {
        std::string task_name;
        std::string payload_json;
        std::promise<ApiResponse> promise;
    };

    ApiResponse PerformRequest(const std::string& method,
                               const std::string& path,
                               const std::string& json_body);
    void StartQueueWorker();
    void StopQueueWorker();
    void QueueWorkerLoop();
    void HotReloadLoop();

    mutable std::mutex config_mutex_;
    ClientConfig config_;

    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    std::queue<QueuedJob> job_queue_;
    std::atomic<bool> stop_queue_{false};
    std::thread queue_thread_;

    std::filesystem::path config_path_;
    std::filesystem::file_time_type last_write_time_{};
    std::atomic<bool> stop_reload_{false};
    std::thread reload_thread_;
};

} /* namespace colabbridge */
