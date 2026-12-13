// Fill out your copyright notice in the Description page of Project Settings.


#include "MES/DFMESSettings.h"

namespace
{
	// ColorToName에서 "같은 색"으로 인정할 최대 거리.
	// 에디터에서 입력한 색과 BP의 색 사이에 생기는 float 오차는 흡수하고,
	// 전혀 다른 색이 엉뚱한 이름으로 보고되는 것은 막기 위한 값.
	constexpr float ColorMatchTolerance = 0.05f;
}

UDFMESSettings::UDFMESSettings()
{
	// Project Settings에서 "Game" 분류 아래 "MES Client"로 표시
	CategoryName = TEXT("Game");
	SectionName = TEXT("MES Client");

	// 기본값 (Config/DefaultGame.ini에 값이 있으면 생성 후 그 값으로 덮어써짐)
	bEnableMES = true;
	ServerBaseUrl = TEXT("http://127.0.0.1:8000");
	PollIntervalSeconds = 5.0f;
	RequestTimeoutSeconds = 3.0f;

	// 서버 색상 이름 <-> 언리얼 색상
	// 실제 값은 WBP_OrderWidget의 ColorArray와 같아야함
	ColorTable.Add(TEXT("Black"), FLinearColor::Black);
	ColorTable.Add(TEXT("Blue"), FLinearColor(0.0f, 0.0f, 1.0f));
	ColorTable.Add(TEXT("Green"), FLinearColor(0.0f, 1.0f, 0.0f));
	ColorTable.Add(TEXT("Red"), FLinearColor(1.0f, 0.0f, 0.0f));
	ColorTable.Add(TEXT("White"), FLinearColor::White);
}

FString UDFMESSettings::ColorToName(const FLinearColor& Color)
{
	// GetDefault : Config가 로드된 CDO를 반환 -> 별도 인스턴스 생성 필요x
	const UDFMESSettings* Settings = GetDefault<UDFMESSettings>();

	FString BestName;
	float BestDistance = TNumericLimits<float>::Max();

	// 정확히 같은 값(==)이 아니라 "가장 가까운 색"을 찾는 이유
	// BP에서 입력한 색과 설정값 사이에 미세한 float 오차가 있어도 매칭되게 하기 위함
	for (const TPair<FString, FLinearColor>& Pair : Settings->ColorTable)
	{
		const float Distance = FLinearColor::Dist(Color, Pair.Value);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			BestName = Pair.Key;
		}
	}

	if (BestDistance > ColorMatchTolerance)
	{
		UE_LOG(LogTemp, Warning, TEXT("DFMESSettings: ColorTable에 없는 색상입니다 %s."), *Color.ToString());
		return FString();
	}

	return BestName;
}

bool UDFMESSettings::NameToColor(const FString& Name, FLinearColor& OutColor)
{
	const UDFMESSettings* Settings = GetDefault<UDFMESSettings>();
	
	if (const FLinearColor* Found = Settings->ColorTable.Find(Name))
	{
		OutColor = *Found;
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("DFMESSettings: 알 수 없는 색상 이름입니다 %s."), *Name);
	return false;
}
