// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MES/DFMESTypes.h"
#include "DFStruct.generated.h"

// 주문 정보가 담길 구조체
USTRUCT(BlueprintType)
struct FDFOrderSpec
{
	GENERATED_BODY()

	// 주문할 차량의 색상
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Order")
	FLinearColor OrderColor = FLinearColor(0, 0, 0, 0);

	// 주문 수량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Order")
	int32 OrderQuantity = 0;

	// 주문 식별자: 외부 주문은 "ORD-0001", 수동 주문은 "MANUAL-..."
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Order")
	FString OrderId;

	// 주문 출처 (기본값 Manual이라 기존 BP의 Make 노드는 수정 없이 수동 주문으로 시작
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Order")
	EDFOrderSource Source = EDFOrderSource::Manual;
};


