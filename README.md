<div align="center">
  <img src="assets/logo.svg" alt="ColabBridge Logo" width="96" height="96" />
  <h1>ColabBridge</h1>
  <p><strong>Connect C++20, C#, Python, and Rust apps to remote GPU workers over a unified C++20 API, stable C ABI (<code>.dll</code>/<code>.so</code>/<code>.dylib</code>), and optional local HTTP gateway.</strong></p>

  <p>
    <a href="https://github.com/SyntX34/colabbridge/actions/workflows/ci-cpp.yml"><img src="https://github.com/SyntX34/colabbridge/actions/workflows/ci-cpp.yml/badge.svg" alt="CI C++20" /></a>
    <a href="https://github.com/SyntX34/colabbridge/actions/workflows/ci-python.yml"><img src="https://github.com/SyntX34/colabbridge/actions/workflows/ci-python.yml/badge.svg" alt="CI Python" /></a>
    <a href="https://github.com/SyntX34/colabbridge/releases"><img src="https://img.shields.io/github/v/release/SyntX34/colabbridge?label=release" alt="Release" /></a>
    <a href="https://github.com/SyntX34/colabbridge/releases"><img src="https://img.shields.io/github/downloads/SyntX34/colabbridge/total?label=downloads" alt="Downloads" /></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT" /></a>
  </p>

  <p>
    <strong>Languages:</strong>
    <a href="#english-en">EN</a> ·
    <a href="#русский-ru">RU</a> ·
    <a href="#español-es">ES</a> ·
    <a href="#français-fr">FR</a> ·
    <a href="#deutsch-de">DE</a> ·
    <a href="#dansk-da">DA</a> ·
    <a href="#português-pt">PT</a> ·
    <a href="#日本語-ja">JA</a> ·
    <a href="#中文-zh">ZH</a>
  </p>
</div>

```text
+-----------------------------------+         HTTPS Tunnel          +--------------------------------+
|  Local App / Game / Tool          |   (Cloudflare / ngrok / LAN)  |  Remote GPU Machine            |
|  - C++20 API (colabbridge::Client)| ----------------------------> |  - FastAPI + Uvicorn           |
|  - C ABI (.dll / .so / .dylib)    |   Bearer API_KEY + JSON       |    /health                     |
|  - Local Gateway (127.0.0.1:8787) | <---------------------------- |    /gpu/info  (nvidia-smi)     |
|                                   |                               |    /task/run  (handlers/*.py)  |
+-----------------------------------+                               +--------------------------------+
```

### Configuration (`config.json`)

| Key | Type | Default | Description |
| --- | ---- | ------- | ----------- |
| `base_url` | string | `http://127.0.0.1:8000` | Remote worker or tunnel URL |
| `api_key` | string | `""` | Bearer token matching worker `API_KEY` |
| `timeout_ms` | int | `15000` | Request timeout in milliseconds |
| `max_retries` | int | `3` | Retry count on transient/5xx failures |
| `retry_backoff_ms` | int | `500` | Initial exponential backoff delay |
| `hot_reload` | bool | `true` | Automatically reload `config.json` on change |
| `reload_interval_ms` | int | `2000` | File polling interval for hot-reload |

### C++20 API Snippet

```cpp
#include "colabbridge/colab_bridge.hpp"
#include <iostream>

int main() {
    colabbridge::Client client("config.json");
    auto gpu = client.GetGpuInfo();
    if (gpu.ok) {
        std::cout << gpu.name << " (" << gpu.used_vram_mb << "/" << gpu.total_vram_mb << " MB)\n";
    }
    auto res = client.RunTask("echo", R"({"message":"hello GPU"})");
    std::cout << (res.ok ? res.body : res.error) << "\n";
}
```

---

## English (EN)

ColabBridge lets developers run a lightweight FastAPI GPU worker on Google Colab (A100 80 GB / G4 96 GB), RunPod, or any self-hosted NVIDIA machine and connect local software through a C++20 API, a stable C ABI (`.dll`/`.so`/`.dylib`), or the `colabbridge_gateway` localhost daemon.

