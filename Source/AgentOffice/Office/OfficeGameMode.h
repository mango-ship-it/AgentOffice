#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OfficeGameMode.generated.h"

UCLASS()
class AOfficeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AOfficeGameMode();
	virtual void StartPlay() override;
};
