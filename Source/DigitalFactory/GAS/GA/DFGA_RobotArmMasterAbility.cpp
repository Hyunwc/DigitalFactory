// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/DFGA_RobotArmMasterAbility.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "Robot/DFRobotArm.h"
#include "Robot/DFAGV.h"
#include "DFGameplayTags.h"

UDFGA_RobotArmMasterAbility::UDFGA_RobotArmMasterAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	CurrentPhase = ERobotArmPhase::Idle;
}

void UDFGA_RobotArmMasterAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	Owner = Cast<ADFRobotArm>(ActorInfo->AvatarActor.Get());

	if (!Owner)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	Owner->ActiveMaster = this; 


	CurrentPhase = ERobotArmPhase::FindRotate;
	NextAbility(); // 첫 번째 어빌리티 시작
}

void UDFGA_RobotArmMasterAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (Owner && Owner->ActiveMaster == this)
	{
		Owner->ActiveMaster = nullptr;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UDFGA_RobotArmMasterAbility::NextAbility()
{
	UDFAbilitySystemComponent* DFASC = Owner->GetDFAbilitySystemComponent();
	if (!DFASC)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (CurrentPhase == ERobotArmPhase::Finished)
	{
		// 종료 전에 로봇암 데이터 초기화
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	FGameplayAbilitySpecHandle TargetHandle;
	
	switch (CurrentPhase)
	{
	case ERobotArmPhase::FindRotate:
		TargetHandle = Owner->FindSpecHandle;
		break;
	case ERobotArmPhase::TargetAttach:
		TargetHandle = Owner->TargetAttachSpecHandle;
		break;
	case ERobotArmPhase::ReturnToHome:
		TargetHandle = Owner->ReturnToHomeSpecHandle;
		break;
	case ERobotArmPhase::CombineTire:
		TargetHandle = Owner->CombineSpecHandle;
		break;
	default:
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (!TargetHandle.IsValid())
	{
		//UE_LOG(LogTemp, Warning, TEXT("마스터 : 어빌리티 핸들 invalid"));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (!DFASC->TryActivateAbility(TargetHandle))
	{
		//UE_LOG(LogTemp, Warning, TEXT("마스터 : 서브 활성화 실패"));
	}
}

void UDFGA_RobotArmMasterAbility::OnAbilityEnded()
{

	// 여기에 들어온다는 것은 뒷바퀴 결합하고 복귀했다는 뜻
	if (CurrentPhase == ERobotArmPhase::ReturnToHome && 
		Owner->PhaseTag.MatchesTag(DFGameplayTags::RobotArm_CombinePhase_Finish))
	{
		// 여기서 완전히 종료
		//UE_LOG(LogTemp, Log, TEXT("마스터어빌리티 : 이제 완전 끝났으니까 신호를보내줄게"));
		OnFinishTireAssembly.Broadcast(Owner->TypeTag, true);
		Owner->PhaseTag = DFGameplayTags::RobotArm_CombinePhase_Front;
		CurrentPhase = ERobotArmPhase::Finished;
	}

	if (CurrentPhase == ERobotArmPhase::CombineTire)
	{
		if (Owner->PhaseTag.MatchesTag(DFGameplayTags::RobotArm_CombinePhase_Front))
		{
			CurrentPhase = ERobotArmPhase::FindRotate;
			Owner->PhaseTag = DFGameplayTags::RobotArm_CombinePhase_Back;
		}
		else
		{
			// 작업 완료한 상태
			CurrentPhase = ERobotArmPhase::ReturnToHome;
			Owner->PhaseTag = DFGameplayTags::RobotArm_CombinePhase_Finish;
		}
	}
	else
	{
		CurrentPhase = static_cast<ERobotArmPhase>(static_cast<uint8>(CurrentPhase) + 1);
	}

	NextAbility();
}

