// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/DFPlayerController.h"
#include "Camera/DFCameraActor.h"
#include "Kismet/GameplayStatics.h"

ADFPlayerController::ADFPlayerController()
{
	bShowMouseCursor = true;
}

void ADFPlayerController::BeginPlay()
{
	Super::BeginPlay();

	EnableInput(this);

	SetInputMode(FInputModeGameAndUI());

	// 월드에 있는 카메라 액터를 전부 찾아온다
	TArray<AActor*> FoundCameras;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), CameraActorClass, FoundCameras);

	// 순회하면서 CameraMap에 추가한다.
	for (AActor* Actor : FoundCameras)
	{
		if (ADFCameraActor* Camera = Cast<ADFCameraActor>(Actor))
		{
			CameraMap.Add(Camera->CameraTag, Camera);
		}
	}

	if (ADFCameraActor* MainCamera = CameraMap.FindRef(TEXT("Main")))
	{
		SetViewTarget(MainCamera);
	}
}

void ADFPlayerController::SwitchCamera(FName CameraTag)
{
	// 넘겨 받은 키랑 일치하는 Value(카메라)를 찾아서 체인지
	ADFCameraActor* NewCamera = CameraMap.FindRef(CameraTag);
	if (!NewCamera)
	{
		//UE_LOG(LogTemp, Warning, TEXT("DFPlayerController : %s 카메라를 찾을 수 없습니다"), *CameraTag.ToString());
		return;
	}

	SetViewTargetWithBlend(NewCamera, 0.0f);

	// 시점이 바꼈다는 것을 구독자에게 알림
	OnCameraViewChanged.Broadcast(NewCamera->DisplayName);
}
