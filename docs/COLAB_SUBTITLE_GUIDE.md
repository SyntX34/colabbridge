# Using Google Colab GPU for Local Video Subtitles (ColabBridge + LiveSubtitle)

This guide shows how to use a Google Colab GPU (A100 80 GB / G4 96 GB / T4) to transcribe **local videos stored on your PC** and save `.srt` subtitle files back to your machine.

```text
Your PC (local video.mp4)
   └─ LiveSubtitle (remote_bridge.py)
         └─ HTTPS Tunnel (trycloudflare.com)
               └─ Google Colab GPU (worker.py + subtitle_handler.py + faster-whisper)
                     └─ Returns JSON segments + SRT back to your PC
```

---

## Step 1: Start a GPU Runtime in Google Colab

1. Open [Google Colab](https://colab.research.google.com/).
2. Create a new notebook or open `notebooks/ColabBridge_Quickstart.ipynb` from `https://github.com/SyntX34/colabbridge`.
3. Click **Runtime → Change runtime type** and select your GPU (for example **A100** or **G4 / 96 GB** if you have Colab Pro).
4. Click **Save**.

---

## Step 2: Install Dependencies & Start the Worker in Colab

Run this in a Colab cell:

```python
!nvidia-smi
!git clone https://github.com/SyntX34/colabbridge.git || true
%cd /content/colabbridge/python
!pip install -q -r requirements.txt
!pip install -q faster-whisper
```

Next, start the worker and a free Cloudflare Tunnel in another cell:

```python
import os, re, secrets, subprocess, time

API_KEY = secrets.token_urlsafe(24)
PORT = 8000
os.environ["API_KEY"] = API_KEY
os.environ["PORT"] = str(PORT)
os.environ["WHISPER_DEVICE"] = "cuda"

worker_proc = subprocess.Popen(["python", "worker.py"])
time.sleep(2)

!wget -q https://github.com/cloudflare/cloudflared/releases/latest/download/cloudflared-linux-amd64 -O /usr/local/bin/cloudflared
!chmod +x /usr/local/bin/cloudflared

tunnel = subprocess.Popen(
    ["cloudflared", "tunnel", "--url", f"http://127.0.0.1:{PORT}"],
    stdout=subprocess.PIPE,
    stderr=subprocess.STDOUT,
    text=True,
)
for line in tunnel.stdout:
    m = re.search(r"https://[a-zA-Z0-9-]+\.trycloudflare\.com", line)
    if m:
        print("COPY THESE TO YOUR PC:")
        print("COLABBRIDGE_URL     =", m.group(0))
        print("COLABBRIDGE_API_KEY =", API_KEY)
        break
```

> Keep this Colab tab open while transcribing. If Colab restarts, you will get a new tunnel URL and `API_KEY`.

---

## Step 3: Connect From Your PC (Generate Subtitles for a Local Video)

On your Windows/Linux PC, open a terminal in `D:\LiveSubtitle`:

### Option A: Direct to the Colab Tunnel URL (No Gateway Needed)

Set your environment variables (PowerShell):

```powershell
$env:COLABBRIDGE_URL = "https://YOUR-TUNNEL-URL.trycloudflare.com"
$env:COLABBRIDGE_API_KEY = "YOUR-API-KEY"
```

Run a quick Python command to transcribe a local video/audio file and save `.srt`:

```python
from pathlib import Path
from livesubtitle.remote_bridge import RemoteBridgeClient

client = RemoteBridgeClient()  # Reads COLABBRIDGE_URL & COLABBRIDGE_API_KEY
assert client.is_available(), "Worker is not reachable. Check tunnel URL and Colab tab."

video_path = Path(r"D:\Videos\my_video.mp4")
res = client.transcribe_file(
    video_path,
    model="large-v3",      # or "large-v3-turbo", "medium", etc.
    language=None,         # None = auto-detect, or "en", "es", "fr", etc.
    beam_size=5,
    vad_filter=True,
)

if res.get("ok"):
    srt_path = video_path.with_suffix(".srt")
    srt_path.write_text(res["srt"], encoding="utf-8")
    print(f"Saved subtitles to: {srt_path}")
else:
    print("Error:", res.get("error"))
```

### Option B: Through `colabbridge_gateway` (Recommended if Using Hot-Reload)

1. Copy `config.example.json` to `config.json` in `D:\offloadcpp`.
2. Set `base_url` to your Colab tunnel URL and `api_key` to your `API_KEY`.
3. Run `colabbridge_gateway.exe --config config.json`.
4. Leave `COLABBRIDGE_URL` unset (defaults to `http://127.0.0.1:8787`) and run the same Python snippet above.

Whenever your Colab URL changes, just edit `config.json`—the gateway reloads it automatically.

---

## Step 4: Tip for Very Large Videos

If a video file is huge (for example several GB), extract the audio track locally first so the upload to Colab takes seconds instead of minutes:

```powershell
ffmpeg -i "D:\Videos\my_video.mp4" -vn -ac 1 -ar 16000 -b:a 64k "D:\Videos\my_video.mp3"
```

Then pass `D:\Videos\my_video.mp3` to `client.transcribe_file(...)` and save the `.srt` with the same name as the video.

---

## Troubleshooting

- **`401 Unauthorized` / `403 Forbidden`**: `COLABBRIDGE_API_KEY` on your PC does not match `API_KEY` in Colab.
- **`Worker is not reachable` / timeout**: The Colab runtime slept or disconnected. Re-run Step 2 and copy the new URL and key.
- **`faster-whisper is not installed on this worker`**: Run `!pip install -q faster-whisper` in Colab and restart `worker.py`.
- **Slow first request**: The first transcription downloads the Whisper model (`large-v3` is ~3 GB) and caches it in VRAM. Subsequent requests in the same session are much faster.

## What NOT to Do

- Do **not** commit `config.json`, `.env`, or your `API_KEY` to GitHub.
- Do **not** leave `API_KEY` empty when exposing a Colab worker over a public tunnel.
- Do **not** upload huge 4K video streams when a small 16 kHz `.mp3`/`.wav` audio track produces identical subtitles.
