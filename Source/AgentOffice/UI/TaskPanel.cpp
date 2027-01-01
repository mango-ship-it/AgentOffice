#include "UI/TaskPanel.h"

#include "Agents/EditorAgent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Dom/JsonObject.h"

FAgentReport FAgentReport::Make(const FString& Name, const FString& Task,
	const TArray<TSharedPtr<FJsonValue>>& Events, const TArray<TSharedPtr<FJsonValue>>& Drafts,
	const TArray<TSharedPtr<FJsonValue>>& Jobs)
{
	FAgentReport Report{ Name, Task };

	// Newest first, in your own time zone.
	const FTimespan Zone = FDateTime::Now() - FDateTime::UtcNow();
	int32 Count = 0;
	for (int32 i = Events.Num() - 1; i >= 0 && Count < 6; --i)
	{
		const TSharedPtr<FJsonObject> Event = Events[i]->AsObject();
		if (Event->GetStringField(TEXT("agent")) != Name)
		{
			continue;
		}
		FString Message = Event->GetStringField(TEXT("message"));
		if (Message.Len() > 160)
		{
			Message = Message.Left(157) + TEXT("...");
		}
		FString Stamp, Time;
		FDateTime Utc;
		if (Event->TryGetStringField(TEXT("time"), Stamp) && FDateTime::ParseIso8601(*Stamp, Utc))
		{
			Time = (Utc + Zone).ToString(TEXT("%H:%M  "));
		}
		Report.Recent += FString::Printf(TEXT("%s%s: %s\n"), *Time, *Event->GetStringField(TEXT("action")), *Message);
		++Count;
	}
	if (Count == 0)
	{
		Report.Recent = TEXT("Nothing yet.");
	}

	if (Name == TEXT("Scout"))
	{
		for (const TSharedPtr<FJsonValue>& Value : Jobs)
		{
			const TSharedPtr<FJsonObject> Job = Value->AsObject();
			Report.Output += FString::Printf(TEXT("%s: %s\n%s (%s)\n%s\n\n"), *Job->GetStringField(TEXT("company")),
				*Job->GetStringField(TEXT("title")), *Job->GetStringField(TEXT("location")),
				*Job->GetStringField(TEXT("status")), *Job->GetStringField(TEXT("url")));
		}
		if (Jobs.Num() == 0)
		{
			Report.Output = TEXT("No jobs found yet.");
		}
	}
	else if (Drafts.Num() == 0)
	{
		Report.Output = TEXT("No drafts yet.");
	}
	else
	{
		const TSharedPtr<FJsonObject> Draft = Drafts.Last()->AsObject();
		Report.Output = FString::Printf(TEXT("Draft %d: %s\n\n"),
			int32(Draft->GetNumberField(TEXT("version"))), *Draft->GetStringField(TEXT("verdict")));
		if (Name == TEXT("Editor"))
		{
			const FString Answers = FEditorAgent::RenderAnswers(Draft.ToSharedRef());
			Report.Output += Answers.IsEmpty() ? FString(TEXT("This posting asked no written questions.")) : Answers;
		}
		else if (Name == TEXT("Tailor"))
		{
			Report.Output += Draft->GetStringField(TEXT("resume"));
		}
		else
		{
			const TArray<TSharedPtr<FJsonValue>>& Reasons = Draft->GetArrayField(TEXT("reasons"));
			for (const TSharedPtr<FJsonValue>& Reason : Reasons)
			{
				Report.Output += TEXT("- ") + Reason->AsString() + TEXT("\n");
			}
			if (Reasons.Num() == 0)
			{
				Report.Output += TEXT("All checks passed.");
			}
		}
	}
	return Report;
}

UTextBlock* UTaskPanel::AddText(UVerticalBox* Box, int32 Size, const FColor& Color, const FString& Text)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = Size;
	Block->SetFont(Font);
	Block->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(Color)));
	Block->SetAutoWrapText(true);
	Block->SetText(FText::FromString(Text));
	Box->AddChildToVerticalBox(Block)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	return Block;
}

TSharedRef<SWidget> UTaskPanel::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;

		Crosshair = WidgetTree->ConstructWidget<UTextBlock>();
		Crosshair->SetText(FText::FromString(TEXT("+")));
		UCanvasPanelSlot* Centre = Root->AddChildToCanvas(Crosshair);
		Centre->SetAnchors(FAnchors(0.5f, 0.5f));
		Centre->SetAlignment(FVector2D(0.5f, 0.5f));
		Centre->SetAutoSize(true);

		// Down the right-hand side.
		Card = WidgetTree->ConstructWidget<UBorder>();
		Card->SetBrushColor(FLinearColor::FromSRGBColor(FColor(255, 250, 245, 242)));
		Card->SetPadding(FMargin(20.f));
		UCanvasPanelSlot* Side = Root->AddChildToCanvas(Card);
		Side->SetAnchors(FAnchors(1.f, 0.f, 1.f, 1.f));
		Side->SetOffsets(FMargin(-444.f, 24.f, 420.f, 24.f));

		Body = WidgetTree->ConstructWidget<UScrollBox>();
		Card->SetContent(Body);
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		Body->AddChild(Box);

		const FColor Ink(30, 15, 45);
		const FColor Soft(115, 80, 135);
		Title = AddText(Box, 24, Ink);
		Task = AddText(Box, 14, FColor(0, 80, 35));
		AddText(Box, 12, Soft, TEXT("RECENT EVENTS"));
		Recent = AddText(Box, 11, Ink);
		AddText(Box, 12, Soft, TEXT("LATEST OUTPUT"));
		Output = AddText(Box, 11, Ink);
		AddText(Box, 10, Soft, TEXT("E to close, mouse wheel to scroll"));
		Card->SetVisibility(ESlateVisibility::Collapsed);
	}
	return Super::RebuildWidget();
}

void UTaskPanel::Show(const FAgentReport& Report)
{
	if (!Card)
	{
		return;
	}
	// A different agent starts at the top; refreshing the same one keeps your place.
	if (!Title->GetText().ToString().Equals(Report.Name) || Card->GetVisibility() == ESlateVisibility::Collapsed)
	{
		Body->ScrollToStart();
	}
	Title->SetText(FText::FromString(Report.Name));
	Task->SetText(FText::FromString(Report.Task));
	Recent->SetText(FText::FromString(Report.Recent));
	Output->SetText(FText::FromString(Report.Output));
	Card->SetVisibility(ESlateVisibility::Visible);
}

void UTaskPanel::Close()
{
	if (Card)
	{
		Card->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UTaskPanel::Scroll(float Amount)
{
	if (Body)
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
