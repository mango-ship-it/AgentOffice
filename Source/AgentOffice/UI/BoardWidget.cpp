#include "UI/BoardWidget.h"

#include "Agents/ResumeImporter.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Data/Settings.h"
#include "Pipeline/Pipeline.h"
#include "Styling/CoreStyle.h"
#include "UI/Widgets.h"

namespace
{
	TArray<FString> Split(const FText& Text, const TCHAR* Separator)
	{
		TArray<FString> Parts, Out;
		Text.ToString().ParseIntoArray(Parts, Separator);
		for (const FString& Part : Parts)
		{
			if (!Part.TrimStartAndEnd().IsEmpty())
			{
				Out.Add(Part.TrimStartAndEnd());
			}
		}
		return Out;
	}
}

TSharedRef<SWidget> UBoardWidget::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UWidgetTree& Tree = *WidgetTree;
		UCanvasPanel* Root = Tree.ConstructWidget<UCanvasPanel>();
		Tree.RootWidget = Root;

		UBorder* Card = Ui::Box(Tree, FColor(250, 246, 252, 252), 22.f);
		UCanvasPanelSlot* Middle = Root->AddChildToCanvas(Card);
		Middle->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 1.f));
		Middle->SetAlignment(FVector2D(0.5f, 0.f));
		Middle->SetOffsets(FMargin(0.f, 24.f, 620.f, 24.f));
		UScrollBox* Body = Tree.ConstructWidget<UScrollBox>();
		Card->SetContent(Body);

		auto Heading = [&](const TCHAR* Text)
		{
			Ui::Add(Body, Ui::Text(Tree, Text, 13, Ui::Ink, true), FMargin(0.f, 12.f, 0.f, 4.f));
		};
		auto Field = [&](const TCHAR* Label)
		{
			Ui::Add(Body, Ui::Text(Tree, Label, 10, Ui::Soft), FMargin(0.f, 4.f, 0.f, 2.f));
			UEditableTextBox* Box = Tree.ConstructWidget<UEditableTextBox>();
			// Dark, readable typing.
			const FSlateColor Ink(FLinearColor::FromSRGBColor(Ui::Ink));
			Box->WidgetStyle.SetForegroundColor(Ink);
			Box->WidgetStyle.SetFocusedForegroundColor(Ink);
			Box->WidgetStyle.TextStyle.SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 11));
			Box->WidgetStyle.TextStyle.SetColorAndOpacity(Ink);
			Ui::Add(Body, Box, FMargin(0.f, 0.f, 0.f, 4.f));
			return Box;
		};

		Ui::Add(Body, Ui::Text(Tree, TEXT("Your board"), 22, Ui::Ink, true));

		Heading(TEXT("1. Your resume"));
		Resume = Ui::Text(Tree, TEXT(""), 11);
		Ui::Add(Body, Resume);
		UHorizontalBox* UploadRow = Tree.ConstructWidget<UHorizontalBox>();
		Ui::Add(UploadRow, Ui::Button(Tree, TEXT("Upload resume (PDF or text)"), [this]() { Upload(); }, true), FMargin(0.f));
		Ui::Add(Body, UploadRow);

		Heading(TEXT("2. What you want"));
		Keywords = Field(TEXT("Job title words, separated by commas"));
		Places = Field(TEXT("Places you would work, separated by semicolons"));
		Term = Field(TEXT("Year or term"));
		Ui::Add(Body, Ui::Text(Tree, TEXT("Anything else about the job you are looking for"), 10, Ui::Soft), FMargin(0.f, 4.f, 0.f, 2.f));
		USizeBox* Tall = Tree.ConstructWidget<USizeBox>();
		Tall->SetHeightOverride(72.f);
		Notes = Tree.ConstructWidget<UMultiLineEditableTextBox>();
		const FSlateColor Ink(FLinearColor::FromSRGBColor(Ui::Ink));
		Notes->WidgetStyle.SetForegroundColor(Ink);
		Notes->WidgetStyle.SetFocusedForegroundColor(Ink);
		Notes->WidgetStyle.TextStyle.SetColorAndOpacity(Ink);
		Tall->SetContent(Notes);
		Ui::Add(Body, Tall);

		Heading(TEXT("3. How much"));
		Ready = Field(TEXT("Applications to keep ready for you (1-20)"));
		DailyLimit = Field(TEXT("Most to prepare in one day (each costs a few cents of API credit)"));
		UHorizontalBox* SearchRow = Tree.ConstructWidget<UHorizontalBox>();
		UActionButton* Toggle = Ui::Button(Tree, TEXT("Keep searching: on"), [this]()
		{
			bKeepSearching = !bKeepSearching;
			ShowSearch();
		});
		SearchLabel = Cast<UTextBlock>(Toggle->GetContent());
		Ui::Add(SearchRow, Toggle, FMargin(0.f));
		Ui::Add(Body, SearchRow, FMargin(0.f, 6.f, 0.f, 10.f));

		Message = Ui::Text(Tree, TEXT(""), 11, FColor(0, 100, 45), true);
		Ui::Add(Body, Message);
		UHorizontalBox* Buttons = Tree.ConstructWidget<UHorizontalBox>();
		Ui::Add(Buttons, Ui::Button(Tree, TEXT("Save"), [this]() { Save(); }, true), FMargin(0.f, 0.f, 8.f, 0.f));
		Ui::Add(Buttons, Ui::Button(Tree, TEXT("Close"), [this]()
		{
			if (OnClose)
			{
				OnClose();
			}
		}), FMargin(0.f));
		Ui::Add(Body, Buttons);
	}
	return Super::RebuildWidget();
}

