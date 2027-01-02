#include "UI/TaskPanel.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WrapBox.h"
#include "UI/Widgets.h"

TSharedRef<SWidget> UTaskPanel::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;

		Crosshair = Ui::Text(*WidgetTree, TEXT("+"), 18, FColor::White);
		UCanvasPanelSlot* Centre = Root->AddChildToCanvas(Crosshair);
		Centre->SetAnchors(FAnchors(0.5f, 0.5f));
		Centre->SetAlignment(FVector2D(0.5f, 0.5f));
		Centre->SetAutoSize(true);

		Prompt = Ui::Box(*WidgetTree, FColor(255, 250, 245, 240), 8.f);
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		Prompt->SetContent(Row);
		UBorder* Key = Ui::Box(*WidgetTree, FColor(125, 80, 190), 6.f);
		PromptKey = Ui::Text(*WidgetTree, TEXT("E"), 16, FColor::White, true);
		Key->SetContent(PromptKey);
		Ui::Add(Row, Key, FMargin(0.f, 0.f, 8.f, 0.f));
		PromptName = Ui::Text(*WidgetTree, TEXT(""), 14);
		PromptName->SetAutoWrapText(false);
		Ui::Add(Row, PromptName, FMargin(0.f, 0.f, 4.f, 0.f));
		PromptSlot = Root->AddChildToCanvas(Prompt);
		PromptSlot->SetAlignment(FVector2D(0.5f, 0.f));
		PromptSlot->SetAutoSize(true);
		Prompt->SetVisibility(ESlateVisibility::Collapsed);

		// Down the right-hand side.
		Card = Ui::Box(*WidgetTree, FColor(250, 246, 252, 248), 18.f);
		UCanvasPanelSlot* Side = Root->AddChildToCanvas(Card);
		Side->SetAnchors(FAnchors(1.f, 0.f, 1.f, 1.f));
		Side->SetOffsets(FMargin(-464.f, 24.f, 440.f, 24.f));
		Body = WidgetTree->ConstructWidget<UScrollBox>();
		Card->SetContent(Body);
		Card->SetVisibility(ESlateVisibility::Collapsed);
	}
	return Super::RebuildWidget();
}

void UTaskPanel::Show(const FPanelContent& Content)
{
	if (!Card)
	{
		return;
	}
	const FString Signature = Content.Signature();
	if (Signature == Shown && Card->GetVisibility() == ESlateVisibility::Visible)
	{
		return;
	}
	// A different panel starts at the top; refreshing the same one keeps your place.
	const float Offset = ShownTitle == Content.Title ? Body->GetScrollOffset() : 0.f;
	Shown = Signature;
	ShownTitle = Content.Title;
	Body->ClearChildren();

	UWidgetTree& Tree = *WidgetTree;
	auto Press = [this](const FString& Action)
	{
		return [this, Action]()
		{
			if (OnAction)
			{
				OnAction(Action);
			}
		};
	};

	// Header: name, what it is doing, close.
	UHorizontalBox* Header = Tree.ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = Ui::Text(Tree, Content.Title, 22, Ui::Ink, true);
	Title->SetAutoWrapText(false);
	Ui::Add(Header, Title, FMargin(0.f, 0.f, 12.f, 0.f));
	UBorder* Chip = Ui::Box(Tree, FColor(220, 240, 225), 6.f);
	UTextBlock* ChipText = Ui::Text(Tree, Content.Status, 11, FColor(0, 90, 40), true);
	ChipText->SetAutoWrapText(false);
	Chip->SetContent(ChipText);
	Ui::Add(Header, Chip, FMargin(0.f, 0.f, 12.f, 0.f));
	Ui::Add(Header, Ui::Button(Tree, TEXT("Close"), Press(TEXT("close"))), FMargin(0.f));
	Ui::Add(Body, Header);
	Ui::Add(Body, Ui::Text(Tree, Content.Summary, 12, Ui::Soft), FMargin(0.f, 0.f, 0.f, 14.f));

	for (const FPanelItem& Item : Content.Items)
	{
		UBorder* Box = Ui::Box(Tree, FColor::White, 12.f);
		UVerticalBox* Lines = Tree.ConstructWidget<UVerticalBox>();
		Box->SetContent(Lines);
		if (!Item.Badge.IsEmpty())
		{
			Ui::Add(Lines, Ui::Text(Tree, Item.Badge, 9, Item.BadgeColor, true), FMargin(0.f, 0.f, 0.f, 2.f));
		}
		Ui::Add(Lines, Ui::Text(Tree, Item.Title, 14, Ui::Ink, true), FMargin(0.f, 0.f, 0.f, 2.f));
		Ui::Add(Lines, Ui::Text(Tree, Item.Subtitle, 11), FMargin(0.f, 0.f, 0.f, 6.f));
		if (Item.Buttons.Num() > 0)
		{
			UWrapBox* Buttons = Tree.ConstructWidget<UWrapBox>();
			Buttons->SetExplicitWrapSize(true);
			Buttons->SetWrapSize(370.f);
			for (int32 i = 0; i < Item.Buttons.Num(); ++i)
			{
				const bool bPrimary = Item.Buttons[i].Value.StartsWith(TEXT("fill:"));
				Ui::Add(Buttons, Ui::Button(Tree, Item.Buttons[i].Key, Press(Item.Buttons[i].Value), bPrimary),
					FMargin(0.f, 0.f, 6.f, 4.f));
			}
			Ui::Add(Lines, Buttons, FMargin(0.f));
		}
		Ui::Add(Body, Box, FMargin(0.f, 0.f, 0.f, 10.f));
	}

	if (Content.Activity.Num() > 0)
	{
		Ui::Add(Body, Ui::Text(Tree, TEXT("RECENT"), 10, Ui::Soft, true), FMargin(0.f, 8.f, 0.f, 4.f));
		for (const FString& Line : Content.Activity)
		{
			Ui::Add(Body, Ui::Text(Tree, Line, 10, Ui::Soft), FMargin(0.f, 0.f, 0.f, 3.f));
		}
	}
	Body->SetScrollOffset(Offset);
	Card->SetVisibility(ESlateVisibility::Visible);
}

void UTaskPanel::Close()
{
	Shown.Reset();
	if (Card)
	{
		Card->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UTaskPanel::Scroll(float Amount)
{
	if (Body && Amount != 0.f)
	{
		Body->SetScrollOffset(FMath::Clamp(Body->GetScrollOffset() + Amount, 0.f, Body->GetScrollOffsetOfEnd()));
	}
}

void UTaskPanel::SetCrosshair(bool bShow)
{
	if (Crosshair)
	{
		Crosshair->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTaskPanel::ShowPrompt(const FString& Name, const FVector2D& At, bool bSmall)
{
	if (Prompt)
	{
		PromptName->SetText(FText::FromString(bSmall ? Name : TEXT("Talk to ") + Name));
		if (!bSmall && (Name == TEXT("Your board") || Name == TEXT("Your inbox")))
		{
			PromptName->SetText(FText::FromString(TEXT("Open ") + Name.ToLower()));
		}
		Prompt->SetRenderTransformPivot(FVector2D(0.5f, 0.f));
		Prompt->SetRenderScale(FVector2D(bSmall ? 0.7f : 1.f));
		PromptSlot->SetPosition(At);
		Prompt->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UTaskPanel::HidePrompt()
{
	if (Prompt)
	{
		Prompt->SetVisibility(ESlateVisibility::Collapsed);
	}
}
