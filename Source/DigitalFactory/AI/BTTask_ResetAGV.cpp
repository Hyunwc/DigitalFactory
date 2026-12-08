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
	AGV->SetOrderColor(FLinearColor(0, 0, 0, 0));

	// 매니저의 GetIdleCount 호출시켜서 작업가능한 수량 갱신
	if (ADFAGVManager* Manager = Cast<ADFAGVManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ADFAGVManager::StaticClass())))
	{
		Manager->RenewalIdleAGVCount();
	}

	return EBTNodeResult::Succeeded;
}
