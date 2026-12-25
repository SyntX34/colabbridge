from __future__ import annotations

import base64
import os
import tempfile
from typing import Any

_MODEL_CACHE: dict[tuple[str, str, str], Any] = {}


def _format_srt_timestamp(seconds: float) -> str:
    ms_total = max(0, int(round(seconds * 1000)))
    hours, rem = divmod(ms_total, 3_600_000)
    minutes, rem = divmod(rem, 60_000)
    secs, ms = divmod(rem, 1000)
    return f"{hours:02d}:{minutes:02d}:{secs:02d},{ms:03d}"


def _segments_to_srt(segments: list[dict[str, Any]]) -> str:
    lines: list[str] = []
    for idx, seg in enumerate(segments, start=1):
        start = _format_srt_timestamp(seg["start"])
        end = _format_srt_timestamp(seg["end"])
        lines.append(f"{idx}\n{start} --> {end}\n{seg['text'].strip()}\n")
    return "\n".join(lines)


def _get_model(model_name: str, device: str, compute_type: str) -> Any:
    key = (model_name, device, compute_type)
    if key not in _MODEL_CACHE:
        from faster_whisper import WhisperModel

        _MODEL_CACHE[key] = WhisperModel(
            model_name,
            device=device,
            compute_type=compute_type,
        )
    return _MODEL_CACHE[key]


def handle(payload: dict[str, Any]) -> dict[str, Any]:
    """Optional faster-whisper transcription handler for LiveSubtitle offloading."""
    audio_b64 = payload.get("audio_b64", "")
    if not audio_b64:
        return {"ok": False, "error": "Missing 'audio_b64' field in payload"}

    try:
        import faster_whisper  # noqa: F401
    except ImportError:
        return {
            "ok": False,
            "error": (
                "faster-whisper is not installed on this worker. "
                "Install it with: pip install faster-whisper"
            ),
        }

    model_name = str(payload.get("model", "large-v3"))
    device = str(payload.get("device", os.getenv("WHISPER_DEVICE", "cuda")))
    compute_type = str(payload.get("compute_type", "float16" if device == "cuda" else "int8"))
    language = payload.get("language") or None
    task = str(payload.get("task", "transcribe"))
    beam_size = int(payload.get("beam_size", 5))
    vad_filter = bool(payload.get("vad_filter", True))
    suffix = str(payload.get("ext", ".wav"))

    raw_audio = base64.b64decode(audio_b64)
    tmp_path = ""
    try:
        with tempfile.NamedTemporaryFile(delete=False, suffix=suffix) as tmp:
            tmp.write(raw_audio)
            tmp_path = tmp.name

        model = _get_model(model_name, device, compute_type)
        raw_segments, info = model.transcribe(
            tmp_path,
            language=language,
            task=task,
            beam_size=beam_size,
            vad_filter=vad_filter,
        )

        segments: list[dict[str, Any]] = [
            {
                "start": float(seg.start),
                "end": float(seg.end),
                "text": str(seg.text),
            }
            for seg in raw_segments
        ]
        return {
            "ok": True,
            "model": model_name,
            "language": getattr(info, "language", language),
            "duration": float(getattr(info, "duration", 0.0)),
            "segments": segments,
            "srt": _segments_to_srt(segments),
        }
    finally:
        if tmp_path and os.path.exists(tmp_path):
            os.remove(tmp_path)
