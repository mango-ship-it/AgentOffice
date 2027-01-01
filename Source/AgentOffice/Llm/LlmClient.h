#pragma once

#include "CoreMinimal.h"

/** Result of one model call. Text holds the reply, or the error message if bOk is false. */
struct FLlmResult
{
	bool bOk = false;
	FString Text;
	int32 InputTokens = 0;
	int32 OutputTokens = 0;
};

/** The only code in the app that calls a model. */
class FLlmClient
{
public:
	static void Send(const FString& Model, const FString& Prompt, int32 MaxTokens,
		TFunction<void(const FLlmResult&)> OnDone);
};
