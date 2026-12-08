// Fill out your copyright notice in the Description page of Project Settings.

#include "AI/BTTask_SetAGVPhase.h"
#include "DFAI.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Robot/DFAGV.h"
#include "AIController.h"
#include "DFGameplayTags.h"

UBTTask_SetAGVPhase::UBTTask_SetAGVPhase()
{
	bCreateNodeInstance = true; // AI가 같은 메모리를 참조하지 않기 위해 개별적인 노드를 만들게 설정
	NodeName = TEXT("Set AGV Phase");
	AGVPhaseKeyName = BBKEY_CURRENTPHASE;
}

EBTNodeResult::Type UBTTask_SetAGVPhase::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp)
	{
		return EBTNodeResult::Failed;
	}

	ADFAGV* AGV = DFAI::GetControlledPawn<ADFAGV>(OwnerComp);
	if (!AGV)
	{
		return EBTNodeResult::Failed;
	}
	
	// Phase를 설정.
	AGV->SetAGVPhaseTag(GetNewPhase(AGV->AGVPhaseTag));

	// 만약 Home이면 State는 복귀 상태로
	if (AGV->AGVPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_Home))
	{
		AGV->SetAGVStateTag(DFGameplayTags::AGV_State_Return);
	}
	return EBTNodeResult::Succeeded;
}

FGameplayTag UBTTask_SetAGVPhase::GetNewPhase(FGameplayTag CurrentPhaseTag)
{	
	// Supply -> Flexible -> Trim -> Inspection -> Load -> Return
	if (CurrentPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_Supply))
	{
		return DFGameplayTags::AGV_Phase_Flexible;
	}
	else if (CurrentPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_Flexible))
	{
		return DFGameplayTags::AGV_Phase_Trim;
	}
	else if (CurrentPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_Trim))
	{
		return DFGameplayTags::AGV_Phase_Inspection;
	}
	else if (CurrentPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_Inspection))
	{
		return DFGameplayTags::AGV_Phase_Load;
	}
	else if (CurrentPhaseTag.MatchesTag(DFGameplayTags::AGV_Phase_Load))
	{
		return DFGameplayTags::AGV_Phase_Home;
	}

	return FGameplayTag();
}
