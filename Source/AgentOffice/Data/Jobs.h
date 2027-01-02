#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

/** jobs.json: every application and where it has got to. */
namespace Jobs
{
	TArray<TSharedPtr<FJsonObject>> Load();
	TSharedPtr<FJsonObject> Find(const FString& Id);
	/** Replaces the saved job with the same id, or adds it. */
	void Put(const TSharedRef<FJsonObject>& Job);
	void SetStatus(const FString& Id, const FString& Status);
	FString Status(const TSharedRef<FJsonObject>& Job);
	/** Passed or flagged by the Inspector and still waiting for you. */
	bool IsReady(const TSharedRef<FJsonObject>& Job);
}
