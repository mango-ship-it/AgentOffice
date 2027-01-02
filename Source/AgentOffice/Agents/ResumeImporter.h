#pragma once

#include "CoreMinimal.h"

/** Turns your resume file into profile.json, the only facts the agents may use. */
class FResumeImporter
{
public:
	/** Opens a file chooser and reads the pick. OnDone gets a sentence saying what happened. */
	static void ChooseAndImport(TFunction<void(const FString&)> OnDone);
	/** One line about the saved profile. */
	static FString Summary();
	/** Places you would work; the Inspector checks jobs against them. */
	static TArray<FString> OpenTo();
	static void SetOpenTo(const TArray<FString>& Places);
};
