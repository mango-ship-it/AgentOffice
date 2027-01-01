#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SpeechBubble.generated.h"

class UTextRenderComponent;
class UStaticMeshComponent;

/** Text on a soft panel that faces the camera and pops in and out. */
UCLASS()
class USpeechBubble : public USceneComponent
{
	GENERATED_BODY()

public:
	USpeechBubble();

	/** Signs stay flat on their wall instead of turning to the camera. */
	bool bFixed = false;
	/** Text size multiplier for fixed signs. */
	float TextScale = 1.f;
	/** Keeps the bubble's bottom edge this far above its anchor, on screen, so it never covers a name tag. */
	float Lift = 0.f;

	/** Empty text hides the bubble. */
	void Say(const FString& Message, const FColor& TextColor = FColor(30, 15, 45));

	virtual void OnRegister() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY() TObjectPtr<UTextRenderComponent> Text;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Panel;
	float Pop = 0.f;
	bool bShown = false;
};
