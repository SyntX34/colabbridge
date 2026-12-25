#include "colabbridge/colab_bridge.hpp"

#include <chrono>
#include <fstream>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <sstream>
#include <thread>

namespace colabbridge {

namespace {

using json = nlohmann::json;

/* Splits a URL like https://host:port/prefix into scheme+host and base path. */
std::pair<std::string, std::string> SplitBaseUrl(const std::string& raw_url) {
    std::string url = raw_url;
    while (!url.empty() && url.back() == '/') {
        url.pop_back();
    }

    auto scheme_pos = url.find("://");
    size_t search_start = (scheme_pos == std::string::npos) ? 0 : scheme_pos + 3;
    auto path_pos = url.find('/', search_start);

    if (path_pos == std::string::npos) {
        return {url, ""};
    }
    return {url.substr(0, path_pos), url.substr(path_pos)};
}

std::string NormalizePath(const std::string& prefix, const std::string& path) {
    if (prefix.empty()) {
        return path;
    }
    if (!path.empty() && path.front() == '/') {
        return prefix + path;
    }
    return prefix + "/" + path;
}

ClientConfig ParseConfigJson(const json& data, const ClientConfig& fallback) {
    ClientConfig cfg = fallback;
    if (data.contains("base_url") && data["base_url"].is_string()) {
        cfg.base_url = data["base_url"].get<std::string>();
    }
    if (data.contains("api_key") && data["api_key"].is_string()) {
        cfg.api_key = data["api_key"].get<std::string>();
    }
    if (data.contains("timeout_ms") && data["timeout_ms"].is_number_integer()) {
        cfg.timeout_ms = data["timeout_ms"].get<int>();
    }
    if (data.contains("max_retries") && data["max_retries"].is_number_integer()) {
        cfg.max_retries = data["max_retries"].get<int>();
    }
    if (data.contains("retry_backoff_ms") && data["retry_backoff_ms"].is_number_integer()) {
        cfg.retry_backoff_ms = data["retry_backoff_ms"].get<int>();
    }
    if (data.contains("hot_reload") && data["hot_reload"].is_boolean()) {
        cfg.hot_reload = data["hot_reload"].get<bool>();
    }
    if (data.contains("reload_interval_ms") && data["reload_interval_ms"].is_number_integer()) {
        cfg.reload_interval_ms = data["reload_interval_ms"].get<int>();
    }
    return cfg;
}

} /* namespace */

Client::Client(ClientConfig config)
    : config_(std::move(config)) {
    StartQueueWorker();
}

Client::Client(const std::filesystem::path& config_path) {
    std::string err;
    LoadConfigFile(config_path, &err);
    StartQueueWorker();
    if (GetConfig().hot_reload) {
        StartHotReload(config_path);
    }
}

Client::~Client() {
    StopHotReload();
    StopQueueWorker();
}

bool Client::LoadConfigFile(const std::filesystem::path& config_path, std::string* error_out) {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        if (error_out) {
            *error_out = "Failed to open config file: " + config_path.string();
        }
        return false;
    }

    try {
        json data;
        file >> data;

        std::lock_guard<std::mutex> lock(config_mutex_);
        config_ = ParseConfigJson(data, config_);
        config_path_ = config_path;
        std::error_code ec;
        last_write_time_ = std::filesystem::last_write_time(config_path, ec);
        return true;
    } catch (const std::exception& ex) {
        if (error_out) {
            *error_out = std::string("Invalid config JSON: ") + ex.what();
        }
        return false;
    }
}

void Client::UpdateConfig(const ClientConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
}

ClientConfig Client::GetConfig() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

ApiResponse Client::CheckHealth() {
    return PerformRequest("GET", "/health", "");
}

GpuInfo Client::GetGpuInfo() {
    GpuInfo info;
    ApiResponse resp = PerformRequest("GET", "/gpu/info", "");
    info.raw_json = resp.body;

    if (!resp.ok) {
        info.error = resp.error.empty() ? ("HTTP " + std::to_string(resp.status_code)) : resp.error;
        return info;
    }

    try {
        auto data = json::parse(resp.body);
        if (data.contains("gpus") && data["gpus"].is_array() && !data["gpus"].empty()) {
            const auto& gpu = data["gpus"][0];
            info.name = gpu.value("name", "");
            info.total_vram_mb = gpu.value("total_vram_mb", int64_t{0});
            info.used_vram_mb = gpu.value("used_vram_mb", int64_t{0});
            info.temperature_c = gpu.value("temperature_c", 0);
        } else {
            info.name = data.value("name", "unknown");
            info.total_vram_mb = data.value("total_vram_mb", int64_t{0});
            info.used_vram_mb = data.value("used_vram_mb", int64_t{0});
            info.temperature_c = data.value("temperature_c", 0);
        }
        info.ok = true;
    } catch (const std::exception& ex) {
        info.error = std::string("Failed to parse GPU info JSON: ") + ex.what();
    }

    return info;
}

