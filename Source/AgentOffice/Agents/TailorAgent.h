#pragma once

#include "Agents/AgentBase.h"

/** Adapts the master profile to one job, naming the source of every bullet. */
class FTailorAgent
{
public:
	static void Run(const TSharedRef<FJsonObject>& Profile, const TSharedRef<FJsonObject>& Job,
		const TArray<FString>& SendBackReasons,
		TFunction<void(TSharedPtr<FJsonObject>, const FString& Error)> OnDone);

	/** Builds the resume text. Contact details, titles and dates come straight from the profile. */
	static FString Render(const TSharedRef<FJsonObject>& Profile, const TSharedRef<FJsonObject>& Draft);

	/** The profile without name and contact details, which no model needs. */
	static FString ProfileForModel(const TSharedRef<FJsonObject>& Profile);
};
