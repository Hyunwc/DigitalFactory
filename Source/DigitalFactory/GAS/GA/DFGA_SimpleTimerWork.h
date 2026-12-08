// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayTagContainer.h"
#include "DFGA_SimpleTimerWork.generated.h"

class ADFCellBase;
/**
 * 
 */
UCLASS()
class DIGITALFACTORY_API UDFGA_SimpleTimerWork : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
	UDFGA_SimpleTimerWork();
	
	// 어빌리티 활성화 시 호출되는 함수 (작업 시작)
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	// 어빌리티 취소 시 호출되는 함수 (작업 중단)
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

public:
	// 작업 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Work")
	float WorkDuration;

	// 작업 타이머 핸들
	FTimerHandle WorkTimerHandle;

	// 어빌리티가 발동된 셀 참조 (작업 완료 후 셀에게 알리기 위함)
	UPROPERTY()
	ADFCellBase* OwningCell;

public:
	// 작업 완료시 호출될 함수
	UFUNCTION()
	void OnWorkCompleted();
};
