#include "UI/PanelContent.h"

#include "Data/Jobs.h"
#include "Dom/JsonObject.h"

namespace
{
	const FColor BadgeGreen(0, 110, 55);
	const FColor BadgeOrange(170, 85, 0);
	const FColor BadgeRed(150, 20, 50);
	const FColor BadgeBlue(45, 80, 160);
	constexpr int32 MaxCards = 10;

	FString Short(const FString& Text, int32 Length)
	{
		const FString Line = Text.Replace(TEXT("\n"), TEXT(" "));
		return Line.Len() > Length ? Line.Left(Length - 3) + TEXT("...") : Line;
	}

	void Badge(FPanelItem& Item, const FString& Status)
	{
		struct FLook { const TCHAR* Status; const TCHAR* Label; FColor Color; };
		const FLook Looks[] = {
			{ TEXT("new"), TEXT("WAITING"), BadgeBlue }, { TEXT("pass"), TEXT("READY"), BadgeGreen },
			{ TEXT("flagged"), TEXT("CHECK IT"), BadgeOrange }, { TEXT("send_back"), TEXT("SENT BACK"), BadgeOrange },
			{ TEXT("filled"), TEXT("FILLED, SUBMIT IT"), BadgeBlue }, { TEXT("submitted"), TEXT("SUBMITTED"), BadgeGreen },
			{ TEXT("skipped"), TEXT("SKIPPED"), FColor(120, 110, 130) }, { TEXT("error"), TEXT("FAILED"), BadgeRed } };
		for (const FLook& Look : Looks)
		{
			if (Status == Look.Status)
			{
				Item.Badge = Look.Label;
				Item.BadgeColor = Look.Color;
			}
		}
	}

	TSharedPtr<FJsonObject> LatestDraft(const TArray<TSharedPtr<FJsonValue>>& Drafts, const FString& JobId)
	{
		for (int32 i = Drafts.Num() - 1; i >= 0; --i)
		{
			FString Id;
			const TSharedPtr<FJsonObject> Draft = Drafts[i]->AsObject();
			if (Draft->TryGetStringField(TEXT("job_id"), Id) && Id == JobId)
			{
				return Draft;
			}
		}
		return nullptr;
	}

	FPanelItem Card(const TSharedRef<FJsonObject>& Job)
	{
		FPanelItem Item;
		Item.Title = Job->GetStringField(TEXT("company"));
		Item.Subtitle = Job->GetStringField(TEXT("title"));
		return Item;
	}

	void ResumeButton(FPanelItem& Item, const TSharedRef<FJsonObject>& Job)
	{
		FString File;
		if (Job->TryGetStringField(TEXT("resume_file"), File))
		{
			Item.Buttons.Emplace(TEXT("Open resume"), TEXT("open:") + File);
		}
	}
}

