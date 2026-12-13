// Fill out your copyright notice in the Description page of Project Settings.

#include "Manager/DFAGVManager.h"
#include "Robot/DFAGV.h"
#include "AI/DFAIController.h"
#include "DFStruct.h"
#include "DFGameplayTags.h"
#include "MES/DFMESSubsystem.h"
#include "MES/DFMESSettings.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

namespace
{
	UDFMESSubsystem* GetMESSubsystem(const AActor* Context)
	{
		const UGameInstance* GameInstance = Context ? Context->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UDFMESSubsystem>() : nullptr;
	}
}

ADFAGVManager::ADFAGVManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ADFAGVManager::BeginPlay()
{
	Super::BeginPlay();

	// 주문을 받을 큐가 이 레벨에 있으므로, 폴링 수명도 매니저(레벨)에 맞춘다
	if (UDFMESSubsystem* MES = GetMESSubsystem(this))
	{
		MES->OnOrderReceived.AddDynamic(this, &ADFAGVManager::HandleExternalOrder);
		MES->StartOrderPolling();
	}
}

void ADFAGVManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UDFMESSubsystem* MES = GetMESSubsystem(this))
	{
		MES->StopOrderPolling();
		MES->OnOrderReceived.RemoveDynamic(this, &ADFAGVManager::HandleExternalOrder);
	}

	Super::EndPlay(EndPlayReason);
}

void ADFAGVManager::CommandWork()
{
	ADFAGV* Target = nullptr;

	for (ADFAGV* AGV : AGVList)
	{
		// 하나라도 찾으면 루프 탈출
		if (AGV && AGV->AGVPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_None))
		{
			Target = AGV;
			break;
		}
	}

	if (!Target)
	{
		//UE_LOG(LogTemp, Error, TEXT("AGVManager : 대기중인 AGV가 없습니다"));
		return;
	}

	if (ADFAIController* AGVAICon = Cast<ADFAIController>(Target->GetController()))
	{
		AGVAICon->RunAI();
	}
	else
	{
		//UE_LOG(LogTemp, Error, TEXT("AGVManager : AICon이 유효하지가 않아"));
	}
}

void ADFAGVManager::StartOrder(FDFOrderSpec Spec)
{
	// 수동 주문(주문 UI)도 외부 주문과 같은 큐를 거친다
	if (Spec.OrderId.IsEmpty())
	{
		// 같은 초에 두 번 주문해도 ID가 겹치지 않도록 일련번호를 붙임
		Spec.OrderId = FString::Printf(TEXT("MANUAL-%s-%d"),
			*FDateTime::UtcNow().ToString(TEXT("%Y%m%d%H%M%S")), ++ManualOrderSeq);
	}
	Spec.Source = EDFOrderSource::Manual;

	EnqueueOrder(Spec);
	DispatchPendingOrders();
}

void ADFAGVManager::HandleAGVIdle()
{
	// 대기 대수 UI는 기존처럼 즉시 갱신
	RenewalIdleAGVCount();

	// 배정은 다음 틱으로 미룸: ResetAGV(BT Task) 실행 도중에 같은 AGV의 AI를
	// 다시 구동하지 않고, Task가 끝난 뒤 깨끗한 상태에서 배정하기 위함
	GetWorldTimerManager().SetTimerForNextTick(this, &ADFAGVManager::DispatchPendingOrders);
}

int32 ADFAGVManager::GetQueuedOrderCount() const
{
	int32 Total = 0;
	for (const FDFOrderSpec& Order : PendingOrders)
	{
		Total += Order.OrderQuantity;
	}
	return Total;
}

void ADFAGVManager::EnqueueOrder(const FDFOrderSpec& Spec)
{
	if (Spec.OrderQuantity <= 0)
	{
		return;
	}

	PendingOrders.Add(Spec);
	UE_LOG(LogTemp, Log, TEXT("AGVManager : 주문 등록 %s (%d대), 대기 총 %d대"),
		*Spec.OrderId, Spec.OrderQuantity, GetQueuedOrderCount());
}

void ADFAGVManager::DispatchPendingOrders()
{
	for (ADFAGV* AGV : AGVList)
	{
		if (PendingOrders.IsEmpty())
		{
			break;
		}

		// 대기중(Phase None)인 AGV만 배정 대상
		if (!AGV || !AGV->AGVPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_None))
		{
			continue;
		}

		ADFAIController* AGVAICon = Cast<ADFAIController>(AGV->GetController());
		if (!AGVAICon)
		{
			//UE_LOG(LogTemp, Error, TEXT("AGVManager : AICon이 유효하지가 않아"));
			continue;
		}

		// 큐 맨 앞 주문에서 1대분을 이 AGV에 배정 (참조로 받아야 남은 수량 감소가 큐에 반영됨)
		FDFOrderSpec& Front = PendingOrders[0];
		AGV->SetAssignedOrder(Front);
		AGVAICon->RunAI();

		Front.OrderQuantity--;
		if (Front.OrderQuantity <= 0)
		{
			PendingOrders.RemoveAt(0);
		}
	}

	RenewalIdleAGVCount();
}

void ADFAGVManager::HandleExternalOrder(const FDFMESOrderDto& Order)
{
	// 서버 DTO(문자열 색상) → 게임 구조체(FLinearColor)로 변환. 모르는 색은 생산하지 않음
	FDFOrderSpec Spec;
	if (!UDFMESSettings::NameToColor(Order.color, Spec.OrderColor))
	{
		UE_LOG(LogTemp, Warning, TEXT("AGVManager : 외부 주문 %s의 색상 %s을 알 수 없어 건너뜁니다"), *Order.order_id, *Order.color);
		return;
	}

	Spec.OrderQuantity = Order.qty;
	Spec.OrderId = Order.order_id;
	Spec.Source = EDFOrderSource::External;

	EnqueueOrder(Spec);
	DispatchPendingOrders();
}

void ADFAGVManager::RenewalIdleAGVCount()
{
	const int32 Count = GetIdleAGVCount();

	//UE_LOG(LogTemp, Log, TEXT("AGVManager : 대기중인 AGV는 %d 대입니다"), Count);

	OnIdleAGVCount.Broadcast(Count);
}

int32 ADFAGVManager::GetIdleAGVCount()
{
	int32 Count = 0;

	for (ADFAGV* AGV : AGVList)
	{
		if (AGV && AGV->AGVPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_None))
		{
			Count++;
		}
	}

	return Count;
}
