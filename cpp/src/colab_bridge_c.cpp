#include "colabbridge/colab_bridge_c.h"
#include "colabbridge/colab_bridge.hpp"

#include <cstring>
#include <memory>
#include <string>

struct cb_client {
    std::unique_ptr<colabbridge::Client> impl;
};

namespace {

cb_status_t CopyToBuffer(const std::string& src, char* out_buf, size_t out_buf_size) {
    if (!out_buf || out_buf_size == 0) {
        return CB_ERR_INVALID_ARG;
    }
    if (src.size() + 1 > out_buf_size) {
        std::memcpy(out_buf, src.data(), out_buf_size - 1);
        out_buf[out_buf_size - 1] = '\0';
        return CB_ERR_BUFFER_TOO_SMALL;
    }
    std::memcpy(out_buf, src.data(), src.size());
    out_buf[src.size()] = '\0';
    return CB_OK;
}

} /* namespace */

extern "C" {

cb_client_t* cb_client_create(const char* base_url,
                              const char* api_key,
                              int timeout_ms,
                              int max_retries) {
    if (!base_url) {
        return nullptr;
    }
    try {
        colabbridge::ClientConfig cfg;
        cfg.base_url = base_url;
        cfg.api_key = api_key ? api_key : "";
        cfg.timeout_ms = timeout_ms > 0 ? timeout_ms : 15000;
        cfg.max_retries = max_retries >= 0 ? max_retries : 3;

        auto* handle = new cb_client();
        handle->impl = std::make_unique<colabbridge::Client>(cfg);
        return handle;
    } catch (...) {
        return nullptr;
    }
}

cb_client_t* cb_client_create_from_file(const char* config_path) {
    if (!config_path) {
        return nullptr;
    }
    try {
        auto* handle = new cb_client();
        handle->impl = std::make_unique<colabbridge::Client>(std::filesystem::path(config_path));
        return handle;
    } catch (...) {
        return nullptr;
    }
}

void cb_client_destroy(cb_client_t* client) {
    delete client;
}

cb_status_t cb_check_health(cb_client_t* client, char* out_buf, size_t out_buf_size) {
    if (!client || !client->impl) {
        return CB_ERR_INVALID_ARG;
    }
    try {
        auto resp = client->impl->CheckHealth();
        if (!resp.ok) {
            CopyToBuffer(resp.error.empty() ? resp.body : resp.error, out_buf, out_buf_size);
            return CB_ERR_NETWORK;
        }
        return CopyToBuffer(resp.body, out_buf, out_buf_size);
    } catch (...) {
        return CB_ERR_INTERNAL;
    }
}

cb_status_t cb_get_gpu_info(cb_client_t* client, char* out_buf, size_t out_buf_size) {
    if (!client || !client->impl) {
        return CB_ERR_INVALID_ARG;
    }
    try {
        auto info = client->impl->GetGpuInfo();
        if (!info.ok) {
            CopyToBuffer(info.error, out_buf, out_buf_size);
            return CB_ERR_NETWORK;
        }
        return CopyToBuffer(info.raw_json, out_buf, out_buf_size);
    } catch (...) {
        return CB_ERR_INTERNAL;
    }
}

cb_status_t cb_run_task(cb_client_t* client,
                        const char* task_name,
                        const char* payload_json,
                        char* out_buf,
                        size_t out_buf_size) {
    if (!client || !client->impl || !task_name) {
        return CB_ERR_INVALID_ARG;
    }
    try {
        std::string payload = payload_json ? payload_json : "{}";
        auto resp = client->impl->RunTask(task_name, payload);
        if (!resp.ok) {
            CopyToBuffer(resp.error.empty() ? resp.body : resp.error, out_buf, out_buf_size);
            return CB_ERR_NETWORK;
        }
        return CopyToBuffer(resp.body, out_buf, out_buf_size);
    } catch (...) {
        return CB_ERR_INTERNAL;
    }
}

cb_status_t cb_start_hot_reload(cb_client_t* client, const char* config_path) {
    if (!client || !client->impl || !config_path) {
        return CB_ERR_INVALID_ARG;
    }
    try {
        client->impl->StartHotReload(std::filesystem::path(config_path));
        return CB_OK;
    } catch (...) {
        return CB_ERR_INTERNAL;
    }
}

void cb_stop_hot_reload(cb_client_t* client) {
    if (client && client->impl) {
        client->impl->StopHotReload();
    }
}

const char* cb_version(void) {
    return "1.0.0";
}

} /* extern "C" */
