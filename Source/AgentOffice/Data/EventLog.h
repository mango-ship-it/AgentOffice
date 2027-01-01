#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

/** Saves the app's records as JSON files outside the project folder. */
class FEventLog
{
public:
	static FString DataDir();
	static TSharedPtr<FJsonObject> ParseJson(const FString& Text);
	static TSharedPtr<FJsonObject> Load(const FString& FileName);
	/** The records saved by Append. Empty if the file is missing or half written. */
	static TArray<TSharedPtr<FJsonValue>> LoadArray(const FString& FileName);
	/** Replaces FileName with these records. */
	static void SaveArray(const FString& FileName, const TArray<TSharedPtr<FJsonValue>>& Records);
	static FString ToString(const TSharedRef<FJsonObject>& Json);

	/** Adds a record to the array in FileName, filling in "id" and "time". */
	static void Append(const FString& FileName, const TSharedRef<FJsonObject>& Record);
	static void Event(const FString& Agent, const FString& JobId, const FString& Action, const FString& Message);
};