- **What you can do:** Offload AI inference, image/video processing, batch compute, embeddings, and custom Python scripts to a remote GPU while keeping your app native and lightweight.
- **Where to use:** C++ desktop apps, game tools/mods, C# (`P/Invoke`), Rust/Go FFI apps, or any app that can send local HTTP requests to `127.0.0.1:8787`.
- **How to use:**
  1. Clone `https://github.com/SyntX34/colabbridge.git` and enter `colabbridge`.
  2. Start the worker: open `notebooks/ColabBridge_Quickstart.ipynb` on Colab, or run `cp .env.example .env && pip install -r requirements.txt && python worker.py` inside `python/`.
  3. Copy `config.example.json` to `config.json` and set `base_url` (tunnel URL) and `api_key` (same as `.env`).
  4. Build & test C++20: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Add your own tasks by creating a `handle(payload)` function in `python/handlers/` and registering it in `HANDLERS`.
- **Debug & troubleshooting:**
  - `401`/`403`: Make sure `api_key` in `config.json` matches `API_KEY` in `.env` with no extra spaces.
  - Timeout / connection refused: Colab tunnel URLs change every session; update `base_url` (hot-reload updates the running client).
  - Empty `gpus` in `/gpu/info`: Check that `nvidia-smi` works on the worker machine.
  - `ISCC.exe` not found: Install Inno Setup 6 (`choco install innosetup -y`) before running `installer/build_installer.ps1`.
- **What NOT to do:**
  - Never commit `.env` or `config.json` to Git.
  - Do not expose `colabbridge_gateway` (`127.0.0.1:8787`) directly to the public internet without TLS and authentication.
  - Do not leave `API_KEY` empty on public tunnels.

---

## Русский (RU)

ColabBridge позволяет запускать легкий FastAPI GPU-воркер в Google Colab (A100 80 GB / G4 96 GB), RunPod или на собственном сервере с NVIDIA и подключать к нему локальные приложения через C++20 API, стабильный C ABI (`.dll`/`.so`/`.dylib`) или локальный HTTP-шлюз `colabbridge_gateway`.

- **Что можно делать:** Выносить инференс ИИ, обработку изображений/видео, пакетные вычисления, эмбеддинги и любые Python-задачи на удаленный GPU, сохраняя нативное и легкое локальное приложение.
- **Где использовать:** Нативные C++ программы, игровые утилиты и моды, приложения на C# (`P/Invoke`), Rust/Go через FFI и любые программы, работающие с HTTP через `127.0.0.1:8787`.
- **Как использовать:**
  1. Клонируйте `https://github.com/SyntX34/colabbridge.git` и перейдите в `colabbridge`.
  2. Запустите воркер: откройте `notebooks/ColabBridge_Quickstart.ipynb` в Colab или выполните `cp .env.example .env && pip install -r requirements.txt && python worker.py` в папке `python/`.
  3. Скопируйте `config.example.json` в `config.json`, укажите `base_url` (URL туннеля) и `api_key` (как в `.env`).
  4. Соберите и проверьте C++20: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Добавляйте свои задачи в `python/handlers/` (функция `handle(payload)`) и регистрируйте их в `HANDLERS`.
- **Отладка и решения:**
  - `401`/`403`: Проверьте, что `api_key` в `config.json` полностью совпадает с `API_KEY` в `.env`.
  - Таймаут / отказ соединения: URL туннеля Colab меняется каждую сессию — обновите `base_url` (hot-reload подхватит его автоматически).
  - Пустой список `gpus` в `/gpu/info`: Убедитесь, что `nvidia-smi` доступен на хосте воркера.
  - Не найден `ISCC.exe`: Установите Inno Setup 6 (`choco install innosetup -y`) перед запуском `installer/build_installer.ps1`.
- **Чего НЕ делать:**
  - Никогда не коммитьте `.env` и `config.json` в Git.
  - Не открывайте `colabbridge_gateway` (`127.0.0.1:8787`) напрямую в интернет без TLS и авторизации.
  - Не оставляйте `API_KEY` пустым при использовании публичного туннеля.

---

## Español (ES)

ColabBridge permite ejecutar un worker GPU ligero con FastAPI en Google Colab (A100 80 GB / G4 96 GB), RunPod o un servidor propio con NVIDIA, y conectarlo a tu software local mediante una API C++20, una ABI C estable (`.dll`/`.so`/`.dylib`) o la pasarela HTTP local `colabbridge_gateway`.

