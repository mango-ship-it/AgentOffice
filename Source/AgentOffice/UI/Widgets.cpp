#include "UI/Widgets.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Styling/CoreStyle.h"

void UActionButton::HandleClicked()
{
	if (Pressed)
	{
		// Copied first: pressing may rebuild the panel and drop this button.
		const TFunction<void()> Run = Pressed;
		Run();
	}
}

UTextBlock* Ui::Text(UWidgetTree& Tree, const FString& Content, int32 Size, const FColor& Color, bool bBold)
{
	UTextBlock* Block = Tree.ConstructWidget<UTextBlock>();
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
	Block->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(Color)));
	Block->SetAutoWrapText(true);
	Block->SetText(FText::FromString(Content));
	return Block;
}

UActionButton* Ui::Button(UWidgetTree& Tree, const FString& Label, TFunction<void()> Pressed, bool bPrimary)
{
	UActionButton* Out = Tree.ConstructWidget<UActionButton>();
	Out->Pressed = MoveTemp(Pressed);
	Out->OnClicked.AddDynamic(Out, &UActionButton::HandleClicked);
	Out->SetBackgroundColor(FLinearColor::FromSRGBColor(bPrimary ? FColor(125, 80, 190) : FColor(225, 215, 240)));
	UTextBlock* Caption = Text(Tree, Label, 11, bPrimary ? FColor::White : Ink, true);
	Caption->SetAutoWrapText(false);
	Out->SetContent(Caption);
	return Out;
}

UBorder* Ui::Box(UWidgetTree& Tree, const FColor& Color, float Padding)
{
	UBorder* Out = Tree.ConstructWidget<UBorder>();
	Out->SetBrushColor(FLinearColor::FromSRGBColor(Color));
	Out->SetPadding(FMargin(Padding));
	return Out;
}

void Ui::Add(UPanelWidget* Parent, UWidget* Child, const FMargin& Space)
{
	UPanelSlot* Slot = Parent->AddChild(Child);
	if (UVerticalBoxSlot* Vertical = Cast<UVerticalBoxSlot>(Slot))
	{
		Vertical->SetPadding(Space);
	}
	else if (UHorizontalBoxSlot* Horizontal = Cast<UHorizontalBoxSlot>(Slot))
	{
		Horizontal->SetPadding(Space);
		Horizontal->SetVerticalAlignment(VAlign_Center);
	}
	else if (UScrollBoxSlot* Scrolled = Cast<UScrollBoxSlot>(Slot))
	{
		Scrolled->SetPadding(Space);
	}
	else if (UWrapBoxSlot* Wrapped = Cast<UWrapBoxSlot>(Slot))
	{
		Wrapped->SetPadding(Space);
	}
}
