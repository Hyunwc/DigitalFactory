// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/DFAbilitySystemComponent.h"
#include "DFGameplayTags.h"

UDFAbilitySystemComponent::UDFAbilitySystemComponent()
{
}

bool UDFAbilitySystemComponent::HasCellState(FGameplayTag StateTag) const
{
	if (!StateTag.IsValid())
	{
		return false;
	}

	return HasMatchingGameplayTag(StateTag);
}

bool UDFAbilitySystemComponent::SetCellState(FGameplayTag NewStateTag)
{
	if (!NewStateTag.IsValid())
	{
		return false;
	}
	
	// 현재 존재하는 태그 모두 제거
	RemoveLooseGameplayTag(DFGameplayTags::Cell_State_Free);
	RemoveLooseGameplayTag(DFGameplayTags::Cell_State_Pending);
	RemoveLooseGameplayTag(DFGameplayTags::Cell_State_Working);

	// 새로운 상태 추가
	AddLooseGameplayTag(NewStateTag);

	OnCellStateChanged.Broadcast(NewStateTag);
	return true;
}

void UDFAbilitySystemComponent::AddInitialCellStateTags(const FGameplayTagContainer& InitialTags)
{
	for (const FGameplayTag& Tag : InitialTags)
	{
		if (Tag.IsValid())
		{
			AddLooseGameplayTag(Tag);
		}
	}
}

FGameplayTag UDFAbilitySystemComponent::GetCurrentCellStateTag() const
{
	if (HasCellState(DFGameplayTags::Cell_State_Working))
	{
		return DFGameplayTags::Cell_State_Working;
	}
	if (HasCellState(DFGameplayTags::Cell_State_Pending))
	{
		return DFGameplayTags::Cell_State_Pending;
	}
	if (HasCellState(DFGameplayTags::Cell_State_Free))
	{
		return DFGameplayTags::Cell_State_Free;
	}
	
	return FGameplayTag();
}
