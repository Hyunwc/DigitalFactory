// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DFMESSettings.generated.h"

/**
 * 
 */
UCLASS(Config = Game, DEfaultConfig, meta =(DisplayName = "MES Client"))
class DIGITALFACTORY_API UDFMESSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDFMESSettings();

	// --- 접속 ---

	UPROPERTY(Config, EditAnywhere, Category = "Connection")
	bool bEnableMES;

	UPROPERTY(Config, EditAnywhere, Category = "Connection")
	FString ServerBaseUrl;

	UPROPERTY(Config, EditAnywhere, Category = "Connection", meta = (ClampMin = "1.0"))
	float PollIntervalSeconds;

	UPROPERTY(Config, EditAnywhere, Category = "Connection", meta = (ClampMin = "0.5"))
	float RequestTimeoutSeconds;
	
	// --- 색상 매핑: 서버 색상 이름 <--> 언리얼 FLinearColor의 단일 정의처 ---
	UPROPERTY(Config, EditAnywhere, Category = "Color")
	TMap<FString, FLinearColor> ColorTable;

	// FLinearColor -> "Green" (가장 가까운 새그 허용 오차 밖이면 빈 문자열)
	UFUNCTION(BlueprintPure, Category = "MES")
	static FString ColorToName(const FLinearColor& Color);

	// "Green" -> FLinearColor (없으면 false)
	UFUNCTION(BlueprintPure, Category = "MES")
	static bool NameToColor(const FString& Name, FLinearColor& OutColor);
};
