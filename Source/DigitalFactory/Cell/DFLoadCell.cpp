// Fill out your copyright notice in the Description page of Project Settings.


#include "Cell/DFLoadCell.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "Components/SplineComponent.h"
#include "Vehicle/DFVehicleBase.h"
#include "Robot/DFAGV.h"

ADFLoadCell::ADFLoadCell()
{
	PrimaryActorTick.bCanEverTick = true;

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	Spline->SetupAttachment(Root);

	Distance = 0.0f;
	MoveSpeed = 100.0f;
}

void ADFLoadCell::BeginPlay()
{
	Super::BeginPlay();

	SetActorTickEnabled(false);
}

void ADFLoadCell::StartWork(ADFAGV* TargetAGV)
{
	Super::StartWork(TargetAGV);
	
	// AGV는 곧 리셋되므로, 출고 시점까지 남는 차량에 주문 정보를 옮겨 담는다.
	if (TargetAGV && TargetAGV->AttachVehicle)
	{
		TargetAGV->AttachVehicle->Order = TargetAGV->AssignedOrder;
	}

	ActivateCellWorkAbility();
}

void ADFLoadCell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (Vehicle)
	{
		// 거리 업데이트
		Distance += MoveSpeed * DeltaTime;
		FVector NewLocation = Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);

		Vehicle->SetActorLocation(NewLocation);
		Vehicle->SetActorRotation(FRotator::ZeroRotator);

		if (Distance > Spline->GetSplineLength())
		{
			// 완료 알림은 한 번만 보내도록 Tick을 멈춤 (InitCellData에서 다시 초기화)
			SetActorTickEnabled(false);
			OnCompleteVehicleStatus.Broadcast(Vehicle->Color);
			OnVehicleShipped.Broadcast(Vehicle);
			OnVehicleLoadComplete.Broadcast();
		}
	}
}

void ADFLoadCell::InitCellData()
{
	Vehicle = nullptr;
	Distance = 0.0f;
	SetActorTickEnabled(false);
}
