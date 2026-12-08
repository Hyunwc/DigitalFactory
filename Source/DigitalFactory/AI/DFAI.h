
#pragma once

#define BBKEY_HOMEPOS TEXT("HomePos")

#define BBKEY_NEXTPOS TEXT("NextPos")
#define BBKEY_TARGETCELL TEXT("TargetCell")
#define BBKEY_CURRENTPHASE TEXT("CurrentPhase")
#define BBKEY_RETURNPOS TEXT("ReturnPos")

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

namespace DFAI
{
	// BT를 실행중인 AIController가 조종하는 폰을 null-safe하게 캐스팅
	template <typename TPawn>
	TPawn* GetControlledPawn(const UBehaviorTreeComponent& OwnerComp)
	{
		const AAIController* AIController = OwnerComp.GetAIOwner();
		return AIController ? Cast<TPawn>(AIController->GetPawn()) : nullptr;
	}
}
