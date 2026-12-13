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
    color: Color
    qty: int = Field(ge=1, le=100)


class Order(BaseModel):
    """언리얼이 받는 주문 형식 (FDFMESOrderDto와 필드명이 같아야 함)."""
    order_id: str
    color: Color
    qty: int


class ProductionReport(BaseModel):
    """출고 실적 보고 (FDFMESProductionDto와 필드명이 같아야 함)."""
    order_id: str
    color: Color
    qty: int = Field(ge=1)
    completed_at: datetime
