#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Widgets.generated.h"

class UBorder;
class UPanelWidget;
class UTextBlock;
class UUserWidget;
class UWidgetTree;

/** A button that runs a function when pressed. */
UCLASS()
class UActionButton : public UButton
{
	GENERATED_BODY()

public:
	TFunction<void()> Pressed;
	UFUNCTION() void HandleClicked();
};

/** The shared look of the panels. */
namespace Ui
{
	const FColor Ink(30, 15, 45);
	const FColor Soft(115, 80, 135);

	UTextBlock* Text(UWidgetTree& Tree, const FString& Content, int32 Size, const FColor& Color = Ink, bool bBold = false);
	UActionButton* Button(UWidgetTree& Tree, const FString& Label, TFunction<void()> Pressed, bool bPrimary = false);
	UBorder* Box(UWidgetTree& Tree, const FColor& Color, float Padding);
	/** Adds to a vertical, horizontal, wrapping or scrolling box with space below or beside it. */
	void Add(UPanelWidget* Parent, UWidget* Child, const FMargin& Space = FMargin(0.f, 0.f, 0.f, 8.f));
}
