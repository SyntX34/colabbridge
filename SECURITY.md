# Security Policy

## Supported Versions

| Version | Supported |
| ------- | --------- |
| 1.0.x   | Yes       |
| < 1.0.0 | No        |

## Reporting a Vulnerability

Do not open a public GitHub issue for security vulnerabilities.

Instead, use GitHub's private vulnerability reporting on this repository (`Security` -> `Report a vulnerability` at `https://github.com/SyntX34/colabbridge/security/advisories/new`).

Include:
- A clear description of the issue and potential impact.
- Steps to reproduce or a minimal proof of concept.
- The affected component (`cpp/`, `python/`, `gateway`, or `installer/`).

You should receive an initial response within 72 hours.

## Secret Handling

- **Never commit `.env` or `config.json`.** Both are listed in `.gitignore`.
- Always copy `.env.example` to `.env` and `config.example.json` to `config.json` locally.
- Rotate your `API_KEY` immediately if a tunnel URL or key is accidentally exposed in logs, screenshots, or commits.
- When running the local HTTP gateway (`colabbridge_gateway`), keep it bound to `127.0.0.1` unless you explicitly place it behind authentication and TLS.
