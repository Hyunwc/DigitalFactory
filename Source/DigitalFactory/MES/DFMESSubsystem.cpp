// Fill out your copyright notice in the Description page of Project Settings.


#include "MES/DFMESSubsystem.h"
#include "MES/DFMESSettings.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "JsonObjectConverter.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "Engine/World.h"

UDFMESSubsystem* UDFMESSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UDFMESSubsystem>() : nullptr;
}

void UDFMESSubsystem::Deinitialize()
{
	// 게임 인스턴스가 사라질 때 타이머가 남아 있지 않도록 정리
	StopOrderPolling();

	Super::Deinitialize();
}

// ------------------------------------------------------------
// 공개 API
// ------------------------------------------------------------

void UDFMESSubsystem::StartOrderPolling()
{
	if (!IsEnabled())
	{
		return;
	}

	// 시작 직후 첫 폴링까지 주기만큼 기다리지 않도록 즉시 한 번 실행
	PollOrders();

	// Tick이 아닌 타이머를 쓰는 이유: 5초 주기 작업이라 매 프레임 검사할 필요가 없음
	const float Interval = GetDefault<UDFMESSettings>()->PollIntervalSeconds;
	GetGameInstance()->GetTimerManager().SetTimer(PollTimerHandle, this, &UDFMESSubsystem::PollOrders, Interval, true);
}

void UDFMESSubsystem::StopOrderPolling()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetTimerManager().ClearTimer(PollTimerHandle);
	}
}

void UDFMESSubsystem::FetchSummary()
{
	if (!IsEnabled())
	{
		return;
	}

	SendRequest(TEXT("GET"), TEXT("/production/summary?by_source=true"), FString(),
		[this](bool bConnected, int32 ResponseCode, const FString& Body)
		{
			if (!bConnected || !EHttpResponseCodes::IsOk(ResponseCode))
			{
				return;
			}

			// 응답 최상위가 배열/구조체가 아닌 "맵"이라 FJsonObjectConverter 대신 직접 파싱
			// 예) { "Green": { "manual": 8, "external": 4 } }
			TSharedPtr<FJsonObject> Root;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
			if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("DFMESSubsystem : summary 응답 파싱 실패 %s"), *Body);
				return;
			}

			FDFMESSummary Summary;
			for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : Root->Values)
			{
				const TSharedPtr<FJsonObject>* Counts = nullptr;
				if (!Pair.Value->TryGetObject(Counts))
				{
					continue;
				}

				int32 Manual = 0;
				int32 External = 0;
				(*Counts)->TryGetNumberField(TEXT("manual"), Manual);
				(*Counts)->TryGetNumberField(TEXT("external"), External);

				Summary.ManualCounts.Add(Pair.Key, Manual);
				Summary.ExternalCounts.Add(Pair.Key, External);
			}

			OnSummaryLoaded.Broadcast(Summary);
		});
}

void UDFMESSubsystem::ReportProduction(const FDFMESProductionDto& Record)
{
	if (!IsEnabled())
	{
		return;
	}

	FString Json;
	FJsonObjectConverter::UStructToJsonObjectString(Record, Json);

	SendRequest(TEXT("POST"), TEXT("/production"), Json,
		[OrderId = Record.order_id](bool bConnected, int32 ResponseCode, const FString& Body)
		{
			// 보고 실패 시 재전송하지 않고 기록만 남김 (재전송 큐는 확장 항목)
			if (bConnected && !EHttpResponseCodes::IsOk(ResponseCode))
			{
				UE_LOG(LogTemp, Warning, TEXT("DFMESSubsystem : 실적 보고 거절 %s (%d) %s"), *OrderId, ResponseCode, *Body);
			}
		});
}

// ------------------------------------------------------------
// 내부 구현
// ------------------------------------------------------------

