// Fill out your copyright notice in the Description page of Project Settings.


#include "Cell/DFCellBase.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TargetPoint.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Robot/DFAGV.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "DFGameplayTags.h"

ADFCellBase::ADFCellBase()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);

	AGVTargetPoint = CreateDefaultSubobject<USceneComponent>(TEXT("Target"));
	AGVTargetPoint->SetupAttachment(Root);

	ASC = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("ASC"));

	DFASC = CreateDefaultSubobject<UDFAbilitySystemComponent>(TEXT("DFS"));

	CellStateTag = DFGameplayTags::Cell_State_Free;
}

void ADFCellBase::BeginPlay()
{
	Super::BeginPlay();

	if (DFASC)
	{
		DFASC->InitAbilityActorInfo(this, this);

		DFASC->AddInitialCellStateTags(InitialCellStateTags);
	}
}

UAbilitySystemComponent* ADFCellBase::GetAbilitySystemComponent() const
{
	return DFASC;
}

UDFAbilitySystemComponent* ADFCellBase::GetDFAbilitySystemComponent() const
{
	return DFASC;
}

void ADFCellBase::StartWork(ADFAGV* TargetAGV)
{
}

bool ADFCellBase::ActivateCellWorkAbility()
{
	if (!DFASC || !CellWorkAbilityClass)
	{
		return false;
	}

	// 이미 부여된 스펙이 있으면 재사용하고, 없을 때만 새로 부여
	FGameplayAbilitySpecHandle AbilityHandle;
	if (const FGameplayAbilitySpec* Spec = DFASC->FindAbilitySpecFromClass(CellWorkAbilityClass))
	{
		AbilityHandle = Spec->Handle;
	}
	else
	{
		AbilityHandle = DFASC->GiveAbility(FGameplayAbilitySpec(CellWorkAbilityClass, 1, 0, this));
	}

	if (!AbilityHandle.IsValid() || !DFASC->TryActivateAbility(AbilityHandle))
	{
		//UE_LOG(LogTemp, Warning, TEXT("Failed to give or activate %s Ability to %s"),
			//*CellWorkAbilityClass->GetName(), *GetName());
		return false;
	}

	return true;
}

void ADFCellBase::SetCellStateTag(FGameplayTag NewTag)
{
	CellStateTag = NewTag;

	OnChangeCellStateTag.Broadcast(CellStateTag);
}

void ADFCellBase::SetCellReservedAGV(ADFAGV* NewAGV)
{
	ReservedAGV = NewAGV;

	OnChangeReservedAGV.Broadcast(ReservedAGV);
}

void ADFCellBase::SetCellWorkingAGV(ADFAGV* NewAGV)
{
	WorkingAGV = NewAGV;

	OnChangeWorkingAGV.Broadcast(WorkingAGV);
}