- **Qué puedes hacer:** Delegar inferencia de IA, procesamiento de imagen/video, cálculo por lotes, embeddings y scripts de Python a una GPU remota manteniendo tu app nativa y rápida.
- **Dónde usarlo:** Aplicaciones de escritorio C++, herramientas/mods de juegos, apps C# (`P/Invoke`), Rust/Go mediante FFI o cualquier app que consuma HTTP local en `127.0.0.1:8787`.
- **Cómo usarlo:**
  1. Clona `https://github.com/SyntX34/colabbridge.git` y entra en `colabbridge`.
  2. Inicia el worker: abre `notebooks/ColabBridge_Quickstart.ipynb` en Colab o ejecuta `cp .env.example .env && pip install -r requirements.txt && python worker.py` en `python/`.
  3. Copia `config.example.json` a `config.json` y define `base_url` (URL del túnel) y `api_key` (igual que en `.env`).
  4. Compila y prueba C++20: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Agrega tareas nuevas creando `handle(payload)` en `python/handlers/` y registrándola en `HANDLERS`.
- **Depuración y soluciones:**
  - `401`/`403`: Verifica que `api_key` en `config.json` coincida exactamente con `API_KEY` en `.env`.
  - Timeout / conexión rechazada: La URL del túnel en Colab cambia en cada sesión; actualiza `base_url` (hot-reload la recarga sola).
  - `gpus` vacío en `/gpu/info`: Comprueba que `nvidia-smi` esté disponible en la máquina GPU.
  - No se encuentra `ISCC.exe`: Instala Inno Setup 6 (`choco install innosetup -y`) antes de ejecutar `installer/build_installer.ps1`.
- **Qué NO hacer:**
  - Nunca subas `.env` ni `config.json` a Git.
  - No expongas `colabbridge_gateway` (`127.0.0.1:8787`) directamente a internet sin TLS ni autenticación.
  - No dejes `API_KEY` vacío en túneles públicos.

---

## Français (FR)

ColabBridge permet d'exécuter un worker GPU FastAPI léger sur Google Colab (A100 80 Go / G4 96 Go), RunPod ou un serveur NVIDIA dédié, et d'y connecter vos logiciels locaux via une API C++20, une ABI C stable (`.dll`/`.so`/`.dylib`) ou la passerelle HTTP locale `colabbridge_gateway`.

- **Ce que vous pouvez faire :** Déporter l'inférence IA, le traitement image/vidéo, le calcul par lots, les embeddings et des scripts Python sur un GPU distant tout en gardant une application locale native.
- **Où l'utiliser :** Applications desktop C++, outils/mods de jeu, C# (`P/Invoke`), Rust/Go via FFI ou toute application pouvant appeler `127.0.0.1:8787` en HTTP.
- **Comment l'utiliser :**
  1. Clonez `https://github.com/SyntX34/colabbridge.git` et ouvrez `colabbridge`.
  2. Lancez le worker : ouvrez `notebooks/ColabBridge_Quickstart.ipynb` sur Colab, ou lancez `cp .env.example .env && pip install -r requirements.txt && python worker.py` dans `python/`.
  3. Copiez `config.example.json` vers `config.json` et renseignez `base_url` (URL du tunnel) et `api_key` (identique à `.env`).
  4. Compilez et testez C++20 : `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Ajoutez vos tâches via une fonction `handle(payload)` dans `python/handlers/` et enregistrez-la dans `HANDLERS`.
- **Débogage et solutions :**
  - `401`/`403` : Vérifiez que `api_key` dans `config.json` correspond exactement à `API_KEY` dans `.env`.
  - Délai dépassé / connexion refusée : L'URL du tunnel Colab change à chaque session ; mettez à jour `base_url` (hot-reload actif).
  - `gpus` vide dans `/gpu/info` : Vérifiez que `nvidia-smi` fonctionne sur la machine worker.
  - `ISCC.exe` introuvable : Installez Inno Setup 6 (`choco install innosetup -y`) avant d'exécuter `installer/build_installer.ps1`.
- **Ce qu'il NE faut PAS faire :**
  - Ne commitez jamais `.env` ni `config.json`.
  - N'exposez pas `colabbridge_gateway` (`127.0.0.1:8787`) sur Internet sans TLS ni authentification.
  - Ne laissez pas `API_KEY` vide sur un tunnel public.

---

## Deutsch (DE)

ColabBridge lässt Entwickler einen schlanken FastAPI-GPU-Worker auf Google Colab (A100 80 GB / G4 96 GB), RunPod oder einem eigenen NVIDIA-Server betreiben und lokale Software über eine C++20-API, eine stabile C-ABI (`.dll`/`.so`/`.dylib`) oder das lokale HTTP-Gateway `colabbridge_gateway` anbinden.

- **Was damit möglich ist:** KI-Inferenz, Bild-/Videoverarbeitung, Batch-Berechnungen, Embeddings und eigene Python-Skripte auf eine Remote-GPU auslagern, während die lokale App schlank und nativ bleibt.
- **Wo einsetzbar:** C++-Desktop-Apps, Game-Tools/Mods, C# (`P/Invoke`), Rust/Go über FFI oder jede App mit lokalen HTTP-Aufrufen an `127.0.0.1:8787`.
- **Verwendung:**
  1. Repository klonen: `https://github.com/SyntX34/colabbridge.git` und nach `colabbridge` wechseln.
  2. Worker starten: `notebooks/ColabBridge_Quickstart.ipynb` in Colab öffnen oder in `python/` `cp .env.example .env && pip install -r requirements.txt && python worker.py` ausführen.
  3. `config.example.json` nach `config.json` kopieren und `base_url` (Tunnel-URL) sowie `api_key` (passend zu `.env`) setzen.
  4. C++20 bauen und testen: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Eigene Aufgaben als `handle(payload)` in `python/handlers/` anlegen und in `HANDLERS` registrieren.
