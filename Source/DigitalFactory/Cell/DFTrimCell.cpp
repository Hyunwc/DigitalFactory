// Fill out your copyright notice in the Description page of Project Settings.


#include "Cell/DFTrimCell.h"
#include "GAS/GA/DFGA_SimpleTimerWork.h"
#include "GAS/DFAbilitySystemComponent.h"
#include "Robot/DFRobotArm.h"
#include "Components/StaticMeshComponent.h"
#include "DFGameplayTags.h"

ADFTrimCell::ADFTrimCell()
{
	CellWorkAbilityClass = UDFGA_SimpleTimerWork::StaticClass();
	bRightRobotArmFinished = false;
	bLeftRobotArmFinished = false;
	LeftTireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftTireMesh"));
	LeftTireMesh->SetupAttachment(Root);
	RightTireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightTireMesh"));
	RightTireMesh->SetupAttachment(Root);
}

void ADFTrimCell::StartWork(ADFAGV* TargetAGV)
{
	// CellBase::StartWork는 비어 있으므로 Super 호출 생략
	if (!LeftRobotArm || !RightRobotArm)
	{
		//UE_LOG(LogTemp, Error, TEXT("%s : 로봇암이 지정되지 않았습니다"), *GetName());
		return;
	}

	// 셀 완료는 왼쪽 로봇암 완료 신호를 기준으로 처리
	LeftRobotArm->OnRobotArmFinished.RemoveDynamic(this, &ADFTrimCell::OnFinishTrimCellWork);
	LeftRobotArm->OnRobotArmFinished.AddDynamic(this, &ADFTrimCell::OnFinishTrimCellWork);

	// 어빌리티가 TargetAGV를 참조하므로 시작 전에 먼저 지정
	LeftRobotArm->TargetAGV = TargetAGV;
	RightRobotArm->TargetAGV = TargetAGV;
	LeftRobotArm->StartRobotArmAbility();
	RightRobotArm->StartRobotArmAbility();
}

void ADFTrimCell::OnFinishTrimCellWork(FGameplayTag Tag, bool bFinished)
{
	if (Tag.MatchesTag(DFGameplayTags::RobotArm_Type_Left))
	{
		bLeftRobotArmFinished = bFinished;
	}
	else if (Tag.MatchesTag(DFGameplayTags::RobotArm_Type_Right))
	{
		bRightRobotArmFinished = bFinished;
	}

	//UE_LOG(LogTemp, Log, TEXT("%s : 로봇암 작업 완료"), *GetName());

	if (DFASC)
	{
		DFASC->SetCellState(DFGameplayTags::Cell_State_Free);
	}

	OnCellWorkComplete.Broadcast(this);
}
