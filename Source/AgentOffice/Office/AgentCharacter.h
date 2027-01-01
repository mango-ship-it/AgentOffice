#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AgentCharacter.generated.h"

class USpeechBubble;
class UStaticMeshComponent;

enum class EAgentMood : uint8 { Idle, Typing, Inspecting, Happy };

/** A round little worker that bounces between desks. */
UCLASS()
class AAgentCharacter : public AActor
{
	GENERATED_BODY()

public:
	AAgentCharacter();

	void Dress(const FString& InName, const FLinearColor& BodyColor, bool bGlasses);
	void WalkTo(const FVector& Target);
	bool IsWalking() const { return WalkTime < WalkDuration; }
	void SetMood(EAgentMood InMood) { Mood = InMood; }
	void SetCarrying(bool bCarrying);
	void Say(const FString& Message, const FColor& Color = FColor(30, 15, 45));

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Visual;
	UPROPERTY() TObjectPtr<USpeechBubble> Bubble;
	UPROPERTY() TObjectPtr<USpeechBubble> NameTag;
	UPROPERTY() TObjectPtr<USceneComponent> Magnifier;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Folder;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Eyes;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hands;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Feet;

	EAgentMood Mood = EAgentMood::Idle;
	FVector WalkFrom = FVector::ZeroVector;
	FVector WalkGoal = FVector::ZeroVector;
	float WalkTime = 0.f;
	float WalkDuration = 0.f;
	float Clock = 0.f;
	float Bounce = 0.f;
};
