"""DigitalFactory용 MES 더미 서버.

실행: uvicorn main:app --port 8000   (Swagger UI: http://127.0.0.1:8000/docs)
데이터 파일 위치는 환경변수 MES_DATA_PATH로 바꿀 수 있다 (기본: data/mes_data.json).
"""
import os
from collections import defaultdict
from pathlib import Path
from typing import Optional

from fastapi import FastAPI, HTTPException, status

from models import MANUAL_PREFIX, Order, OrderCreate, OrderStatus, ProductionReport
from storage import DEFAULT_DATA_PATH, JsonStore


def create_app(store: JsonStore) -> FastAPI:
    app = FastAPI(title="DigitalFactory MES (Dummy)", version="1.0")

    @app.get("/health")
    def health() -> dict:
        return {"status": "ok"}

    # ---------------- 주문 ----------------

    @app.get("/orders", response_model=list[Order])
    def list_orders(status: Optional[OrderStatus] = None) -> list[dict]:
        orders = store.snapshot()["orders"].values()
        return [o for o in orders if status is None or o["status"] == status]

    @app.post("/orders", response_model=Order, status_code=201)
    def create_order(req: OrderCreate) -> dict:
        """테스트용 주문 추가. ID는 ORD-0001 형식으로 자동 증가한다."""
        with store.transaction() as state:
            order_id = f"ORD-{state['next_order_seq']:04d}"
            state["next_order_seq"] += 1
            order = {"order_id": order_id, "color": req.color, "qty": req.qty,
                     "status": "pending", "completed": 0}
            state["orders"][order_id] = order
        return order

    @app.post("/orders/{order_id}/accept", response_model=Order)
    def accept_order(order_id: str) -> dict:
        """pending → accepted. 이미 접수된 주문은 409로 거절해 중복 생산을 막는다."""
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

    @app.post("/production", status_code=201)
    def report_production(report: ProductionReport) -> dict:
        """출고 실적 기록. 외부 주문이면 완료 수량을 누적하고, 다 채우면 done 처리한다."""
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

    @app.get("/production/summary")
    def production_summary(by_source: bool = False) -> dict:
        """색상별 누적 실적.
        - 기본: {"Green": 12, "Red": 7}
        - by_source=true: {"Green": {"manual": 8, "external": 4}}
        """
        totals: dict[str, int] = defaultdict(int)
        by_src: dict[str, dict[str, int]] = defaultdict(lambda: {"manual": 0, "external": 0})

        for rec in store.snapshot()["production"]:
            totals[rec["color"]] += rec["qty"]
            source = "manual" if rec["order_id"].startswith(MANUAL_PREFIX) else "external"
            by_src[rec["color"]][source] += rec["qty"]

        return dict(by_src) if by_source else dict(totals)

    return app


app = create_app(JsonStore(Path(os.environ.get("MES_DATA_PATH", DEFAULT_DATA_PATH))))