void UBoardWidget::Open()
{
	const FSettings Settings = FSettings::Load();
	Keywords->SetText(FText::FromString(FString::Join(Settings.Keywords, TEXT(", "))));
	Places->SetText(FText::FromString(FString::Join(FResumeImporter::OpenTo(), TEXT("; "))));
	Term->SetText(FText::FromString(Settings.Term));
	Notes->SetText(FText::FromString(Settings.Notes));
	Ready->SetText(FText::AsNumber(Settings.Ready));
	DailyLimit->SetText(FText::AsNumber(Settings.DailyLimit));
	// First time round, searching is on unless you switch it off before saving.
	bKeepSearching = !Settings.bSetUp || Settings.bKeepSearching;
	Message->SetText(FText::FromString(Settings.bSetUp ? TEXT("")
		: TEXT("Welcome! Add your resume, say what you want, then press Save.")));
	ShowResume();
	ShowSearch();
}

void UBoardWidget::ShowResume()
{
	Resume->SetText(FText::FromString(FResumeImporter::Summary()));
}

void UBoardWidget::ShowSearch()
{
	SearchLabel->SetText(FText::FromString(bKeepSearching ? TEXT("Keep searching: ON") : TEXT("Keep searching: OFF")));
}

void UBoardWidget::Upload()
{
	if (bImporting)
	{
		return;
	}
	bImporting = true;
	Message->SetText(FText::FromString(TEXT("Choose a file, then give me a moment to read it...")));
	TWeakObjectPtr<UBoardWidget> Self(this);
	FResumeImporter::ChooseAndImport([Self](const FString& Result)
	{
		if (Self.IsValid())
		{
			Self->bImporting = false;
			Self->Message->SetText(FText::FromString(Result));
			Self->ShowResume();
		}
	});
}

void UBoardWidget::Save()
{
	FSettings Settings = FSettings::Load();
	Settings.Keywords = Split(Keywords->GetText(), TEXT(","));
	// Left blank, the places stay as they were.
	const TArray<FString> Where = Split(Places->GetText(), TEXT(";"));
	if (Where.Num() > 0)
	{
		Settings.Places = Where;
		FResumeImporter::SetOpenTo(Where);
	}
	Settings.Term = Term->GetText().ToString().TrimStartAndEnd();
	Settings.Notes = Notes->GetText().ToString().TrimStartAndEnd();
	Settings.Ready = FMath::Clamp(FCString::Atoi(*Ready->GetText().ToString()), 1, 20);
	Settings.DailyLimit = FMath::Clamp(FCString::Atoi(*DailyLimit->GetText().ToString()), 1, 100);
	Settings.bKeepSearching = bKeepSearching;
	Settings.bSetUp = true;
	Settings.Save();
	Ready->SetText(FText::AsNumber(Settings.Ready));
	DailyLimit->SetText(FText::AsNumber(Settings.DailyLimit));
	FPipeline::Wake();
	Message->SetText(FText::FromString(bKeepSearching
		? TEXT("Saved. The agents will get to work.") : TEXT("Saved. Searching is off.")));
}
