// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/DFGA_ReturnToHome.h"
#include "ControlRigComponent.h"
#include "Robot/DFRobotArm.h"

UDFGA_ReturnToHome::UDFGA_ReturnToHome()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	EControl = FName("Robot1_End_ctrl");
}

void UDFGA_ReturnToHome::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	Owner = Cast<ADFRobotArm>(ActorInfo->AvatarActor);
	if (!Owner)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	RigComp = Owner->GetComponentByClass<UControlRigComponent>();

	K2_ActivateAbility();
}

void UDFGA_ReturnToHome::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UDFGA_ReturnToHome::OnEndReturnToHomeFinished(FTransform HomeTransform)
{
	if (RigComp)
	{
		RigComp->SetControlTransform(EControl, HomeTransform, EControlRigComponentSpace::WorldSpace);
	}

	//UE_LOG(LogTemp, Log, TEXT("GA_Return : 복귀 완료"));

	if (Owner)
	{
		Owner->NotifySubAbilityFinished();
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
