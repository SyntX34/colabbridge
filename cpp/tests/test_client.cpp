#include "colabbridge/colab_bridge.hpp"
#include "colabbridge/colab_bridge_c.h"

#include <cassert>
#include <cstring>
#include <iostream>

int main() {
    colabbridge::ClientConfig cfg;
    cfg.base_url = "http://127.0.0.1:19999";
    cfg.api_key = "test-key";
    cfg.timeout_ms = 1000;
    cfg.max_retries = 1;
    cfg.retry_backoff_ms = 10;

    colabbridge::Client client(cfg);
    auto snapshot = client.GetConfig();
    assert(snapshot.base_url == "http://127.0.0.1:19999");
    assert(snapshot.api_key == "test-key");
    assert(snapshot.timeout_ms == 1000);
    assert(snapshot.max_retries == 1);

    /* Ensure invalid JSON payload fails cleanly without throwing. */
    auto bad_payload = client.RunTask("echo", "{not-json");
    assert(!bad_payload.ok);
    assert(!bad_payload.error.empty());

    /* Verify C ABI create/version/destroy cycle. */
    assert(std::strcmp(cb_version(), "1.0.0") == 0);
    cb_client_t* c_client = cb_client_create("http://127.0.0.1:19999", "test-key", 1000, 0);
    assert(c_client != nullptr);
    cb_client_destroy(c_client);

    /* Verify null argument handling. */
    assert(cb_client_create(nullptr, "k", 1000, 0) == nullptr);
    assert(cb_check_health(nullptr, nullptr, 0) == CB_ERR_INVALID_ARG);

    std::cout << "All ColabBridge C++ unit tests passed." << std::endl;
    return 0;
}
