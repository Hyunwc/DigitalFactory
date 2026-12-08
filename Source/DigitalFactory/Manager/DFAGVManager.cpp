// Fill out your copyright notice in the Description page of Project Settings.

#include "Manager/DFAGVManager.h"
#include "Robot/DFAGV.h"
#include "AI/DFAIController.h"
#include "DFStruct.h"
#include "DFGameplayTags.h"

ADFAGVManager::ADFAGVManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ADFAGVManager::BeginPlay()
{
	Super::BeginPlay();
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
		UE_LOG(LogTemp, Error, TEXT("AGVManager : 대기중인 AGV가 없습니다"));
		return;
	}

	if (ADFAIController* AGVAICon = Cast<ADFAIController>(Target->GetController()))
	{
		AGVAICon->RunAI();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("AGVManager : AICon이 유효하지가 않아"));
	}
}

void ADFAGVManager::StartOrder(FDFOrderSpec Spec)
{
	int32 AssignedCount = 0;

	for (ADFAGV* AGV : AGVList)
	{
		// 필요한 주문 수량만큼 AGV를 찾았다면 루프 종료
		if (AssignedCount >= Spec.OrderQuantity)
		{
			break;
		}

		// 대기중인 것을 찾아
		if (AGV && AGV->AGVPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_None))
		{
			// AGV에게 색상 할당
			AGV->SetOrderColor(Spec.OrderColor);
			// 컨트롤러 구동
			if (ADFAIController* AGVAICon = Cast<ADFAIController>(AGV->GetController()))
			{
				AGVAICon->RunAI();
				AssignedCount++;
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("AGVManager : AICon이 유효하지가 않아"));
			}
		}
	}

	RenewalIdleAGVCount();
}

void ADFAGVManager::RenewalIdleAGVCount()
{
	const int32 Count = GetIdleAGVCount();

	UE_LOG(LogTemp, Log, TEXT("AGVManager : 대기중인 AGV는 %d 대입니다"), Count);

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
