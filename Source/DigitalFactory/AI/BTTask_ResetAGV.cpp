// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTTask_ResetAGV.h"
#include "AI/DFAI.h"
#include "Robot/DFAGV.h"
#include "AIController.h"
#include "Manager/DFAGVManager.h"
#include "Kismet/GameplayStatics.h"
#include "DFGameplayTags.h"

UBTTask_ResetAGV::UBTTask_ResetAGV()
{
	bCreateNodeInstance = true; // AI가 같은 메모리를 참조하지 않기 위해 개별적인 노드를 만들게 설정
	NodeName = TEXT("ResetAGV");
}

EBTNodeResult::Type UBTTask_ResetAGV::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	ADFAGV* AGV = DFAI::GetControlledPawn<ADFAGV>(OwnerComp);
	if (!AGV)
	{
		return EBTNodeResult::Failed;
	}

	AGV->SetAGVPhaseTag(DFGameplayTags::AGV_Phase_None);
	AGV->SetAGVStateTag(DFGameplayTags::AGV_State_Idle);
	// 빈 주문으로 초기화 (색상도 (0,0,0,0)이 되어 기존 동작과 동일)
	AGV->SetAssignedOrder(FDFOrderSpec());

	// 매니저에 복귀를 알림 → 대기 수량 갱신 + 큐에 남은 주문 배정
	if (ADFAGVManager* Manager = Cast<ADFAGVManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ADFAGVManager::StaticClass())))
	{
		Manager->HandleAGVIdle();
	}

	return EBTNodeResult::Succeeded;
}
