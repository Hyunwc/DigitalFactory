"""DigitalFactory용 MES 더미 서버.

실행: uvicorn main:app --port 8000   (Swagger UI: http://127.0.0.1:8000/docs)
데이터 파일 위치는 환경변수 MES_DATA_PATH로 바꿀 수 있다 (기본: data/mes_data.json).
"""
import os
from collections import defaultdict
from pathlib import Path
from typing import Optional

from fastapi import FastAPI, HTTPException, Query, status

from models import MANUAL_PREFIX, Order, OrderCreate, OrderStatus, ProductionReport
from storage import DEFAULT_DATA_PATH, JsonStore

DESCRIPTION = """
언리얼 DigitalFactory 시뮬레이션과 REST로 연동하는 **더미 MES 서버**입니다.

### 흐름
1. **주문 추가** (`POST /orders`) → 상태 `pending`
2. 언리얼이 5초마다 `pending` 주문을 조회하고 **접수** (`POST /orders/{id}/accept`) → `accepted`
3. 차량이 출고될 때마다 언리얼이 **실적 보고** (`POST /production`) → 주문 수량을 다 채우면 `done`
4. 언리얼 시작 시 **누적 실적 조회** (`GET /production/summary`) → 작업현황 복원

### 테스트할 때 주로 쓰는 것
- 주문 넣기: **주문 → POST /orders**
- 결과 보기: **실적 → GET /production/summary** (`by_source=true`면 수동/외부 구분)
- 주문 진행 상황: **주문 → GET /orders** (status 비우면 전체)
"""

TAGS = [
    {"name": "주문", "description": "외부 주문 추가와 조회 (언리얼은 pending 조회 → accept 순서로 가져감)"},
    {"name": "실적", "description": "출고 실적 기록과 색상별 누적 집계"},
    {"name": "상태", "description": "서버 동작 확인"},
]

SUMMARY_EXAMPLES = {
    200: {"content": {"application/json": {"examples": {
        "기본": {"value": {"Red": 2, "Blue": 1}},
        "by_source=true": {"value": {"Red": {"manual": 0, "external": 2},
                                     "Blue": {"manual": 1, "external": 0}}},
    }}}},
}


def create_app(store: JsonStore) -> FastAPI:
    app = FastAPI(title="DigitalFactory MES (Dummy)", version="1.0",
                  description=DESCRIPTION, openapi_tags=TAGS)

    @app.get("/health", tags=["상태"], summary="서버 동작 확인")
    def health() -> dict:
        return {"status": "ok"}

    # ---------------- 주문 ----------------

    @app.get("/orders", response_model=list[Order], tags=["주문"], summary="주문 목록 조회")
    def list_orders(
        status: Optional[OrderStatus] = Query(
            None, description="pending / accepted / done 중 하나. 비우면 전체 주문"),
    ) -> list[dict]:
        """언리얼은 `status=pending`으로 접수할 주문을 가져갑니다."""
        orders = store.snapshot()["orders"].values()
        return [o for o in orders if status is None or o["status"] == status]

    @app.post("/orders", response_model=Order, status_code=201, tags=["주문"],
              summary="주문 추가 (테스트용)")
    def create_order(req: OrderCreate) -> dict:
        """ID는 `ORD-0001` 형식으로 자동 증가합니다. 5초 안에 언리얼이 접수해 생산을 시작합니다."""
        with store.transaction() as state:
            order_id = f"ORD-{state['next_order_seq']:04d}"
            state["next_order_seq"] += 1
            order = {"order_id": order_id, "color": req.color, "qty": req.qty,
                     "status": "pending", "completed": 0}
            state["orders"][order_id] = order
        return order

    @app.post("/orders/{order_id}/accept", response_model=Order, tags=["주문"],
              summary="주문 접수 (언리얼이 호출)",
              responses={404: {"description": "없는 주문"},
                         409: {"description": "이미 접수/완료된 주문 (중복 생산 방지)"}})
    def accept_order(order_id: str) -> dict:
        """`pending` → `accepted`. 이미 접수된 주문은 409로 거절해 중복 생산을 막습니다."""
        with store.transaction() as state:
            order = state["orders"].get(order_id)
            if order is None:
                raise HTTPException(status.HTTP_404_NOT_FOUND, f"{order_id} not found")
            if order["status"] != "pending":
                raise HTTPException(status.HTTP_409_CONFLICT,
                                    f"{order_id} is already {order['status']}")
            order["status"] = "accepted"
        return order

    # ---------------- 실적 ----------------

    @app.post("/production", status_code=201, tags=["실적"],
              summary="출고 실적 보고 (언리얼이 호출)",
              responses={404: {"description": "없는 외부 주문 ID"}})
    def report_production(report: ProductionReport) -> dict:
        """외부 주문이면 완료 수량을 누적하고, 주문 수량을 다 채우면 `done`으로 바꿉니다.
        `MANUAL-`로 시작하는 수동 주문은 실적만 기록합니다."""
        with store.transaction() as state:
            if not report.order_id.startswith(MANUAL_PREFIX):
                order = state["orders"].get(report.order_id)
                if order is None:
                    raise HTTPException(status.HTTP_404_NOT_FOUND,
                                        f"{report.order_id} not found")
                order["completed"] += report.qty
                if order["completed"] >= order["qty"]:
                    order["status"] = "done"

            record = report.model_dump(mode="json")
            state["production"].append(record)
        return record

    @app.get("/production", tags=["실적"], summary="출고 실적 기록 전체 조회")
    def list_production() -> list[dict]:
        """출고된 차량 한 대마다 한 줄씩, 보고된 순서대로 반환합니다."""
        return store.snapshot()["production"]

    @app.get("/production/summary", tags=["실적"], summary="색상별 누적 실적 (작업현황 복원용)",
             responses=SUMMARY_EXAMPLES)
    def production_summary(
        by_source: bool = Query(False, description="true면 색상마다 수동(manual)/외부(external)로 나눠서 반환"),
    ) -> dict:
        """언리얼은 시작할 때 `by_source=true`로 호출해 작업현황을 복원합니다."""
        totals: dict[str, int] = defaultdict(int)
        by_src: dict[str, dict[str, int]] = defaultdict(lambda: {"manual": 0, "external": 0})

        for rec in store.snapshot()["production"]:
            totals[rec["color"]] += rec["qty"]
            source = "manual" if rec["order_id"].startswith(MANUAL_PREFIX) else "external"
            by_src[rec["color"]][source] += rec["qty"]

        return dict(by_src) if by_source else dict(totals)

    return app


app = create_app(JsonStore(Path(os.environ.get("MES_DATA_PATH", DEFAULT_DATA_PATH))))
