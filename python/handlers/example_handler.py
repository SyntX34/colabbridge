from __future__ import annotations

import time
from typing import Any


def handle(payload: dict[str, Any]) -> dict[str, Any]:
    """Echo handler template showing how to implement a pluggable GPU task."""
    return {
        "echo": payload,
        "timestamp": time.time(),
    }
