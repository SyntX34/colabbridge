# Third-Party Dependencies

ColabBridge builds on or fetches the following open-source projects:

| Component | License | Source | Usage |
| --------- | ------- | ------ | ----- |
| `cpp-httplib` | MIT | https://github.com/yhirose/cpp-httplib | C++ HTTP client and local gateway server (via CMake `FetchContent`) |
| `nlohmann/json` | MIT | https://github.com/nlohmann/json | JSON serialization/deserialization in C++20 (via CMake `FetchContent`) |
| `FastAPI` | MIT | https://github.com/fastapi/fastapi | Python GPU worker HTTP API framework |
| `Uvicorn` | BSD-3-Clause | https://github.com/encode/uvicorn | ASGI server running the FastAPI worker |
| `python-dotenv` | BSD-3-Clause | https://github.com/theskumar/python-dotenv | Loads environment variables from `.env` |
| `Inno Setup` | Inno Setup License | https://jrsoftware.org/isinfo.php | Compiles the Windows installer (`ColabBridge-Setup.exe`) |
