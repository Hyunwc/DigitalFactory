"""JSON 파일 기반 저장소.

DB 대신 JSON 파일 하나에 전체 상태를 저장한다(더미 서버 용도).
- 요청이 동시에 들어와도 상태가 꼬이지 않도록 Lock으로 직렬화한다.
- 저장 도중 서버가 꺼져도 파일이 깨지지 않도록 임시 파일에 쓴 뒤 교체한다.
"""
import json
import os
import threading
from contextlib import contextmanager
from pathlib import Path
from typing import Any, Iterator

DEFAULT_DATA_PATH = Path(__file__).parent / "data" / "mes_data.json"


def _empty_state() -> dict[str, Any]:
    return {"next_order_seq": 1, "orders": {}, "production": []}


class JsonStore:
    def __init__(self, path: Path = DEFAULT_DATA_PATH) -> None:
        self._path = Path(path)
        self._lock = threading.Lock()
        self._path.parent.mkdir(parents=True, exist_ok=True)
        if not self._path.exists():
            self._write(_empty_state())

    @contextmanager
    def transaction(self) -> Iterator[dict[str, Any]]:
        """읽기-수정-쓰기를 하나의 원자적 단위로 처리한다."""
        with self._lock:
            state = self._read()
            yield state
            self._write(state)

    def snapshot(self) -> dict[str, Any]:
        """읽기 전용 조회."""
        with self._lock:
            return self._read()

    def _read(self) -> dict[str, Any]:
        with self._path.open(encoding="utf-8") as f:
            return json.load(f)

    def _write(self, state: dict[str, Any]) -> None:
        tmp_path = self._path.with_suffix(".tmp")
        with tmp_path.open("w", encoding="utf-8") as f:
            json.dump(state, f, ensure_ascii=False, indent=2)
        os.replace(tmp_path, self._path)
