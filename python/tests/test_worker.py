from fastapi.testclient import TestClient

import worker


def test_health_endpoint() -> None:
    client = TestClient(worker.app)
    resp = client.get("/health")
    assert resp.status_code == 200
    body = resp.json()
    assert body["ok"] is True
    assert body["service"] == "colabbridge-worker"


def test_task_echo_and_auth() -> None:
    worker.API_KEY = "secret-test"
    client = TestClient(worker.app)

    unauth = client.post("/task/run", json={"task": "echo", "payload": {"msg": "hi"}})
    assert unauth.status_code == 401

    wrong = client.post(
        "/task/run",
        headers={"Authorization": "Bearer wrong"},
        json={"task": "echo", "payload": {"msg": "hi"}},
    )
    assert wrong.status_code == 403

    ok = client.post(
        "/task/run",
        headers={"Authorization": "Bearer secret-test"},
        json={"task": "echo", "payload": {"msg": "hi"}},
    )
    assert ok.status_code == 200
    assert ok.json()["result"]["echo"] == {"msg": "hi"}

    worker.API_KEY = ""


def test_transcribe_handler_missing_audio() -> None:
    client = TestClient(worker.app)
    resp = client.post("/task/run", json={"task": "transcribe", "payload": {}})
    assert resp.status_code == 200
    result = resp.json()["result"]
    assert result["ok"] is False
    assert "audio_b64" in result["error"]
