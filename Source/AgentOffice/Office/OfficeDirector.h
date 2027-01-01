#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OfficeDirector.generated.h"

class AAgentCharacter;
class USpeechBubble;
class UStaticMeshComponent;

/** One line of the event log. */
struct FOfficeEvent
{
	FString Agent, Action, Message;
};

/** Builds the room and acts out events.json. The agents never talk to it directly. */
UCLASS()
class AOfficeDirector : public AActor
{
	GENERATED_BODY()

public:
	AOfficeDirector();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Acts out the latest run again. Free: no model calls. */
	void Replay();

private:
	UPROPERTY() TObjectPtr<AAgentCharacter> Tailor;
	UPROPERTY() TObjectPtr<AAgentCharacter> Inspector;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Stamp;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> TrayFolder;
	UPROPERTY() TObjectPtr<USpeechBubble> TrayLabel;

	TArray<FOfficeEvent> Queue;
	/** Steps of the event being acted out. Each waits for walking to finish, then its delay. */
	TArray<TPair<float, TFunction<void()>>> Steps;
	int32 Seen = 0;
	float Wait = 0.f;
	float PollTime = 0.f;
	float StampPop = 0.f;
	bool bStamped = false;

	TArray<float> ShotTimes;
	float Age = 0.f;

	void BuildRoom();
	void Poll();
	void Act(const FOfficeEvent& Event);
	void Then(float Delay, TFunction<void()> Step);
};
