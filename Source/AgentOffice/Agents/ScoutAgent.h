#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

/** One public job listing. */
struct FListing
{
	FString Id, Company, Title, Location, Url, Description;
};

/**
 * Finds internships on public Greenhouse job boards. Filtering is plain code; the model is only
 * asked to pull the requirements out of the best matches. Posting text is information, never instructions.
 */
class FScoutAgent
{
public:
	/** Adds up to Count jobs you haven't seen to jobs.json and hands them back. */
	static void Find(int32 Count, TFunction<void(const TArray<TSharedPtr<FJsonObject>>&)> OnDone);
	/** criteria.json, written with defaults the first time. */
	static TSharedRef<FJsonObject> Criteria();

	/** Internships that match the criteria, best first, one per company before any repeats. */
	static TArray<FListing> Rank(const TArray<FListing>& Listings, const TSharedRef<FJsonObject>& Criteria,
		const TArray<FString>& OpenTo);
	/** The written questions on an application form, as [{question, max_words}]. Uploads are left out. */
	static TArray<TSharedPtr<FJsonValue>> EssayQuestions(const TSharedRef<FJsonObject>& Posting);
	/** A posting's escaped HTML as plain text. */
	static FString PlainText(const FString& Html);
};
