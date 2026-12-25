from __future__ import annotations

import os
import secrets
import shutil
import subprocess
from typing import Any

from dotenv import load_dotenv
from fastapi import Depends, FastAPI, Header, HTTPException, status
from pydantic import BaseModel, Field

from handlers import HANDLERS

load_dotenv()

API_KEY = os.getenv("API_KEY", "").strip()
APP_VERSION = "1.0.0"

app = FastAPI(title="ColabBridge Worker", version=APP_VERSION)


class TaskRequest(BaseModel):
    task: str = Field(..., min_length=1, description="Registered handler name")
    payload: dict[str, Any] = Field(default_factory=dict)


def verify_api_key(authorization: str | None = Header(default=None)) -> None:
    if not API_KEY:
        return
    if not authorization or not authorization.startswith("Bearer "):
        raise HTTPException(
            status_code=status.HTTP_401_UNAUTHORIZED,
            detail="Missing bearer token",
        )
    provided = authorization.removeprefix("Bearer ").strip()
    if not secrets.compare_digest(provided, API_KEY):
        raise HTTPException(
            status_code=status.HTTP_403_FORBIDDEN,
            detail="Invalid API key",
        )


def query_nvidia_smi() -> list[dict[str, Any]]:
    if shutil.which("nvidia-smi") is None:
        return []
    cmd = [
        "nvidia-smi",
        "--query-gpu=name,memory.total,memory.used,temperature.gpu",
        "--format=csv,noheader,nounits",
    ]
    result = subprocess.run(cmd, capture_output=True, text=True, check=False, timeout=5)
    if result.returncode != 0:
        return []

    gpus: list[dict[str, Any]] = []
    for line in result.stdout.strip().splitlines():
        parts = [p.strip() for p in line.split(",")]
        if len(parts) != 4:
            continue
        gpus.append(
            {
                "name": parts[0],
                "total_vram_mb": int(float(parts[1])),
                "used_vram_mb": int(float(parts[2])),
                "temperature_c": int(float(parts[3])),
            }
        )
    return gpus


@app.get("/health")
def health() -> dict[str, Any]:
    return {
        "ok": True,
        "service": "colabbridge-worker",
        "version": APP_VERSION,
        "auth_enabled": bool(API_KEY),
    }


@app.get("/gpu/info", dependencies=[Depends(verify_api_key)])
def gpu_info() -> dict[str, Any]:
    gpus = query_nvidia_smi()
    return {
        "ok": True,
        "gpu_count": len(gpus),
        "gpus": gpus,
    }


@app.post("/task/run", dependencies=[Depends(verify_api_key)])
def run_task(req: TaskRequest) -> dict[str, Any]:
    handler = HANDLERS.get(req.task)
    if handler is None:
        raise HTTPException(
            status_code=status.HTTP_404_NOT_FOUND,
            detail=f"Unknown task handler: {req.task}",
        )
    try:
        output = handler(req.payload)
    except Exception as exc:
        raise HTTPException(
            status_code=status.HTTP_500_INTERNAL_SERVER_ERROR,
            detail=str(exc),
        ) from exc
    return {
        "ok": True,
        "task": req.task,
        "result": output,
    }


if __name__ == "__main__":
    import uvicorn

    host = os.getenv("HOST", "0.0.0.0")
    port = int(os.getenv("PORT", "8000"))
    uvicorn.run(app, host=host, port=port)
