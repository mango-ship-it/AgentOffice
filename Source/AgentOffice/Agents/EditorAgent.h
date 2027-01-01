#pragma once

#include "Agents/AgentBase.h"

/** Polishes Tailor's draft and answers the posting's written questions. The Inspector checks the result. */
class FEditorAgent
{
public:
	/** OnDone gets a draft shaped like Tailor's, plus "answers": [{question, answer}]. */
	static void Run(const TSharedRef<FJsonObject>& Profile, const TSharedRef<FJsonObject>& Job,
		const TSharedRef<FJsonObject>& Draft, const TArray<FString>& SendBackReasons,
		TFunction<void(TSharedPtr<FJsonObject>, const FString& Error)> OnDone);

	/** The answers as text, empty if the job asks no questions. */
	static FString RenderAnswers(const TSharedRef<FJsonObject>& Draft);
};
