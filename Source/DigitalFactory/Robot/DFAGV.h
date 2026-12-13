// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "DFStruct.h"
#include "DFAGV.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UFloatingPawnMovement;
class UDFAbilitySystemComponent;
class UGameplayAbility;
class ADFVehicleBase;
class ADFCellBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeAGVPhase, FGameplayTag, NewPhaseTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeAGVState, FGameplayTag, NewStateTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeAGVCurrentCell, ADFCellBase*, CurrentCell);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChangeAGVOrderColorDelegate, FLinearColor, NewColor);

UCLASS()
class DIGITALFACTORY_API ADFAGV : public ACharacter
{
	GENERATED_BODY()

public:
	ADFAGV();

public:
	virtual UDFAbilitySystemComponent* GetDFAbilitySystemComponent() const;

public:
	// DF ASC
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	UDFAbilitySystemComponent* DFASC;

	// AGV의 Phase를 나타내는 태그
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GAS | Phase")
	FGameplayTag AGVPhaseTag;

	// AGV의 State를 나타내는 태그
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GAS | Phase")
	FGameplayTag AGVStateTag;

	// 현재 장착중인 차체 액터
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car")
	ADFVehicleBase* AttachVehicle;

	// 현재 AGV가 작업 중인 셀
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cell")
	ADFCellBase* CurrentCell;

	// 할당받은 주문 색상
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Order")
	FLinearColor OrderColor;

	// AGV 고유의 이름 -> AGVProgress에 이름으로 표시하기 위함
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "UI")
	FName AGVName;

	// 탐색할 셀의 Number
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Cell")
	int32 FindCellNum;

	// AGV List에 추가될 순서
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Cell")
	int32 AGVListNumber;

	// 이 AGV가 생산 중인 주문 (출고 시 실적 보고에 사용)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Order")
	FDFOrderSpec AssignedOrder;

public:
	// AGVPhase가 변경됐음을 알릴 델리게이트
	UPROPERTY(BlueprintAssignable, Category = "AGV")
	FOnChangeAGVPhase OnChangeAGVPhase;

	UPROPERTY(BlueprintAssignable, Category = "AGV")
	FOnChangeAGVState OnChangeAGVState;

	// 현재 작업 중인 셀을 알리는 델리게이트
	UPROPERTY(BlueprintAssignable)
	FOnChangeAGVCurrentCell OnChangeAGVCurrentCell;

	UPROPERTY(BlueprintAssignable)
	FOnChangeAGVOrderColorDelegate OnChangeAGVOrderColor;

public:
	UFUNCTION(BlueprintCallable)
	void SetAGVPhaseTag(FGameplayTag NewPhaseTag);

	UFUNCTION(BlueprintCallable)
	void SetAGVStateTag(FGameplayTag NewStateTag);

	UFUNCTION(BlueprintCallable)
	void SetCurrentCell(ADFCellBase* NewCell);

	UFUNCTION(BlueprintCallable)
	void SetOrderColor(FLinearColor NewOrderColor);

	UFUNCTION(BlueprintCallable)
	void SetAssignedOrder(const FDFOrderSpec& NewOrder);
};
