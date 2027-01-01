#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GhostPawn.generated.h"

class UCameraComponent;

/** First-person fly camera: mouse to look, WASD, Space up, Left Shift down, R to replay. */
UCLASS()
class AGhostPawn : public APawn
{
	GENERATED_BODY()

public:
	AGhostPawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	FVector Velocity = FVector::ZeroVector;
	FRotator Look = FRotator(-16.f, 0.f, 0.f);
};
