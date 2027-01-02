#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AgentCharacter.generated.h"

class UAnimSequence;
class USkeletalMeshComponent;
class USpeechBubble;
class UStaticMeshComponent;
class UTextRenderComponent;

enum class EAgentMood : uint8 { Idle, Typing, Inspecting, Happy };
enum class EAgentLook : uint8 { Scout, Tailor, Editor, Inspector };

/** A little worker that bounces between offices. */
UCLASS()
class AAgentCharacter : public AActor
{
	GENERATED_BODY()

public:
	AAgentCharacter();

	void Dress(EAgentLook Look);
	/** Glows while you are close enough to talk, or hovering from above. */
	void SetGlow(UMaterialInterface* Glow);
	void WalkTo(const FVector& Target);
	bool IsWalking() const { return WalkTime < WalkDuration; }
	EAgentMood GetMood() const { return Mood; }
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
	/** The part that drives the skeleton; the other parts follow it. */
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<UAnimSequence> IdleAnim;
	UPROPERTY() TObjectPtr<UAnimSequence> NapAnim;
	UPROPERTY() TObjectPtr<UAnimSequence> TypeAnim;
	UPROPERTY() TObjectPtr<UAnimSequence> HappyAnim;
	UPROPERTY() TObjectPtr<UAnimSequence> WalkAnim;
	UPROPERTY() TObjectPtr<UAnimSequence> Playing;
	/** Up to three Z's that drift up while napping. */
	UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Zees;

	EAgentMood Mood = EAgentMood::Idle;
	TArray<FVector> Path;
	float PathLength = 0.f;
	float WalkTime = 0.f;
	float WalkDuration = 0.f;
	float Clock = 0.f;
	/** Which way to face when standing still: toward the hall for the row of three, and for the Inspector. */
	float IdleYaw = 180.f;
	bool bSpeaking = false;
	bool bNaps = true;

	void Snooze();
	void Wear(const TCHAR* Model, const TCHAR* Prefix, std::initializer_list<const TCHAR*> Parts);
	void Play(UAnimSequence* Anim);
};
