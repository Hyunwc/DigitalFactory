// Fill out your copyright notice in the Description page of Project Settings.


#include "Manager/DFCellDataManager.h"
#include "Cell/DFCellBase.h"
#include "Kismet/GameplayStatics.h"
#include "DFGameplayTags.h"

void FWrapperCellArray::Sort()
{
	WrapperArray.Sort([](const ADFCellBase& A, const ADFCellBase& B) 
		{
			return A.CellPriority < B.CellPriority;
		});
}

ADFCellDataManager::ADFCellDataManager()
{
	PrimaryActorTick.bCanEverTick = false;

	CellMap.Add(DFGameplayTags::Cell_Type_Supply);
	CellMap.Add(DFGameplayTags::Cell_Type_Flexible);
	CellMap.Add(DFGameplayTags::Cell_Type_Trim);
	CellMap.Add(DFGameplayTags::Cell_Type_Inspection);
	CellMap.Add(DFGameplayTags::Cell_Type_Load);
}

void ADFCellDataManager::BeginPlay()
{
	Super::BeginPlay();

	TArray<AActor*> FoundCells;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADFCellBase::StaticClass(), FoundCells);

	for (AActor* Actor : FoundCells)
	{
		ADFCellBase* Cell = Cast<ADFCellBase>(Actor);

		if (Cell)
		{
			CellMap.FindOrAdd(Cell->CellTypeTag).WrapperArray.Add(Cell);
		}
	}

	for (auto& Pair : CellMap)
	{
		Pair.Value.Sort();
	}
}

TArray<ADFCellBase*> ADFCellDataManager::GetCellArray(FGameplayTag CellTypeTag)
{
	if (const FWrapperCellArray* Found = CellMap.Find(CellTypeTag))
	{
		return Found->WrapperArray;
	}

	return TArray<ADFCellBase*>();
}

