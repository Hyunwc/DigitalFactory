# MES 더미 서버

DigitalFactory 언리얼 프로젝트와 REST로 연동하는 테스트용 MES 서버입니다.
Python으로 작성했고 FastAPI를 사용합니다. 데이터는 DB 없이 `data/mes_data.json` 파일에 저장합니다.

## 설치 (최초 1회)
Python 3.11 이상이 필요합니다.

```powershell
winget install Python.Python.3.12        # Python이 없다면
cd C:\DigitalFactory\MESServer
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

> Python을 따로 설치하지 않고 UE 5.8에 포함된 Python 3.11로 venv를 만들 수도 있습니다:
> `& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\ThirdParty\Python3\Win64\python.exe" -m venv .venv`

## 실행
```powershell
cd C:\DigitalFactory\MESServer
.\.venv\Scripts\uvicorn.exe main:app --port 8000
```
- venv를 활성화(Activate.ps1)하지 않고 exe를 직접 실행하므로 PowerShell 실행 정책의 영향을 받지 않습니다.
- 종료: 서버를 실행한 터미널에서 `Ctrl + C`
- Swagger UI(브라우저에서 바로 테스트): http://127.0.0.1:8000/docs
- 데이터 초기화: 서버를 끄고 `data\mes_data.json`을 삭제합니다.

## API
| 메서드 | 경로 | 설명 |
|---|---|---|
| GET | `/health` | 상태 확인 |
| GET | `/orders?status=pending` | 대기 주문 목록 `[{"order_id","color","qty"}]` (status: pending / accepted / done) |
| POST | `/orders` | 테스트 주문 추가 `{"color":"Green","qty":3}` → `ORD-0001` 형식으로 ID 자동 부여 |
| POST | `/orders/{order_id}/accept` | 주문 접수. 이미 접수된 주문이면 **409**, 없는 주문이면 404 (중복 생산 방지) |
| POST | `/production` | 출고 실적 보고 `{"order_id","color","qty","completed_at"}`. 수동 주문은 `MANUAL-...` |
| GET | `/production/summary` | 색상별 누적 실적 `{"Green":12,"Red":7}` |
| GET | `/production/summary?by_source=true` | 출처별 누적 실적 `{"Green":{"manual":8,"external":4}}` |

- 색상은 `Black`, `Blue`, `Green`, `Red`, `White` 중 하나여야 합니다. 그 외 값은 422로 거절됩니다. 언리얼의 `MES Client` 설정(ColorTable)과 같은 이름을 씁니다.
- 외부 주문은 실적 보고로 완료 수량이 `qty`에 도달하면 `done`이 됩니다.

## PowerShell로 테스트
```powershell
$api = "http://127.0.0.1:8000"
Invoke-RestMethod -Method Post "$api/orders" -ContentType "application/json" -Body '{"color":"Green","qty":3}'
Invoke-RestMethod "$api/orders?status=pending"
Invoke-RestMethod -Method Post "$api/orders/ORD-0001/accept"
Invoke-RestMethod "$api/production/summary?by_source=true"
```
