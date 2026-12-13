// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "DFStruct.h"
#include "MES/DFMESTypes.h"
#include "DFAGVManager.generated.h"

class ADFAGV;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIdleAGVCountDelegate, int32, IdleAGVCount);

UCLASS()
class DIGITALFACTORY_API ADFAGVManager : public AActor
{
	GENERATED_BODY()
	
public:	
	ADFAGVManager();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:
	// AGV안에 태그가 있기 때문에 TSet으로 관리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AGV")
	TSet<ADFAGV*> AGVList;

	// 작업 타이머 핸들
	FTimerHandle WorkTimer; 

	// 간격
	UPROPERTY(EditAnywhere, Category = "AGV")
	float WorkDuration;

	UPROPERTY(BlueprintAssignable)
	FOnIdleAGVCountDelegate OnIdleAGVCount;

	// 생산 대기 주문 큐 (수동/외부 공통). 각 원소의 OrderQuantity = 남은 생산 수량
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Order")
	TArray<FDFOrderSpec> PendingOrders;

public:
	// 테스트용 함수
	UFUNCTION(CallInEditor, Category = "AGV")
	void CommandWork();

	UFUNCTION(BlueprintCallable, Category = "AGV")
	void StartOrder(FDFOrderSpec Spec);

	// 델리게이트 전용
	UFUNCTION(BlueprintCallable, Category = "AGV")
	void RenewalIdleAGVCount();

	// 읽어오기 전용
	UFUNCTION(BlueprintCallable, Category = "AGV")
	int32 GetIdleAGVCount();

	// AGV가 복귀해 대기 상태가 됐을 때 호출(BTTask_ResetAGV에서)
	UFUNCTION(BlueprintCallable, Category = "Order")
	void HandleAGVIdle();

	// 큐에 남은 총 생산 대수(UI 표시용)
	UFUNCTION(BlueprintPure, Category = "Order")
	int32 GetQueuedOrderCount() const;

private:
	void EnqueueOrder(const FDFOrderSpec& Spec);
	void DispatchPendingOrders();

	// MES Subsystem의 OrderReceived에 바인딩
	UFUNCTION()
	void HandleExternalOrder(const FDFMESOrderDto& Order);

	// 수동 주문 ID 중복 방지용 일렬번호
	int32 ManualOrderSeq = 0;
};
