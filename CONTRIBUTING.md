# Contributing to ColabBridge

Thanks for contributing to ColabBridge. Keep changes focused, readable, and tested on both Windows and Linux where possible.

## Fork and Branch Workflow

1. Fork `https://github.com/SyntX34/colabbridge`.
2. Create a branch from `main`:
   - `feat/<short-name>` for new features
   - `fix/<short-name>` for bug fixes
   - `docs/<short-name>` for documentation updates
   - `refactor/<short-name>` for internal cleanup
3. Keep commits small and use Conventional Commits (for example `feat: add timeout override to RunTask`).
4. Open a pull request against `main` using the PR template.

## Code Style

### C++20 (`cpp/`)
- Standard: C++20 with warnings enabled (`/W4` on MSVC, `-Wall -Wextra` on GCC/Clang).
- Use `/* ... */` block comments for explanations; keep them brief and plain.
- Avoid platform-specific headers in public headers (`include/colabbridge/`).
- Keep the C ABI (`colab_bridge_c.h`) strictly C-compatible and free of exceptions crossing the boundary.

### Python (`python/`)
- Target Python 3.11+.
- Format and lint with `ruff check .` before opening a PR.
- Keep secrets strictly in environment variables or `.env` (never hardcode tokens).

## Adding a New Python Task Handler

1. Create a new file in `python/handlers/`, e.g. `my_handler.py`.
2. Implement a `handle(payload: dict) -> dict` function.
3. Register the handler name in `python/handlers/__init__.py` inside `HANDLERS`.
4. Add a unit test verifying valid input and error handling.
5. Call it from C++ using `client.RunTask("my_handler", payload)`.

## Running Tests Locally

### C++20
```bash
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

### Python
```bash
cd python
python -m venv .venv
# Linux/macOS: source .venv/bin/activate
# Windows: .venv\Scripts\Activate.ps1
pip install -r requirements.txt
pip install pytest ruff
ruff check .
pytest
```
