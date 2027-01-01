#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GhostPawn.generated.h"

class UCameraComponent;

/** First-person fly camera: mouse to look, WASD, Space up, Left Shift down, V for overhead, R to replay. */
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
	/** Where you are inside the building; kept while the overhead view is up. */
	FVector Roam = FVector(-440.f, -350.f, 240.f);
	FRotator Look = FRotator(-9.f, 8.f, 0.f);
	FRotator Smoothed = Look;
	bool bOverhead = false;
	/** 0 inside, 1 overhead. */
	float Blend = 0.f;

	void Place(float DeltaSeconds);
};