- **Debug & Fehlerbehebung:**
  - `401`/`403`: Prüfen, ob `api_key` in `config.json` exakt mit `API_KEY` in `.env` übereinstimmt.
  - Timeout / Verbindung abgelehnt: Colab-Tunnel-URLs ändern sich pro Sitzung; `base_url` aktualisieren (Hot-Reload lädt automatisch neu).
  - Leere `gpus`-Liste in `/gpu/info`: Sicherstellen, dass `nvidia-smi` auf dem Worker-Host verfügbar ist.
  - `ISCC.exe` nicht gefunden: Inno Setup 6 installieren (`choco install innosetup -y`), bevor `installer/build_installer.ps1` gestartet wird.
- **Was man NICHT tun sollte:**
  - Niemals `.env` oder `config.json` in Git committen.
  - `colabbridge_gateway` (`127.0.0.1:8787`) nicht ohne TLS und Authentifizierung direkt ins Internet freigeben.
  - `API_KEY` auf öffentlichen Tunneln nicht leer lassen.

---

## Dansk (DA)

ColabBridge gør det muligt at køre en let FastAPI GPU-worker på Google Colab (A100 80 GB / G4 96 GB), RunPod eller din egen NVIDIA-maskine og forbinde lokale programmer via et C++20 API, en stabil C ABI (`.dll`/`.so`/`.dylib`) eller den lokale HTTP-gateway `colabbridge_gateway`.

- **Hvad du kan lave:** Flyt AI-inferens, billed-/videobehandling, batch-beregninger, embeddings og egne Python-opgaver til en ekstern GPU, mens din lokale app forbliver hurtig og native.
- **Hvor det bruges:** C++ desktop-apps, spilværktøjer/mods, C# (`P/Invoke`), Rust/Go via FFI eller enhver app, der kan kalde `127.0.0.1:8787` over HTTP.
- **Sådan bruges det:**
  1. Klon `https://github.com/SyntX34/colabbridge.git` og gå ind i `colabbridge`.
  2. Start workeren: åbn `notebooks/ColabBridge_Quickstart.ipynb` i Colab, eller kør `cp .env.example .env && pip install -r requirements.txt && python worker.py` i `python/`.
  3. Kopiér `config.example.json` til `config.json`, og udfyld `base_url` (tunnel-URL) og `api_key` (samme som `.env`).
  4. Byg og test C++20: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Tilføj egne opgaver med `handle(payload)` i `python/handlers/`, og registrér dem i `HANDLERS`.
