// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/DFGA_CombineTire.h"
#include "ControlRigComponent.h"
#include "Robot/DFRobotArm.h"
#include "Robot/DFAGV.h"
#include "Vehicle/DFVehicleBase.h"
#include "Components/StaticMeshComponent.h"
#include "DFGameplayTags.h"

UDFGA_CombineTire::UDFGA_CombineTire()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	EControl = FName("Robot1_End_ctrl");
}

void UDFGA_CombineTire::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	Owner = Cast<ADFRobotArm>(ActorInfo->AvatarActor);
	if (!Owner || !Owner->TargetAGV || !Owner->TargetAGV->AttachVehicle)
	{
		//UE_LOG(LogTemp, Warning, TEXT("GA_Combine : 오너/타겟 AGV/차체가 유효하지 않습니다"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	RigComp = Owner->ControlRigComponent;
	TargetAGV = Owner->TargetAGV;
	TargetVehicle = TargetAGV->AttachVehicle;

	// 결합 단계(앞/뒤)와 로봇암 방향(좌/우)으로 소켓 결정
	const bool bFront = Owner->PhaseTag.MatchesTag(DFGameplayTags::RobotArm_CombinePhase_Front);
	const bool bBack = Owner->PhaseTag.MatchesTag(DFGameplayTags::RobotArm_CombinePhase_Back);
	const bool bLeft = Owner->TypeTag.MatchesTag(DFGameplayTags::RobotArm_Type_Left);
	const bool bRight = Owner->TypeTag.MatchesTag(DFGameplayTags::RobotArm_Type_Right);

	if ((bFront || bBack) && (bLeft || bRight))
	{
		if (bFront)
		{
			SocketName = bLeft ? FName("LeftFrontSocket") : FName("RightFrontSocket");
			SocketTagKey = bLeft ? DFGameplayTags::Vehicle_Tire_Front_Left : DFGameplayTags::Vehicle_Tire_Front_Right;
		}
		else
		{
			SocketName = bLeft ? FName("LeftBackSocket") : FName("RightBackSocket");
			SocketTagKey = bLeft ? DFGameplayTags::Vehicle_Tire_Back_Left : DFGameplayTags::Vehicle_Tire_Back_Right;
		}

		TargetLocation = TargetVehicle->Chassis->GetSocketLocation(SocketName);
	}

	// 블루프린트에서 보간이동 진행
	K2_ActivateAbility();
}

void UDFGA_CombineTire::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UDFGA_CombineTire::OnEndMoveFinished(FTransform NewTransform)
{
	if (RigComp)
	{
		RigComp->SetControlTransform(EControl, NewTransform, EControlRigComponentSpace::WorldSpace);
	}

	if (TargetVehicle && Owner)
	{
		// 타이어 해당위치 결합상태를 true로
		TargetVehicle->TireCombineMap.FindOrAdd(SocketTagKey) = true;
		// 타이어 해당위치 메시 활성화
		if (UStaticMeshComponent* TireMesh = TargetVehicle->TireVisibleMap.FindRef(SocketTagKey))
		{
			TireMesh->SetVisibility(true);
		}
		// 오너(로봇암)의 시각화를 위한 타이어 다시 비활성화
		Owner->PreviewTire->SetVisibility(false);
	}

	if (Owner)
	{
		Owner->NotifySubAbilityFinished();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
