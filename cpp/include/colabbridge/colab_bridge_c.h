#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
  #if defined(COLABBRIDGE_EXPORTS)
    #define COLABBRIDGE_C_API __declspec(dllexport)
  #else
    #define COLABBRIDGE_C_API __declspec(dllimport)
  #endif
#else
  #define COLABBRIDGE_C_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque handle representing a ColabBridge client instance. */
typedef struct cb_client cb_client_t;

/* Status codes returned by the stable C ABI functions. */
typedef enum cb_status {
    CB_OK = 0,
    CB_ERR_INVALID_ARG = 1,
    CB_ERR_CONFIG = 2,
    CB_ERR_NETWORK = 3,
    CB_ERR_BUFFER_TOO_SMALL = 4,
    CB_ERR_INTERNAL = 5
} cb_status_t;

/* Creates a client from explicit connection parameters. */
COLABBRIDGE_C_API cb_client_t* cb_client_create(
    const char* base_url,
    const char* api_key,
    int timeout_ms,
    int max_retries);

/* Creates a client from a config.json file path. */
COLABBRIDGE_C_API cb_client_t* cb_client_create_from_file(const char* config_path);

/* Destroys a client created with cb_client_create*. */
COLABBRIDGE_C_API void cb_client_destroy(cb_client_t* client);

/* Checks GET /health and writes the JSON response into out_buf. */
COLABBRIDGE_C_API cb_status_t cb_check_health(
    cb_client_t* client,
    char* out_buf,
    size_t out_buf_size);

/* Fetches GET /gpu/info and writes the JSON response into out_buf. */
COLABBRIDGE_C_API cb_status_t cb_get_gpu_info(
    cb_client_t* client,
    char* out_buf,
    size_t out_buf_size);

/* Runs POST /task/run synchronously and writes the response body into out_buf. */
COLABBRIDGE_C_API cb_status_t cb_run_task(
    cb_client_t* client,
    const char* task_name,
    const char* payload_json,
    char* out_buf,
    size_t out_buf_size);

/* Starts hot-reloading the specified config.json file. */
COLABBRIDGE_C_API cb_status_t cb_start_hot_reload(
    cb_client_t* client,
    const char* config_path);

/* Stops hot-reloading if active. */
COLABBRIDGE_C_API void cb_stop_hot_reload(cb_client_t* client);

/* Returns the library version string. */
COLABBRIDGE_C_API const char* cb_version(void);

#ifdef __cplusplus
}
#endif
