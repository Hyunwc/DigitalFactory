// Fill out your copyright notice in the Description page of Project Settings.


#include "Manager/DFLoadCarManager.h"
#include "Cell/DFLoadCell.h"
#include "Kismet/GameplayStatics.h"
#include "Vehicle/DFVehicleBase.h"
#include "MES/DFMESSubsystem.h"
#include "MES/DFMESSettings.h"

namespace
{
	UDFMESSubsystem* GetMESSubsystem(const AActor* Context)
	{
		const UGameInstance* GameInstance = Context ? Context->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UDFMESSubsystem>() : nullptr;
	}
}

ADFLoadCarManager::ADFLoadCarManager()
{
	PrimaryActorTick.bCanEverTick = false;

}

void ADFLoadCarManager::BeginPlay()
{
	Super::BeginPlay();

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADFLoadCell::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (ADFLoadCell* LoadCell = Cast<ADFLoadCell>(Actor))
		{
			// 주문 정보까지 필요하므로 색상 델리게이트 대신 차량을 넘기는 델리게이트를 구독
			LoadCell->OnVehicleShipped.AddDynamic(this, &ADFLoadCarManager::HandleVehicleShipped);
			//LoadCell->OnCompleteVehicleStatus.AddDynamic(this, &ADFLoadCarManager::CacheCarStatus);
		}
	}

	// 서버의 누적 실적으로 작업현황 복원 (서버가 꺼져 있으면 응답이 없을 뿐 게임은 0부터 정상 진행)
	if (UDFMESSubsystem* MES = GetMESSubsystem(this))
	{
		MES->OnSummaryLoaded.AddDynamic(this, &ADFLoadCarManager::HandleSummaryLoaded);
		MES->FetchSummary();
	}
}

void ADFLoadCarManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Subsystem은 GameInstance 수명이라 액터보다 오래 살아남음 -> 직접 해제
	if (UDFMESSubsystem* MES = GetMESSubsystem(this))
	{
		MES->OnSummaryLoaded.RemoveDynamic(this, &ADFLoadCarManager::HandleSummaryLoaded);
	}

	Super::EndPlay(EndPlayReason);
}

void ADFLoadCarManager::CacheCarStatus(FLinearColor Color)
{
	// Key에 해당하는 Color가 있으면 Value를 반환. 없으면 Key 추가 및 Value를 0으로
	int32& Count = CacheCompleteCarMap.FindOrAdd(Color, 0);
	Count++;

	OnChangeCarStatus.Broadcast(Color, Count);
}

// 출고 -> 집계 -> 보고
void ADFLoadCarManager::HandleVehicleShipped(ADFVehicleBase* Vehicle)
{
	if (!Vehicle)
	{
		return;
	}

	const FLinearColor Color = Vehicle->Color;
	const FDFOrderSpec& Order = Vehicle->Order;

	// 합계는 기존 함수 재사용 -> 기존 OnChangeCarStatus/UI 흐름 유지
	CacheCarStatus(Color);

	TMap<FLinearColor, int32>& SourceMap =
		(Order.Source == EDFOrderSource::External) ? ExternalCountMap : ManualCountMap;
	SourceMap.FindOrAdd(Color, 0)++;
	BroadcastColorStatus(Color);

	// 서버 보고 (게임 로직은 결과를 기다리지 않음 - 실패해도 로컬 집계는 이미 끝남)
	const FString ColorName = UDFMESSettings::ColorToName(Color);
	if (ColorName.IsEmpty())
	{
		// ColorTable에 없는 색은 서버 계약 위반이므로 보고 하지 않음
		return;
	}

	if (UDFMESSubsystem* MES = GetMESSubsystem(this))
	{
		FDFMESProductionDto Record;
		Record.order_id = Order.OrderId;
		Record.color = ColorName;
		Record.qty = 1;
		Record.completed_at = FDateTime::UtcNow().ToIso8601();
		MES->ReportProduction(Record);
	}
}

void ADFLoadCarManager::HandleSummaryLoaded(const FDFMESSummary& Summary)
{
	// 서버가 실적의 원본이므로 로컬 값을 덮어씀 (누적 += 하면 중복 집계됨)
	auto Restore = [this](const TMap<FString, int32>& Source, TMap<FLinearColor, int32>& Target)
		{
			for (const TPair<FString, int32>& Pair : Source)
			{
				FLinearColor Color;
				if (UDFMESSettings::NameToColor(Pair.Key, Color))
				{
					Target.Add(Color, Pair.Value);
				}
			}
		};

	ManualCountMap.Reset();
	ExternalCountMap.Reset();
	Restore(Summary.ManualCounts, ManualCountMap);
	Restore(Summary.ExternalCounts, ExternalCountMap);

	// 합계 재계산 후 색상마다 UI 갱신
	CacheCompleteCarMap.Reset();
	TSet<FLinearColor> Colors;
	for (const TPair<FLinearColor, int32>& Pair : ManualCountMap) { Colors.Add(Pair.Key); }
	for (const TPair<FLinearColor, int32>& Pair : ExternalCountMap) { Colors.Add(Pair.Key); }

	for (const FLinearColor& Color : Colors)
	{
		const int32 Total = ManualCountMap.FindRef(Color) + ExternalCountMap.FindRef(Color);
		CacheCompleteCarMap.Add(Color, Total);
		OnChangeCarStatus.Broadcast(Color, Total);
		BroadcastColorStatus(Color);
	}
}

void ADFLoadCarManager::BroadcastColorStatus(const FLinearColor& Color)
{
	OnChangeCarStatusBySource.Broadcast(Color, ManualCountMap.FindRef(Color), ExternalCountMap.FindRef(Color));
}

