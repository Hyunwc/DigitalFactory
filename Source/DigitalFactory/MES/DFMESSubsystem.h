// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MES/DFMESTypes.h"
#include "DFMESSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMESOrderReceived, const FDFMESOrderDto&, Order);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMESSummaryLoaded, const FDFMESSummary&, Summary);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMESConnectionStateChanged, EDFMESConnectionState, NewState);
/**
 * 
 */
UCLASS()
class DIGITALFACTORY_API UDFMESSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	// 액터 등 월드에 있는 오브젝트에서 Subsystem을 꺼내는 공용 헬퍼 (없으면 nullptr)
	static UDFMESSubsystem* Get(const UObject* WorldContextObject);

	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "MES")
	void StartOrderPolling();

	UFUNCTION(BlueprintCallable, Category = "MES")
	void StopOrderPolling();

	UFUNCTION(BlueprintCallable, Category = "MES")
	void FetchSummary();

	UFUNCTION(BlueprintCallable, Category = "MES")
	void ReportProduction(const FDFMESProductionDto& Record);

	UFUNCTION(BlueprintPure, Category = "MES")
	EDFMESConnectionState GetConnectionState() const { return ConnectionState; }

	UPROPERTY(BlueprintAssignable, Category ="MES")
	FOnMESOrderReceived OnOrderReceived;

	UPROPERTY(BlueprintAssignable, Category = "MES")
	FOnMESSummaryLoaded OnSummaryLoaded;

	UPROPERTY(BlueprintAssignable, Category = "MES")
	FOnMESConnectionStateChanged OnConnectionStateChanged;

private:
	// bConnected : 서버에서 응답을 받았는지 여부 (HTTP 에러 코드도 응답으로 간주)
	using FResponseHandler = TFunction<void(bool bConnected, int32 ResponseCode, const FString& Body)>;

	void SendRequest(const FString& Verb, const FString& Path, const FString& Body, FResponseHandler OnComplete);
	void PollOrders();
	void AcceptOrder(const FDFMESOrderDto& Order);
	void SetConnectionState(EDFMESConnectionState NewState);
	bool IsEnabled() const;

	FTimerHandle PollTimerHandle;
	TSet<FString> InFlightOrderIds; // accept 응답을 기다리는 주문 (중복 접수 방지)
	EDFMESConnectionState ConnectionState = EDFMESConnectionState::Unknown;
};
