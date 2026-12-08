// Fill out your copyright notice in the Description page of Project Settings.


#include "Cell/DFFlexibleCell.h"
#include "GAS/GA/DFGA_SimpleTimerWork.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "Materials/MaterialInstance.h"

ADFFlexibleCell::ADFFlexibleCell()
{
	CellWorkAbilityClass = UDFGA_SimpleTimerWork::StaticClass();
}

void ADFFlexibleCell::StartWork(ADFAGV* TargetAGV)
{
	Super::StartWork(TargetAGV);

	ActivateCellWorkAbility();
}