FPanelContent FPanelContent::ForAgent(const FString& Name, const FString& Status,
	const TArray<TSharedPtr<FJsonValue>>& Events, const TArray<TSharedPtr<FJsonValue>>& Drafts,
	const TArray<TSharedPtr<FJsonValue>>& Jobs)
{
	FPanelContent Out;
	Out.Title = Name;
	Out.Status = Status;

	// Newest first, in your own time zone.
	const FTimespan Zone = FDateTime::Now() - FDateTime::UtcNow();
	for (int32 i = Events.Num() - 1; i >= 0 && Out.Activity.Num() < 3; --i)
	{
		const TSharedPtr<FJsonObject> Event = Events[i]->AsObject();
		const FString Action = Event->GetStringField(TEXT("action"));
		if (Event->GetStringField(TEXT("agent")) != Name || Action == TEXT("tokens"))
		{
			continue;
		}
		FString Stamp, Time;
		FDateTime Utc;
		if (Event->TryGetStringField(TEXT("time"), Stamp) && FDateTime::ParseIso8601(*Stamp, Utc))
		{
			Time = (Utc + Zone).ToString(TEXT("%H:%M   "));
		}
		Out.Activity.Add(Time + Short(Action.Replace(TEXT("_"), TEXT(" ")) + TEXT(": ") + Event->GetStringField(TEXT("message")), 64));
	}

	int32 Ready = 0;
	for (int32 i = Jobs.Num() - 1; i >= 0; --i)
	{
		const TSharedRef<FJsonObject> Job = Jobs[i]->AsObject().ToSharedRef();
		Ready += Jobs::IsReady(Job) ? 1 : 0;
		if (Out.Items.Num() >= MaxCards)
		{
			continue;
		}
		FPanelItem Item = Card(Job);
		const TSharedPtr<FJsonObject> Draft = LatestDraft(Drafts, Job->GetStringField(TEXT("id")));
		if (Name == TEXT("Scout"))
		{
			Item.Subtitle += TEXT("\n") + Job->GetStringField(TEXT("location"));
			Badge(Item, Jobs::Status(Job));
			Item.Buttons.Emplace(TEXT("View posting"), TEXT("url:") + Job->GetStringField(TEXT("url")));
		}
		else if (!Draft.IsValid())
		{
			continue;
		}
		else if (Name == TEXT("Tailor"))
		{
			Item.Badge = FString::Printf(TEXT("DRAFT %d"), int32(Draft->GetNumberField(TEXT("version"))));
			ResumeButton(Item, Job);
		}
		else if (Name == TEXT("Editor"))
		{
			const TArray<TSharedPtr<FJsonValue>>* Answers = nullptr;
			Draft->TryGetArrayField(TEXT("answers"), Answers);
			if (!Answers || Answers->Num() == 0)
			{
				Item.Subtitle += TEXT("\nNo written questions.");
			}
			else
			{
				for (const TSharedPtr<FJsonValue>& Value : *Answers)
				{
					FString Question, Answer;
					Value->AsObject()->TryGetStringField(TEXT("question"), Question);
					Value->AsObject()->TryGetStringField(TEXT("answer"), Answer);
					Item.Subtitle += TEXT("\n\nQ: ") + Short(Question, 90) + TEXT("\nA: ")
						+ (Answer.IsEmpty() ? FString(TEXT("(left for you)")) : Short(Answer, 220));
				}
			}
			ResumeButton(Item, Job);
		}
		else
		{
			Badge(Item, Draft->GetStringField(TEXT("verdict")));
			const TArray<TSharedPtr<FJsonValue>>& Reasons = Draft->GetArrayField(TEXT("reasons"));
			for (int32 r = 0; r < Reasons.Num() && r < 3; ++r)
			{
				Item.Subtitle += TEXT("\n- ") + Short(Reasons[r]->AsString(), 110);
			}
			if (Reasons.Num() == 0)
			{
				Item.Subtitle += TEXT("\nAll checks passed.");
			}
		}
		Out.Items.Add(MoveTemp(Item));
	}

	Out.Summary = Name == TEXT("Scout")
		? FString::Printf(TEXT("%d jobs found, %d ready for you"), Jobs.Num(), Ready)
		: Name == TEXT("Tailor") ? TEXT("Resumes written for each job")
		: Name == TEXT("Editor") ? TEXT("Polished answers to application questions")
		: TEXT("Verdicts on each application");
	return Out;
}

FPanelContent FPanelContent::ForInbox(const TArray<TSharedPtr<FJsonValue>>& Drafts,
	const TArray<TSharedPtr<FJsonValue>>& Jobs)
{
	FPanelContent Out;
	Out.Title = TEXT("Your inbox");
	for (const TSharedPtr<FJsonValue>& Value : Jobs)
	{
		const TSharedRef<FJsonObject> Job = Value->AsObject().ToSharedRef();
		if (!Jobs::IsReady(Job))
		{
			continue;
		}
		const FString Id = Job->GetStringField(TEXT("id"));
		const FString Status = Jobs::Status(Job);
		FPanelItem Item = Card(Job);
		Badge(Item, Status);
		FString Note;
		if (Job->TryGetStringField(TEXT("fill_note"), Note))
		{
			Item.Subtitle += TEXT("\n") + Short(Note, 200);
		}
		if (Status == TEXT("flagged"))
		{
			if (const TSharedPtr<FJsonObject> Draft = LatestDraft(Drafts, Id))
			{
				const TArray<TSharedPtr<FJsonValue>>& Reasons = Draft->GetArrayField(TEXT("reasons"));
				for (int32 r = 0; r < Reasons.Num() && r < 2; ++r)
				{
					Item.Subtitle += TEXT("\n- ") + Short(Reasons[r]->AsString(), 100);
				}
			}
		}
		Item.Buttons.Emplace(Status == TEXT("filled") ? TEXT("Fill again") : TEXT("Submit"), TEXT("fill:") + Id);
		ResumeButton(Item, Job);
		Item.Buttons.Emplace(TEXT("I submitted it"), TEXT("done:") + Id);
		Item.Buttons.Emplace(TEXT("Skip"), TEXT("skip:") + Id);
		Out.Items.Add(MoveTemp(Item));
	}
	Out.Status = FString::Printf(TEXT("%d ready"), Out.Items.Num());
	Out.Summary = Out.Items.Num() > 0
		? TEXT("Submit opens the real form and fills it in. You press the final submit button.")
		: TEXT("Nothing waiting yet.");
	return Out;
}

FString FPanelContent::Signature() const
{
	FString Out = Title + Status + Summary + FString::Join(Activity, TEXT("|"));
	for (const FPanelItem& Item : Items)
	{
		Out += Item.Title + Item.Subtitle + Item.Badge;
	}
	return Out;
}