- **Fejlfinding & løsninger:**
  - `401`/`403`: Kontrollér at `api_key` i `config.json` matcher `API_KEY` i `.env`.
  - Timeout / forbindelse afvist: Colab-tunnel-URL'er ændres hver session; opdatér `base_url` (hot-reload indlæser automatisk).
  - Tom `gpus` i `/gpu/info`: Sørg for, at `nvidia-smi` er installeret på worker-maskinen.
  - `ISCC.exe` ikke fundet: Installér Inno Setup 6 (`choco install innosetup -y`), før du kører `installer/build_installer.ps1`.
- **Hvad du IKKE må gøre:**
  - Commit aldrig `.env` eller `config.json` til Git.
  - Eksponér ikke `colabbridge_gateway` (`127.0.0.1:8787`) direkte på internettet uden TLS og autentificering.
  - Lad ikke `API_KEY` være tom på offentlige tunneler.

---

## Português (PT)

ColabBridge permite executar um worker GPU leve com FastAPI no Google Colab (A100 80 GB / G4 96 GB), RunPod ou servidor NVIDIA próprio, conectando aplicações locais via API C++20, ABI C estável (`.dll`/`.so`/`.dylib`) ou gateway HTTP local `colabbridge_gateway`.

- **O que você pode fazer:** Transferir inferência de IA, processamento de imagem/vídeo, cálculos em lote, embeddings e scripts Python para uma GPU remota mantendo o app local leve e nativo.
- **Onde usar:** Apps desktop em C++, ferramentas/mods de jogos, C# (`P/Invoke`), Rust/Go via FFI ou qualquer app que faça requisições HTTP locais para `127.0.0.1:8787`.
- **Como usar:**
  1. Clone `https://github.com/SyntX34/colabbridge.git` e entre em `colabbridge`.
  2. Inicie o worker: abra `notebooks/ColabBridge_Quickstart.ipynb` no Colab ou execute `cp .env.example .env && pip install -r requirements.txt && python worker.py` em `python/`.
  3. Copie `config.example.json` para `config.json` e defina `base_url` (URL do túnel) e `api_key` (igual ao `.env`).
  4. Compile e teste C++20: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`.
  5. Adicione novas tarefas criando `handle(payload)` em `python/handlers/` e registrando em `HANDLERS`.
- **Depuração e soluções:**
  - `401`/`403`: Confirme se `api_key` no `config.json` é idêntico a `API_KEY` no `.env`.
  - Timeout / conexão recusada: A URL do túnel do Colab muda a cada sessão; atualize `base_url` (hot-reload recarrega automaticamente).
  - `gpus` vazio em `/gpu/info`: Verifique se `nvidia-smi` está acessível no host do worker.
  - `ISCC.exe` não encontrado: Instale o Inno Setup 6 (`choco install innosetup -y`) antes de rodar `installer/build_installer.ps1`.
- **O que NÃO fazer:**
  - Nunca envie `.env` ou `config.json` para o Git.
  - Não exponha `colabbridge_gateway` (`127.0.0.1:8787`) diretamente na internet sem TLS e autenticação.
  - Não deixe `API_KEY` vazio em túneis públicos.

---

## 日本語 (JA)

ColabBridge は、Google Colab（A100 80 GB / G4 96 GB）、RunPod、または自前の NVIDIA マシン上で軽量な FastAPI GPU ワーカーを実行し、C++20 API、安定した C ABI（`.dll`/`.so`/`.dylib`）、またはローカル HTTP ゲートウェイ `colabbridge_gateway` を通じてローカルアプリと接続するためのツールです。

- **できること:** AI 推論、画像/動画処理、バッチ計算、埋め込み生成、カスタム Python タスクをリモート GPU にオフロードし、ローカルアプリを軽量・ネイティブに保てます。
- **使用先:** C++ デスクトップアプリ、ゲームツール/MOD、C#（`P/Invoke`）、Rust/Go（FFI）、または `127.0.0.1:8787` へ HTTP 送信できる任意のアプリ。
- **使い方:**
  1. `https://github.com/SyntX34/colabbridge.git` をクローンし、`colabbridge` に移動します。
  2. ワーカーを起動: Colab で `notebooks/ColabBridge_Quickstart.ipynb` を開くか、`python/` で `cp .env.example .env && pip install -r requirements.txt && python worker.py` を実行します。
  3. `config.example.json` を `config.json` にコピーし、`base_url`（トンネル URL）と `api_key`（`.env` と同一）を設定します。
  4. C++20 をビルド＆テスト: `cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`。
  5. 新しいタスクは `python/handlers/` に `handle(payload)` を作成し、`HANDLERS` に登録します。
