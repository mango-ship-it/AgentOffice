#include "Data/Jobs.h"

#include "Data/EventLog.h"

TArray<TSharedPtr<FJsonObject>> Jobs::Load()
{
	TArray<TSharedPtr<FJsonObject>> Out;
	for (const TSharedPtr<FJsonValue>& Value : FEventLog::LoadArray(TEXT("jobs.json")))
	{
		Out.Add(Value->AsObject());
	}
	return Out;
}

TSharedPtr<FJsonObject> Jobs::Find(const FString& Id)
{
	for (const TSharedPtr<FJsonObject>& Job : Load())
	{
		if (Job->GetStringField(TEXT("id")) == Id)
		{
			return Job;
		}
	}
	return nullptr;
}

void Jobs::Put(const TSharedRef<FJsonObject>& Job)
{
	TArray<TSharedPtr<FJsonValue>> Values = FEventLog::LoadArray(TEXT("jobs.json"));
	const FString Id = Job->GetStringField(TEXT("id"));
	const int32 Index = Values.IndexOfByPredicate(
		[&Id](const TSharedPtr<FJsonValue>& Value) { return Value->AsObject()->GetStringField(TEXT("id")) == Id; });
	if (Index == INDEX_NONE)
	{
		Values.Add(MakeShared<FJsonValueObject>(Job));
	}
	else
	{
		Values[Index] = MakeShared<FJsonValueObject>(Job);
	}
	FEventLog::SaveArray(TEXT("jobs.json"), Values);
}

void Jobs::SetStatus(const FString& Id, const FString& NewStatus)
{
	if (const TSharedPtr<FJsonObject> Job = Find(Id))
	{
		Job->SetStringField(TEXT("status"), NewStatus);
		Put(Job.ToSharedRef());
	}
}

FString Jobs::Status(const TSharedRef<FJsonObject>& Job)
{
	FString Out = TEXT("new");
	Job->TryGetStringField(TEXT("status"), Out);
	return Out;
}

bool Jobs::IsReady(const TSharedRef<FJsonObject>& Job)
{
	const FString Now = Status(Job);
	return Now == TEXT("pass") || Now == TEXT("flagged") || Now == TEXT("filled");
}
