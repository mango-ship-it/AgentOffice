#include "Data/EventLog.h"

#include "AgentOffice.h"
#include "HAL/PlatformProcess.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

FString FEventLog::DataDir()
{
	return FPaths::Combine(FPlatformProcess::UserDir(), TEXT("AgentOfficeData"));
}

TSharedPtr<FJsonObject> FEventLog::ParseJson(const FString& Text)
{
	TSharedPtr<FJsonObject> Json;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	FJsonSerializer::Deserialize(Reader, Json);
	return Json;
}

TSharedPtr<FJsonObject> FEventLog::Load(const FString& FileName)
{
	FString Text;
	return FFileHelper::LoadFileToString(Text, *FPaths::Combine(DataDir(), FileName)) ? ParseJson(Text) : nullptr;
}

TArray<TSharedPtr<FJsonValue>> FEventLog::LoadArray(const FString& FileName)
{
	TArray<TSharedPtr<FJsonValue>> Records;
	FString Text;
	if (FFileHelper::LoadFileToString(Text, *FPaths::Combine(DataDir(), FileName)))
	{
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Records))
		{
			Records.Reset();
		}
	}
	return Records;
}

void FEventLog::SaveArray(const FString& FileName, const TArray<TSharedPtr<FJsonValue>>& Records)
{
	FString Text;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Records, Writer);
	FFileHelper::SaveStringToFile(Text, *FPaths::Combine(DataDir(), FileName), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

FString FEventLog::ToString(const TSharedRef<FJsonObject>& Json)
{
	FString Text;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Json, Writer);
	return Text;
}

void FEventLog::Append(const FString& FileName, const TSharedRef<FJsonObject>& Record)
{
	const FString Path = FPaths::Combine(DataDir(), FileName);
	TArray<TSharedPtr<FJsonValue>> Records;
	FString Text;
	if (FFileHelper::LoadFileToString(Text, *Path))
	{
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Records))
		{
			UE_LOG(LogAgentOffice, Error, TEXT("%s is damaged, so nothing was written to it"), *FileName);
			return;
		}
	}

	Record->SetStringField(TEXT("id"), FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens));
	Record->SetStringField(TEXT("time"), FDateTime::UtcNow().ToIso8601());
	Records.Add(MakeShared<FJsonValueObject>(Record));

	Text.Reset();
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Records, Writer);
	FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void FEventLog::Event(const FString& Agent, const FString& JobId, const FString& Action, const FString& Message)
{
	UE_LOG(LogAgentOffice, Display, TEXT("[%s] %s: %s"), *Agent, *Action, *Message);
	const TSharedRef<FJsonObject> Record = MakeShared<FJsonObject>();
	Record->SetStringField(TEXT("agent"), Agent);
	Record->SetStringField(TEXT("job_id"), JobId);
	Record->SetStringField(TEXT("action"), Action);
	Record->SetStringField(TEXT("message"), Message);
	Append(TEXT("events.json"), Record);
}