void UDFMESSubsystem::SendRequest(const FString& Verb, const FString& Path, const FString& Body, FResponseHandler OnComplete)
{
	const UDFMESSettings* Settings = GetDefault<UDFMESSettings>();

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Settings->ServerBaseUrl + Path);
	Request->SetVerb(Verb);
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetTimeout(Settings->RequestTimeoutSeconds);
	if (!Body.IsEmpty())
	{
		Request->SetContentAsString(Body);
	}

	// 응답은 비동기로 도착하므로 그 사이 Subsystem이 사라졌을 수 있다(PIE 종료 등).
	// 강한 참조 대신 Weak 포인터를 캡처해서, 사라졌으면 아무것도 하지 않는다.
	TWeakObjectPtr<UDFMESSubsystem> WeakThis(this);

	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis, Verb, Path, OnComplete = MoveTemp(OnComplete)](FHttpRequestPtr, FHttpResponsePtr Response, bool bProcessedSuccessfully)
		{
			UDFMESSubsystem* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}

			// HTTP 에러 코드(404, 409 등)도 "서버에 도달했다"는 뜻이므로 연결된 것으로 본다
			const bool bConnected = bProcessedSuccessfully && Response.IsValid();
			Self->SetConnectionState(bConnected ? EDFMESConnectionState::Connected : EDFMESConnectionState::Disconnected);

			if (!bConnected)
			{
				UE_LOG(LogTemp, Warning, TEXT("DFMESSubsystem : 서버 응답 없음 %s %s"), *Verb, *Path);
			}

			// 실패해도 핸들러는 반드시 호출 → 호출부가 진행 중 상태(InFlightOrderIds 등)를 정리할 수 있게
			OnComplete(bConnected,
				bConnected ? Response->GetResponseCode() : 0,
				bConnected ? Response->GetContentAsString() : FString());
		});

	Request->ProcessRequest();
}

void UDFMESSubsystem::PollOrders()
{
	SendRequest(TEXT("GET"), TEXT("/orders?status=pending"), FString(),
		[this](bool bConnected, int32 ResponseCode, const FString& Body)
		{
			if (!bConnected || !EHttpResponseCodes::IsOk(ResponseCode))
			{
				return;
			}

			// 응답 최상위가 배열이라 JsonArrayStringToUStruct로 바로 DTO 배열로 변환
			TArray<FDFMESOrderDto> Orders;
			if (!FJsonObjectConverter::JsonArrayStringToUStruct(Body, &Orders))
			{
				UE_LOG(LogTemp, Warning, TEXT("DFMESSubsystem : 주문 목록 파싱 실패 %s"), *Body);
				return;
			}

			for (const FDFMESOrderDto& Order : Orders)
			{
				// 이전 폴링에서 보낸 accept 요청이 아직 진행 중이면 건너뜀
				if (!InFlightOrderIds.Contains(Order.order_id))
				{
					AcceptOrder(Order);
				}
			}
		});
}

void UDFMESSubsystem::AcceptOrder(const FDFMESOrderDto& Order)
{
	InFlightOrderIds.Add(Order.order_id);

	const FString Path = FString::Printf(TEXT("/orders/%s/accept"), *Order.order_id);

	// Order는 값으로 캡처: 응답이 올 때쯤엔 원본 배열이 이미 사라졌음
	SendRequest(TEXT("POST"), Path, FString(),
		[this, Order](bool bConnected, int32 ResponseCode, const FString& Body)
		{
			// 성공/실패와 관계없이 먼저 진행 중 목록에서 제거 (서버가 꺼졌던 주문도 다음 폴링에서 재시도 가능)
			InFlightOrderIds.Remove(Order.order_id);

			if (!bConnected)
			{
				return;
			}

			if (EHttpResponseCodes::IsOk(ResponseCode))
			{
				// 접수 성공한 주문만 게임 쪽에 알림 → 서버 기준으로 한 번만 생산됨
				OnOrderReceived.Broadcast(Order);
			}
			else if (ResponseCode == EHttpResponseCodes::Conflict)
			{
				// 409: 이미 다른 곳에서 접수된 주문. 정상 상황이므로 Log 레벨
				UE_LOG(LogTemp, Log, TEXT("DFMESSubsystem : 이미 접수된 주문 %s"), *Order.order_id);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("DFMESSubsystem : 주문 접수 실패 %s (%d) %s"), *Order.order_id, ResponseCode, *Body);
			}
		});
}

void UDFMESSubsystem::SetConnectionState(EDFMESConnectionState NewState)
{
	// 상태가 바뀔 때만 알림 → 매 폴링마다 UI를 갱신하지 않도록
	if (ConnectionState == NewState)
	{
		return;
	}

	ConnectionState = NewState;
	UE_LOG(LogTemp, Log, TEXT("DFMESSubsystem : 연결 상태 변경 → %s"), *UEnum::GetValueAsString(NewState));

	OnConnectionStateChanged.Broadcast(NewState);
}

bool UDFMESSubsystem::IsEnabled() const
{
	return GetDefault<UDFMESSettings>()->bEnableMES;
}