- **デバッグと解決策:**
  - `401`/`403`: `config.json` の `api_key` が `.env` の `API_KEY` と完全に一致しているか確認してください。
  - タイムアウト / 接続拒否: Colab のトンネル URL はセッションごとに変わります。`base_url` を更新してください（hot-reload が自動で再読み込みします）。
  - `/gpu/info` の `gpus` が空: ワーカー側で `nvidia-smi` が使えるか確認してください。
  - `ISCC.exe` が見つからない: `installer/build_installer.ps1` を実行する前に Inno Setup 6（`choco install innosetup -y`）をインストールしてください。
- **やってはいけないこと:**
  - `.env` や `config.json` を Git にコミットしないでください。
  - TLS と認証なしで `colabbridge_gateway`（`127.0.0.1:8787`）をインターネットに直接公開しないでください。
  - 公開トンネルで `API_KEY` を空のままにしないでください。

---

## 中文 (ZH)

ColabBridge 允许你在 Google Colab（A100 80 GB / G4 96 GB）、RunPod 或自建 NVIDIA 服务器上运行轻量级 FastAPI GPU 工作节点，并通过统一的 C++20 API、稳定的 C ABI（`.dll`/`.so`/`.dylib`）或本地 HTTP 网关 `colabbridge_gateway` 连接本地应用。

- **可以做什么:** 将 AI 推理、图像/视频处理、批处理计算、向量嵌入以及自定义 Python 脚本卸载到远程 GPU，保持本地应用轻量且原生运行。
- **适用场景:** C++ 桌面应用、游戏工具/模组、C#（`P/Invoke`）、Rust/Go FFI 项目，以及任何能向 `127.0.0.1:8787` 发送本地 HTTP 请求的应用。
- **如何使用:**
  1. 克隆 `https://github.com/SyntX34/colabbridge.git` 并进入 `colabbridge`。
  2. 启动工作节点：在 Colab 打开 `notebooks/ColabBridge_Quickstart.ipynb`，或在 `python/` 下运行 `cp .env.example .env && pip install -r requirements.txt && python worker.py`。
  3. 复制 `config.example.json` 为 `config.json`，填写 `base_url`（隧道 URL）和 `api_key`（与 `.env` 一致）。
  4. 编译并测试 C++20：`cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ctest --test-dir build --output-on-failure -C Release`。
  5. 在 `python/handlers/` 中新增 `handle(payload)` 函数并注册到 `HANDLERS`，即可扩展自定义任务。
- **调试与排查:**
  - `401`/`403`：确认 `config.json` 中的 `api_key` 与 `.env` 中的 `API_KEY` 完全一致且没有多余空格。
  - 超时 / 连接被拒绝：Colab 隧道地址每次会话都会变化，更新 `base_url` 即可（支持 hot-reload 自动热重载）。
  - `/gpu/info` 返回空的 `gpus`：检查工作节点主机是否可正常运行 `nvidia-smi`。
  - 找不到 `ISCC.exe`：运行 `installer/build_installer.ps1` 前先安装 Inno Setup 6（`choco install innosetup -y`）。
- **禁止事项:**
  - 绝不要将 `.env` 或 `config.json` 提交到 Git。
  - 不要在没有 TLS 和身份验证的情况下将 `colabbridge_gateway`（`127.0.0.1:8787`）直接暴露到公网。
  - 不要在公网隧道上将 `API_KEY` 留空。

---

## Star History

[![Star History Chart](https://api.star-history.com/svg?repos=SyntX34/colabbridge&type=Date)](https://star-history.com/#SyntX34/colabbridge&Date)

## Author & Contact

- **Developer:** SyntX34
- **GitHub:** [SyntX34](https://github.com/SyntX34)
- **Steam:** `syntx34`
- **Discord:** `nh_syntx`
- **Instagram:** `dfa.nh_syntx`

## License

MIT License — see [LICENSE](LICENSE).
