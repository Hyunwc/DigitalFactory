// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/DFGA_FindAndRotate.h"
#include "ControlRigComponent.h"
#include "GameFramework/Actor.h"
#include "Robot/DFRobotArm.h"
#include "Components/SphereComponent.h"

UDFGA_FindAndRotate::UDFGA_FindAndRotate()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UDFGA_FindAndRotate::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 소유자(로봇암) 저장
	Owner = Cast<ADFRobotArm>(ActorInfo->AvatarActor);
	if (!Owner)
	{
		//UE_LOG(LogTemp, Warning, TEXT("GA_Find : 오너가 유효하지 않습니다"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 컨트롤릭 탐색
	ControlRigComponent = Owner->GetComponentByClass<UControlRigComponent>();

	// 타겟 탐색
	USphereComponent* SearchSphere = Owner->FindComponentByClass<USphereComponent>();
	if (!SearchSphere)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	TArray<AActor*> OverlappingActors;
	SearchSphere->GetOverlappingActors(OverlappingActors);

	if (OverlappingActors.Num() == 0)
	{
		//UE_LOG(LogTemp, Warning, TEXT("GA_Find : %s 주변에 타겟이 없습니다"), *Owner->GetName());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	TargetActor = OverlappingActors[0];
	Owner->TargetActor = TargetActor;
	TargetLocation = TargetActor->GetActorLocation();

	// 현재는 타겟 탐색만 수행 (회전 로직은 미구현)
	Owner->NotifySubAbilityFinished();
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UDFGA_FindAndRotate::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UDFGA_FindAndRotate::OnRotationFinished(FRotator FinalRotation)
{
	if (ControlRigComponent)
	{
		ControlRigComponent->SetControlTransform(TEXT("Robot1_End_ctrl"), EndTransform, EControlRigComponentSpace::WorldSpace);
	}

	if (Owner)
	{
		Owner->NotifySubAbilityFinished();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
