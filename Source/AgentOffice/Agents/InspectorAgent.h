#pragma once

#include "Agents/AgentBase.h"

/** What the Inspector found. */
struct FInspection
{
	/** Problems Tailor can fix, so the draft is sent back. */
	TArray<FString> Fixes;
	/** Hard requirements you don't meet. Rewriting can't help, so you are told instead. */
	TArray<FString> Blockers;
};

class FInspectorAgent
{
public:
	/** The checks that need no model. */
	static FInspection CheckWithCode(const TSharedRef<FJsonObject>& Profile, const TSharedRef<FJsonObject>& Job,
		const TSharedRef<FJsonObject>& Draft);

	/** Each of the job's questions is answered, within its limit, with no numbers from nowhere. */
	static FInspection CheckAnswers(const TSharedRef<FJsonObject>& Profile, const TSharedRef<FJsonObject>& Job,
		const TSharedRef<FJsonObject>& Draft);

	/** The judgment calls. OnDone gets an error message if the call failed. */
	static void Judge(const TSharedRef<FJsonObject>& Profile, const TSharedRef<FJsonObject>& Job,
		const FString& Resume, TFunction<void(const FInspection&, const FString& Error)> OnDone);
};
