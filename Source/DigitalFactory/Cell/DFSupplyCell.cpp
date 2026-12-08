// Fill out your copyright notice in the Description page of Project Settings.


#include "Cell/DFSupplyCell.h"
#include "GAS/GA/DFGA_SimpleTimerWork.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "Components/SplineComponent.h"
#include "Vehicle/DFVehicleBase.h"
#include "Robot/DFAGV.h"

ADFSupplyCell::ADFSupplyCell()
{
	PrimaryActorTick.bCanEverTick = true;
	SpawnComp = CreateDefaultSubobject<USceneComponent>(TEXT("SpawnComp"));
	SpawnComp->SetupAttachment(Root);

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	Spline->SetupAttachment(Root);

	Distance = 0.0f;
	MoveSpeed = 100.0f;
}

void ADFSupplyCell::BeginPlay()
{
	Super::BeginPlay();

	SetActorTickEnabled(false);
	SplineStartLocation = Spline->GetLocationAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World);

	InitCellData();
}

void ADFSupplyCell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (SupplyVehicle)
	{
		// 거리 업데이트
		Distance += MoveSpeed * DeltaTime;
		FVector NewLocation = Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);

		SupplyVehicle->SetActorLocation(NewLocation);
		SupplyVehicle->SetActorRotation(FRotator::ZeroRotator);

		// 끝 도달시
		if (Distance > Spline->GetSplineLength())
		{
			// 끝 도달 알림은 한 번만 보내도록 Tick을 멈춤 (InitCellData에서 다시 초기화)
			SetActorTickEnabled(false);
			OnVehicleSplineEnd.Broadcast();
		}
	}
}

void ADFSupplyCell::StartWork(ADFAGV* TargetAGV)
{
	Super::StartWork(TargetAGV);

	ActivateCellWorkAbility();
}

void ADFSupplyCell::SpawnVehicle()
{
	SupplyVehicle = GetWorld()->SpawnActor<ADFVehicleBase>(VehicleClass, SplineStartLocation, FRotator::ZeroRotator);

	// 이 함수로 들어왔다는 것은 차체를 옮기기 위함이기에 여기서 true로
	SetActorTickEnabled(true);
}

void ADFSupplyCell::InitCellData()
{
	SupplyVehicle = nullptr;
	Distance = 0.0f;
	SetActorTickEnabled(false);
}
