from collections.abc import Callable
from typing import Any

from .example_handler import handle as echo_handle

TaskHandler = Callable[[dict[str, Any]], dict[str, Any]]

HANDLERS: dict[str, TaskHandler] = {
    "echo": echo_handle,
}
