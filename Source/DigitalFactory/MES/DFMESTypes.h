// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DFMESTypes.generated.h"

// 주문 출처: 작업현황 UI에서 수동/외부를 구분하기 위함
UENUM(BlueprintType)
enum class EDFOrderSource : uint8
{
	Manual	 UMETA(DisplayName = "수동"),
	External UMETA(DisplayName = "외부(MES)")
};

// MES 서버 연결 상태
UENUM(BlueprintType)
enum class EDFMESConnectionState : uint8
{
	Unknown,		// 아직 요청을 보낸 적 없음
	Connected,		// 마지막 요청에 서버가 응답함
	Disconnected	// 마지막 요청이 서버에 도달하지 못함
};

/*
*	서버 계약용 DTO : GET /orders 응답 원소
*	필드명을 snake_case로 둔 이유:
*	FJsonObjectConverter가 UPROPERTY 이름을 그대로 JSON 케이스로 쓰기 때문에,
*   서버 JSON(order_id)과 1:1로 맞추고 게임용 구조체(FDFOrderSpec)와는 분리한다.
*/

USTRUCT(BlueprintType)
struct FDFMESOrderDto
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MES")
	FString order_id;

	UPROPERTY(BlueprintReadOnly, Category = "MES")
	FString color;

	UPROPERTY(BlueprintReadOnly, Category = "MES")
	int32 qty = 0;
};

// 서버 계약용 DTO: FOST /production 요청 본문
USTRUCT(BlueprintType)
struct FDFMESProductionDto
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "MES")
	FString order_id;

	UPROPERTY(BlueprintReadWrite, Category = "MES")
	FString color;

	UPROPERTY(BlueprintReadWrite, Category = "MES")
	int32 qty = 1;

	// FDateTime이 아니라 FString으로 둔 이유: 서버가 ISO_8601 형식을 기대함
	UPROPERTY(BlueprintReadWrite, Category = "MES")
	FString completed_at;
};

USTRUCT(BlueprintType)
struct FDFMESSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MES")
	TMap<FString, int32> ManualCounts;

	UPROPERTY(BlueprintReadOnly, Category = "MES")
	TMap<FString, int32> ExternalCounts;
};
