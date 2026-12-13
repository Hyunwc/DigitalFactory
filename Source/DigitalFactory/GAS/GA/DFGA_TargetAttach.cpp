// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/DFGA_TargetAttach.h"
#include "ControlRigComponent.h"
#include "GameFramework/Actor.h"
#include "Robot/DFRobotArm.h"
#include "Components/MeshComponent.h"

UDFGA_TargetAttach::UDFGA_TargetAttach()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	EControl = FName("Robot1_End_ctrl");
}

void UDFGA_TargetAttach::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 소유자(로봇암) 저장
	Owner = Cast<ADFRobotArm>(ActorInfo->AvatarActor);
	if (!Owner || !Owner->TargetActor)
	{
		//UE_LOG(LogTemp, Warning, TEXT("GA_Attach : 오너 또는 타겟이 유효하지 않습니다"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 컨트롤릭 탐색
	ControlRigComponent = Owner->ControlRigComponent;
	TargetActor = Owner->TargetActor;

	UMeshComponent* Mesh = TargetActor->FindComponentByClass<UMeshComponent>();
	TargetLocation = Mesh ? Mesh->GetSocketLocation(TEXT("TireSocket")) : TargetActor->GetActorLocation();

	K2_ActivateAbility();
}

void UDFGA_TargetAttach::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UDFGA_TargetAttach::OnAttachStart(FTransform NewTransform)
{
	if (ControlRigComponent)
	{
		ControlRigComponent->SetControlTransform(EControl, NewTransform, EControlRigComponentSpace::WorldSpace);
	}

	if (TargetActor && Owner)
	{
		// 이펙터 씬에 부착되어 있는 프리뷰 메시 활성화
		Owner->PreviewTire->SetVisibility(true);
	}

	OnTargetAttachSucceed.Broadcast();

	if (Owner)
	{
		Owner->NotifySubAbilityFinished();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
