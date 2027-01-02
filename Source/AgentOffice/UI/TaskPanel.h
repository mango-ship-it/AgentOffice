#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/PanelContent.h"
#include "TaskPanel.generated.h"

class UBorder;
class UCanvasPanelSlot;
class UScrollBox;
class UTextBlock;

/** The crosshair, the "press E" prompt, and the side panel for an agent or your inbox. */
UCLASS()
class UTaskPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Called with a card button's action, or "close". */
	TFunction<void(const FString&)> OnAction;

	void Show(const FPanelContent& Content);
	void Close();
	void Scroll(float Amount);
	void SetCrosshair(bool bShow);
	/** Floats a prompt at a screen position, smaller in the overhead view. */
	void ShowPrompt(const FString& Name, const FVector2D& At, bool bSmall);
	void HidePrompt();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY() TObjectPtr<UBorder> Card;
	UPROPERTY() TObjectPtr<UScrollBox> Body;
	UPROPERTY() TObjectPtr<UTextBlock> Crosshair;
	UPROPERTY() TObjectPtr<UBorder> Prompt;
	UPROPERTY() TObjectPtr<UTextBlock> PromptKey;
	UPROPERTY() TObjectPtr<UTextBlock> PromptName;
	UPROPERTY() TObjectPtr<UCanvasPanelSlot> PromptSlot;
	FString Shown;
	FString ShownTitle;
};