ApiResponse Client::RunTask(const std::string& task_name, const std::string& payload_json) {
    json payload;
    try {
        payload = json::parse(payload_json.empty() ? "{}" : payload_json);
    } catch (const std::exception& ex) {
        ApiResponse resp;
        resp.error = std::string("Invalid payload JSON: ") + ex.what();
        return resp;
    }

    json body = {
        {"task", task_name},
        {"payload", payload}
    };
    return PerformRequest("POST", "/task/run", body.dump());
}

std::future<ApiResponse> Client::EnqueueTask(std::string task_name, std::string payload_json) {
    QueuedJob job;
    job.task_name = std::move(task_name);
    job.payload_json = std::move(payload_json);
    auto future = job.promise.get_future();

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        job_queue_.push(std::move(job));
    }
    queue_cv_.notify_one();
    return future;
}

void Client::StartHotReload(const std::filesystem::path& config_path) {
    StopHotReload();
    {
        std::lock_guard<std::mutex> lock(config_mutex_);
        config_path_ = config_path;
        std::error_code ec;
        last_write_time_ = std::filesystem::last_write_time(config_path, ec);
    }
    stop_reload_ = false;
    reload_thread_ = std::thread(&Client::HotReloadLoop, this);
}

void Client::StopHotReload() {
    stop_reload_ = true;
    if (reload_thread_.joinable()) {
        reload_thread_.join();
    }
}

ApiResponse Client::PerformRequest(const std::string& method,
                                   const std::string& path,
                                   const std::string& json_body) {
    ApiResponse response;
    ClientConfig cfg = GetConfig();

    const int max_attempts = (cfg.max_retries < 0) ? 1 : (cfg.max_retries + 1);
    const auto [origin, prefix] = SplitBaseUrl(cfg.base_url);
    const std::string target_path = NormalizePath(prefix, path);

    httplib::Headers headers;
    if (!cfg.api_key.empty()) {
        headers.emplace("Authorization", "Bearer " + cfg.api_key);
    }

    for (int attempt = 1; attempt <= max_attempts; ++attempt) {
        response.attempts = attempt;
        try {
            httplib::Client cli(origin);

            int timeout_sec = (cfg.timeout_ms + 999) / 1000;
            if (timeout_sec < 1) {
                timeout_sec = 1;
            }
            cli.set_connection_timeout(timeout_sec, 0);
            cli.set_read_timeout(timeout_sec, 0);
            cli.set_write_timeout(timeout_sec, 0);
            cli.set_follow_location(true);

            httplib::Result res;
            if (method == "GET") {
                res = cli.Get(target_path, headers);
            } else {
                res = cli.Post(target_path, headers, json_body, "application/json");
            }

            if (res) {
                response.status_code = res->status;
                response.body = res->body;
                if (res->status >= 200 && res->status < 300) {
                    response.ok = true;
                    response.error.clear();
                    return response;
                }
                response.error = "HTTP status " + std::to_string(res->status);
                /* Avoid retrying client errors such as 400/401/403/404. */
                if (res->status >= 400 && res->status < 500) {
                    return response;
                }
            } else {
                response.error = httplib::to_string(res.error());
            }
        } catch (const std::exception& ex) {
            response.status_code = 0;
            response.error = std::string("Request failed: ") + ex.what();
            return response;
        }

        if (attempt < max_attempts && cfg.retry_backoff_ms > 0) {
            const int delay_ms = cfg.retry_backoff_ms * (1 << (attempt - 1));
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
        }
    }

    return response;
}

void Client::StartQueueWorker() {
    stop_queue_ = false;
    queue_thread_ = std::thread(&Client::QueueWorkerLoop, this);
}

void Client::StopQueueWorker() {
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        stop_queue_ = true;
    }
    queue_cv_.notify_all();
    if (queue_thread_.joinable()) {
        queue_thread_.join();
    }
}

void Client::QueueWorkerLoop() {
    while (true) {
        QueuedJob job;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_cv_.wait(lock, [this] {
                return stop_queue_ || !job_queue_.empty();
            });
            if (stop_queue_ && job_queue_.empty()) {
                return;
            }
            job = std::move(job_queue_.front());
            job_queue_.pop();
        }

        ApiResponse result = RunTask(job.task_name, job.payload_json);
        job.promise.set_value(std::move(result));
    }
}

void Client::HotReloadLoop() {
    while (!stop_reload_) {
        std::filesystem::path path_copy;
        std::filesystem::file_time_type prev_time;
        int interval_ms = 2000;

        {
            std::lock_guard<std::mutex> lock(config_mutex_);
            path_copy = config_path_;
            prev_time = last_write_time_;
            interval_ms = config_.reload_interval_ms > 200 ? config_.reload_interval_ms : 200;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
        if (stop_reload_ || path_copy.empty()) {
            continue;
        }

        std::error_code ec;
        auto current_time = std::filesystem::last_write_time(path_copy, ec);
        if (!ec && current_time != prev_time) {
            std::string err;
            LoadConfigFile(path_copy, &err);
        }
    }
}

} /* namespace colabbridge */
