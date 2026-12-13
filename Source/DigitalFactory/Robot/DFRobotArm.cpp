// Fill out your copyright notice in the Description page of Project Settings.

#include "Robot/DFRobotArm.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "ControlRigComponent.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "ControlRig.h"
#include "RigVMHost.h"
#include "GAS/GA/DFGA_RobotArmMasterAbility.h"
#include "GAS/GA/DFGA_TargetAttach.h"
#include "DFGameplayTags.h"

ADFRobotArm::ADFRobotArm()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	
	EffectorScene = CreateDefaultSubobject<USceneComponent>(TEXT("EffectorScene"));
	EffectorScene->SetupAttachment(Root);

	PreviewTire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tire"));
	PreviewTire->SetupAttachment(EffectorScene);
	PreviewTire->SetVisibility(false);

	Skeletal = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Skeletal"));
	Skeletal->SetupAttachment(Root);

	ControlRigComponent = CreateDefaultSubobject<UControlRigComponent>(TEXT("ControlRig"));
	ControlRigComponent->SetupAttachment(Root);

	SearchComp = CreateDefaultSubobject<USphereComponent>(TEXT("SearchComp"));
	SearchComp->SetupAttachment(Root);

	EndEffectorName = "Robot1_End_ctrl";
	RotatorName = "Robot1_A_ctrl";

	OwnerDuration = 0.0f;

	DFASC = CreateDefaultSubobject<UDFAbilitySystemComponent>(TEXT("DFASC"));
}

void ADFRobotArm::BeginPlay()
{
	Super::BeginPlay();
	
	// 컨트롤릭 스켈레탈에 결합
	ControlRigComponent->AddMappedCompleteSkeletalMesh(Skeletal);

	FTransform EffectorWorldTransform = ControlRigComponent->GetControlTransform(EndEffectorName, EControlRigComponentSpace::WorldSpace);

	// 이펙터 씬의 트랜스폼으로 설정
	EffectorScene->SetWorldTransform(EffectorWorldTransform);

	if (DFASC)
	{
		MasterSpecHandle = DFASC->GiveAbility(FGameplayAbilitySpec(RobotArmMasterAbility, 1, 0, this));
		FindSpecHandle = DFASC->GiveAbility(FGameplayAbilitySpec(FindAbility, 1, 1, this));
		TargetAttachSpecHandle = DFASC->GiveAbility(FGameplayAbilitySpec(TargetAttachAbility, 1, 2, this));
		ReturnToHomeSpecHandle = DFASC->GiveAbility(FGameplayAbilitySpec(ReturnToHomeAbility, 1, 3, this));
		CombineSpecHandle = DFASC->GiveAbility(FGameplayAbilitySpec(CombineTireAbility, 1, 4, this));
	}

	if (ControlRigComponent)
	{
		EndHomeTransform = ControlRigComponent->GetControlTransform(EndEffectorName, EControlRigComponentSpace::WorldSpace);
		AHomeRotate = ControlRigComponent->GetControlRotator(RotatorName, EControlRigComponentSpace::WorldSpace);
	}
}

void ADFRobotArm::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ControlRigComponent)
	{
		FTransform EffectorWorldTransform = ControlRigComponent->GetControlTransform(EndEffectorName, EControlRigComponentSpace::WorldSpace);

		// 이펙터 씬의 트랜스폼으로 설정
		EffectorScene->SetWorldTransform(EffectorWorldTransform);
	}
}

UDFAbilitySystemComponent* ADFRobotArm::GetDFAbilitySystemComponent()
{
	return DFASC;
}

void ADFRobotArm::StartRobotArmAbility()
{
	if (DFASC && TargetAttachSpecHandle.IsValid())
	{
		// 스펙 찾고
		FGameplayAbilitySpec* Spec = DFASC->FindAbilitySpecFromHandle(TargetAttachSpecHandle);
		if (Spec && Spec->GetPrimaryInstance())
		{
			if (UDFGA_TargetAttach* AttachGA = Cast<UDFGA_TargetAttach>(Spec->GetPrimaryInstance()))
			{
				// 기존 바인딩된 델리게이트 해제 후 구독
				AttachGA->OnTargetAttachSucceed.RemoveDynamic(this, &ADFRobotArm::HandleAttachFinished);
				AttachGA->OnTargetAttachSucceed.AddDynamic(this, &ADFRobotArm::HandleAttachFinished);
			}
		}
	}

	if (DFASC && MasterSpecHandle.IsValid())
	{
		bool bActivated = DFASC->TryActivateAbility(MasterSpecHandle);

		// 스펙을 찾고
		FGameplayAbilitySpec* Spec = DFASC->FindAbilitySpecFromHandle(MasterSpecHandle);
		// 어빌리티스펙이 유효하고 활성화된 인스턴스를 가지고 있는지?
		if (Spec && Spec->GetPrimaryInstance())
		{
			if (UDFGA_RobotArmMasterAbility* Master = Cast<UDFGA_RobotArmMasterAbility>(Spec->GetPrimaryInstance()))
			{
				// 중복 바인딩 방지 후 구독
				Master->OnFinishTireAssembly.RemoveDynamic(this, &ADFRobotArm::HandleAbilityFinished);
				Master->OnFinishTireAssembly.AddDynamic(this, &ADFRobotArm::HandleAbilityFinished);
			}
		}

		if (!bActivated)
		{
			//UE_LOG(LogTemp, Warning, TEXT("로봇암 : 마스터 어빌리티 활성화 실패"));
		}
	}
}

void ADFRobotArm::NotifySubAbilityFinished()
{
	if (ActiveMaster)
	{
		ActiveMaster->OnAbilityEnded();
	}
}

void ADFRobotArm::HandleAbilityFinished(FGameplayTag OwnerTag, bool bFinished)
{
	//UE_LOG(LogTemp, Warning, TEXT("로봇암 : 마스터 어빌리티에게 끝났단 신호받음. 다음 구독자에게 보냄"));

	TargetActor = nullptr;
	TargetAGV = nullptr;
	PhaseTag = DFGameplayTags::RobotArm_CombinePhase_Front;
	OnRobotArmFinished.Broadcast(OwnerTag, bFinished);
}

void ADFRobotArm::HandleAttachFinished()
{
	// 타이어 준비해놓으라고 신호를 보냄
	OnReadyTireSpawn.Broadcast(TypeTag);
}

