// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/DFGA_Inspection.h"
#include "Cell/DFCellBase.h"
#include "Robot/DFAGV.h"
#include "Vehicle/DFVehicleBase.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "DFGameplayTags.h"

UDFGA_Inspection::UDFGA_Inspection()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UDFGA_Inspection::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 셀 참조 
	OwningCell = Cast<ADFCellBase>(ActorInfo->OwnerActor.Get());
	if (!OwningCell || !OwningCell->GetDFAbilitySystemComponent())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	OwningCell->GetDFAbilitySystemComponent()->SetCellState(DFGameplayTags::Cell_State_Working);
	//UE_LOG(LogTemp, Log, TEXT("GA_Inspection : 검차 작업 시작할게요!!"));

	TargetAGV = OwningCell->WorkingAGV;
	TargetVehicle = TargetAGV ? TargetAGV->AttachVehicle : nullptr;

	// 바퀴 결합상태 탐색 (로그 용도. 이후 처리는 블루프린트에서 진행)
	bool bAllTiresCombined = true;
	if (TargetVehicle)
	{
		for (const auto& El : TargetVehicle->TireCombineMap)
		{
			if (!El.Value)
			{
				bAllTiresCombined = false;
				break;
			}
		}
	}

	if (bAllTiresCombined)
	{
		//UE_LOG(LogTemp, Log, TEXT("GA_Inspection : 문제 없네요~"));
	}
	else
	{
		//UE_LOG(LogTemp, Log, TEXT("GA_Inspection : 앗 타이어 결합이 잘못됐는데요?"));
	}

	// 블루프린트 이벤트는 한 번만 호출
	K2_ActivateAbility();
}

void UDFGA_Inspection::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 이미 종료되었으면 다시 처리 x
	if (!IsActive())
	{
		return;
	}

	// 작업 종료 태그 적용
	if (OwningCell && OwningCell->GetDFAbilitySystemComponent())
	{
		OwningCell->GetDFAbilitySystemComponent()->SetCellState(DFGameplayTags::Cell_State_Free);

		// 작업이 완료되었음을 델리게이트를 통해 알림
		OwningCell->OnCellWorkComplete.Broadcast(OwningCell);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
