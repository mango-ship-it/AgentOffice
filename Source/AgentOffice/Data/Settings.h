#pragma once

#include "CoreMinimal.h"

/** What you set on the bulletin board, kept in criteria.json. */
struct FSettings
{
	TArray<FString> Keywords, Places;
	FString Term = TEXT("2027");
	/** What you want, in your own words. */
	FString Notes;
	/** Applications to keep ready for you. */
	int32 Ready = 5;
	/** Most applications the agents prepare in a day, to cap model costs. */
	int32 DailyLimit = 20;
	bool bKeepSearching = false;
	/** False until you have saved the board once. */
	bool bSetUp = false;

	static FSettings Load();
	/** Keeps anything else in criteria.json, such as the job boards. */
	void Save() const;
};
