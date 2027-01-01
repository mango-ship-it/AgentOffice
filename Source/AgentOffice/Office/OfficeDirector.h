#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UI/TaskPanel.h"
#include "OfficeDirector.generated.h"

class AAgentCharacter;
class USpeechBubble;
class UStaticMeshComponent;

/** One line of the event log. */
struct FOfficeEvent
{
	FString Agent, Action, Message;
};

/** Builds the offices and acts out events.json. The agents never talk to it directly. */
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
	/** The ceiling comes off for the overhead view. */
	void ShowCeiling(bool bShow);
	/** The agent a look lands on, or INDEX_NONE. */
	int32 AgentAt(const FVector& Eye, const FVector& Direction) const;
	/** Current task, recent events and latest output of one agent. */
	FAgentReport Report(int32 Agent) const;

private:
	UPROPERTY() TArray<TObjectPtr<AAgentCharacter>> Agents;
	UPROPERTY() TObjectPtr<AAgentCharacter> Tailor;
	UPROPERTY() TObjectPtr<AAgentCharacter> Inspector;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Ceiling;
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

	/** The Inspector patrols the other offices except while reviewing. */
	bool bReviewing = false;
	int32 RoundsRoom = 0;
	float RoundsWait = 0.f;

	TArray<float> ShotTimes;
	float Age = 0.f;

	void BuildRoom();
	void DoRounds(float DeltaSeconds);
	void StartReview();
	void EndReview();
	void Poll();
	void Act(const FOfficeEvent& Event);
	void Then(float Delay, TFunction<void()> Step);
};
