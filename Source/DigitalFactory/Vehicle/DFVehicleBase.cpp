// Fill out your copyright notice in the Description page of Project Settings.

#include "Vehicle/DFVehicleBase.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DFGameplayTags.h"

ADFVehicleBase::ADFVehicleBase()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Chassis = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Chassis"));
	Chassis->SetupAttachment(Root);

	LeftFrontTire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftFrontTire"));
	LeftFrontTire->SetupAttachment(Chassis);

	LeftBackTire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftBackTire"));
	LeftBackTire->SetupAttachment(Chassis);

	RightFrontTire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightFrontTire"));
	RightFrontTire->SetupAttachment(Chassis);

	RightBackTire = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightBackTire"));
	RightBackTire->SetupAttachment(Chassis);

	TireVisibleMap.Add(DFGameplayTags::Vehicle_Tire_Front_Left, LeftFrontTire);
	TireVisibleMap.Add(DFGameplayTags::Vehicle_Tire_Back_Left, LeftBackTire);
	TireVisibleMap.Add(DFGameplayTags::Vehicle_Tire_Front_Right, RightFrontTire);
	TireVisibleMap.Add(DFGameplayTags::Vehicle_Tire_Back_Right, RightBackTire);
}


