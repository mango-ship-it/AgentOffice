#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Llm/LlmClient.h"

/** Shared by the agents: one model call that must return JSON matching a schema. */
class FAgentBase
{
public:
	/** OnDone gets null and an error message if the call or the parsing failed. */
	static void AskForJson(const FString& Agent, const FString& JobId, const FLlmRequest& Request,
		TFunction<void(TSharedPtr<FJsonObject>, const FString& Error)> OnDone);
};
