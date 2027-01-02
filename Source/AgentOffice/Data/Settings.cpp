#include "Data/Settings.h"

#include "Agents/ScoutAgent.h"
#include "Data/EventLog.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FSettings FSettings::Load()
{
	FSettings Out;
	const TSharedPtr<FJsonObject> Json = FScoutAgent::Criteria();
	Json->TryGetStringArrayField(TEXT("keywords"), Out.Keywords);
	Json->TryGetStringArrayField(TEXT("places"), Out.Places);
	Json->TryGetStringField(TEXT("term"), Out.Term);
	Json->TryGetStringField(TEXT("notes"), Out.Notes);
	Json->TryGetNumberField(TEXT("ready"), Out.Ready);
	Json->TryGetNumberField(TEXT("daily_limit"), Out.DailyLimit);
	Json->TryGetBoolField(TEXT("keep_searching"), Out.bKeepSearching);
	Json->TryGetBoolField(TEXT("set_up"), Out.bSetUp);
	return Out;
}

void FSettings::Save() const
{
	const TSharedRef<FJsonObject> Json = FScoutAgent::Criteria();
	auto Strings = [&Json](const TCHAR* Field, const TArray<FString>& Items)
	{
		TArray<TSharedPtr<FJsonValue>> Values;
		for (const FString& Item : Items)
		{
			Values.Add(MakeShared<FJsonValueString>(Item));
		}
		Json->SetArrayField(Field, Values);
	};
	Strings(TEXT("keywords"), Keywords);
	Strings(TEXT("places"), Places);
	Json->SetStringField(TEXT("term"), Term);
	Json->SetStringField(TEXT("notes"), Notes);
	Json->SetNumberField(TEXT("ready"), Ready);
	Json->SetNumberField(TEXT("daily_limit"), DailyLimit);
	Json->SetBoolField(TEXT("keep_searching"), bKeepSearching);
	Json->SetBoolField(TEXT("set_up"), bSetUp);
	FFileHelper::SaveStringToFile(FEventLog::ToString(Json),
		*FPaths::Combine(FEventLog::DataDir(), TEXT("criteria.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
