// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MES/DFMESTypes.h"
#include "DFLoadCarManager.generated.h"

class ADFVehicleBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChangeCarStatus, FLinearColor, Color, int32, NewCount);
// 출처별 카운트를 함께 알려주는 UI용(기존 OnChangeCarStatus는 합계용으로 유지)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnChangeCarStatusBySource, FLinearColor, Color, int32, ManualCount, int32, ExternalCount);

UCLASS()
class DIGITALFACTORY_API ADFLoadCarManager : public AActor
{
	GENERATED_BODY()
	
public:	
	ADFLoadCarManager();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car")
	TMap<FLinearColor, int32> CacheCompleteCarMap;

	UPROPERTY(BlueprintAssignable)
	FOnChangeCarStatus OnChangeCarStatus;

	// 출처별 완료 대수 (CacheCompleteCarMap = 두 맵의 합계)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Car")
	TMap<FLinearColor, int32> ManualCountMap;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Car")
	TMap<FLinearColor, int32> ExternalCountMap;

	UPROPERTY(BlueprintAssignable)
	FOnChangeCarStatusBySource OnChangeCarStatusBySource;

public:
	UFUNCTION(BlueprintCallable)
	void CacheCarStatus(FLinearColor Color);

private:
	UFUNCTION()
	void HandleVehicleShipped(ADFVehicleBase* Vehicle);

	UFUNCTION()
	void HandleSummaryLoaded(const FDFMESSummary& Summary);

	// 한 색상의 합계/출처별 값을 UI에 알림(출고 복원 공용)
	void BroadcastColorStatus(const FLinearColor& Color);
};
