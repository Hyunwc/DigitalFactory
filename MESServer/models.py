"""API 요청/응답 스키마.

색상 이름은 언리얼 쪽 정의(UDFMESSettings::ColorTable)와 반드시 같은 집합이어야 한다.
"""
from datetime import datetime
from typing import Literal

from pydantic import BaseModel, Field

# 언리얼 프로젝트의 차량 색상(MI_SportsCarBody*)과 1:1로 맞춘 이름
Color = Literal["Black", "Blue", "Green", "Red", "White"]
OrderStatus = Literal["pending", "accepted", "done"]

MANUAL_PREFIX = "MANUAL-"


class OrderCreate(BaseModel):
    """테스트용 주문 추가 요청."""
    color: Color = Field(description="차량 색상 (Black / Blue / Green / Red / White)")
    qty: int = Field(ge=1, le=100, description="생산 대수 (1~100)")

    model_config = {"json_schema_extra": {"example": {"color": "Red", "qty": 2}}}


class Order(BaseModel):
    """주문 정보.

    언리얼(FDFMESOrderDto)은 order_id / color / qty만 읽고 나머지 필드는 무시한다.
    """
    order_id: str = Field(description="주문 ID (외부 주문: ORD-0001 형식)")
    color: Color = Field(description="차량 색상")
    qty: int = Field(description="주문 대수")
    status: OrderStatus = Field(
        description="pending: 접수 대기 / accepted: 언리얼이 접수해 생산 중 / done: 전량 출고 완료")
    completed: int = Field(description="지금까지 출고된 대수")


class ProductionReport(BaseModel):
    """출고 실적 보고 (FDFMESProductionDto와 필드명이 같아야 함)."""
    order_id: str = Field(description="주문 ID. MANUAL-로 시작하면 수동 주문으로 집계")
    color: Color = Field(description="출고된 차량 색상")
    qty: int = Field(ge=1, description="출고 대수 (언리얼은 1대씩 보고)")
    completed_at: datetime = Field(description="출고 시각 (ISO 8601, UTC)")

    model_config = {"json_schema_extra": {"example": {
        "order_id": "ORD-0001", "color": "Red", "qty": 1,
        "completed_at": "2026-12-13T11:46:32Z"}}}
