#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GhostPawn.generated.h"

class AOfficeDirector;
class UCameraComponent;
class UTaskPanel;

/** First-person fly camera: mouse to look, WASD, Space up, Left Shift down, V for overhead, E to inspect an agent, R to replay. */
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
	UPROPERTY() TObjectPtr<UTaskPanel> Panel;
	/** The agent whose panel is open. */
	int32 Selected = INDEX_NONE;
	float PanelTime = 0.f;
	FVector Velocity = FVector::ZeroVector;
	/** Where you are inside the building; kept while the overhead view is up. */
	FVector Roam = FVector(-430.f, 0.f, 240.f);
	FRotator Look = FRotator(-9.f, 0.f, 0.f);
	FRotator Smoothed = Look;
	bool bOverhead = false;
	/** 0 inside, 1 overhead. */
	float Blend = 0.f;

	void Place(float DeltaSeconds);
	AOfficeDirector* Director() const;
	void Interact(APlayerController& Player);
	void UpdatePanel(APlayerController& Player, float DeltaSeconds);
};
