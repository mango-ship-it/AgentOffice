#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Dom/JsonValue.h"
#include "TaskPanel.generated.h"

class UBorder;
class UScrollBox;
class UTextBlock;
class UVerticalBox;

/** What the panel says about one agent. */
struct FAgentReport
{
	FString Name, Task, Recent, Output;

	/** Builds the report from the saved events, drafts and jobs. */
	static FAgentReport Make(const FString& Name, const FString& Task,
		const TArray<TSharedPtr<FJsonValue>>& Events, const TArray<TSharedPtr<FJsonValue>>& Drafts,
		const TArray<TSharedPtr<FJsonValue>>& Jobs = {});
};

/** A crosshair, and a side panel for the agent you pressed E on. */
UCLASS()
class UTaskPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	void Show(const FAgentReport& Report);
	void Close();
	void Scroll(float Amount);
	void SetCrosshair(bool bShow);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY() TObjectPtr<UBorder> Card;
	UPROPERTY() TObjectPtr<UScrollBox> Body;
	UPROPERTY() TObjectPtr<UTextBlock> Crosshair;
	UPROPERTY() TObjectPtr<UTextBlock> Title;
	UPROPERTY() TObjectPtr<UTextBlock> Task;
	UPROPERTY() TObjectPtr<UTextBlock> Recent;
	UPROPERTY() TObjectPtr<UTextBlock> Output;

	UTextBlock* AddText(UVerticalBox* Box, int32 Size, const FColor& Color, const FString& Text = FString());
};
