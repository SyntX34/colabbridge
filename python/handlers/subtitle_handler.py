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


def _get_openai_model(model_name: str, device: str) -> Any:
    key = ("openai-whisper", model_name, device)
    if key not in _MODEL_CACHE:
        import whisper

        _MODEL_CACHE[key] = whisper.load_model(model_name, device=device)
    return _MODEL_CACHE[key]


def _get_faster_model(model_name: str, device: str, compute_type: str) -> Any:
    key = ("faster-whisper", model_name, f"{device}:{compute_type}")
    if key not in _MODEL_CACHE:
        from faster_whisper import WhisperModel

        _MODEL_CACHE[key] = WhisperModel(
            model_name,
            device=device,
            compute_type=compute_type,
        )
    return _MODEL_CACHE[key]


def handle(payload: dict[str, Any]) -> dict[str, Any]:
    """Optional Whisper transcription handler (defaults to openai-whisper)."""
    audio_b64 = payload.get("audio_b64", "")
    if not audio_b64:
        return {"ok": False, "error": "Missing 'audio_b64' field in payload"}

    backend = str(payload.get("backend", os.getenv("WHISPER_BACKEND", "openai-whisper"))).lower()
    model_name = str(payload.get("model", "large-v3"))
    device = str(payload.get("device", os.getenv("WHISPER_DEVICE", "cuda")))
    language = payload.get("language") or None
    task = str(payload.get("task", "transcribe"))
    beam_size = int(payload.get("beam_size", 5))
    suffix = str(payload.get("ext", ".mp3"))

    raw_audio = base64.b64decode(audio_b64)
    tmp_path = ""
    try:
        with tempfile.NamedTemporaryFile(delete=False, suffix=suffix) as tmp:
            tmp.write(raw_audio)
            tmp_path = tmp.name

        if backend == "faster-whisper":
            try:
                import faster_whisper  # noqa: F401
            except ImportError:
                return {
                    "ok": False,
                    "error": "faster-whisper is not installed. Run: pip install faster-whisper",
                }
            compute_type = str(
                payload.get("compute_type", "float16" if device == "cuda" else "int8")
            )
            vad_filter = bool(payload.get("vad_filter", True))
            model = _get_faster_model(model_name, device, compute_type)
            raw_segments, info = model.transcribe(
                tmp_path,
                language=language,
                task=task,
                beam_size=beam_size,
                vad_filter=vad_filter,
            )
            segments = [
                {"start": float(seg.start), "end": float(seg.end), "text": str(seg.text)}
                for seg in raw_segments
            ]
            detected_lang = getattr(info, "language", language)
            duration = float(getattr(info, "duration", 0.0))
        else:
            try:
                import whisper  # noqa: F401
            except ImportError:
                return {
                    "ok": False,
                    "error": "openai-whisper is not installed. Run: pip install -U openai-whisper",
                }
            model = _get_openai_model(model_name, device)
            result = model.transcribe(
                tmp_path,
                language=language,
                task=task,
                beam_size=beam_size,
                fp16=(device == "cuda"),
            )
            segments = [
                {
                    "start": float(seg["start"]),
                    "end": float(seg["end"]),
                    "text": str(seg["text"]),
                }
                for seg in result.get("segments", [])
            ]
            detected_lang = result.get("language", language)
            duration = segments[-1]["end"] if segments else 0.0

        return {
            "ok": True,
            "backend": backend,
            "model": model_name,
            "language": detected_lang,
            "duration": duration,
            "segments": segments,
            "srt": _segments_to_srt(segments),
        }
    finally:
        if tmp_path and os.path.exists(tmp_path):
            os.remove(tmp_path)
