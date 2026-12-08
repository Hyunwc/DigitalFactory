// Fill out your copyright notice in the Description page of Project Settings.


#include "Cell/DFInspectionCell.h"
#include "GAS/GA/DFGA_SimpleTimerWork.h"
#include "GAS/DFAbilitySystemComponent.h"

ADFInspectionCell::ADFInspectionCell()
{
	CellWorkAbilityClass = UDFGA_SimpleTimerWork::StaticClass();
}

void ADFInspectionCell::StartWork(ADFAGV* TargetAGV)
{
	Super::StartWork(TargetAGV);

	ActivateCellWorkAbility();
}
