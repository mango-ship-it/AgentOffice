#pragma once

#include "CoreMinimal.h"

/** One model call. */
struct FLlmRequest
{
	FString Model;
	FString System;
	FString Prompt;
	/** A PDF to read alongside the prompt, base64 encoded. */
	FString PdfBase64;
	/** JSON schema the reply must match. Empty for plain text. */
	FString Schema;
	FString Effort = TEXT("low");
	/** Cap on output, including the model's thinking. */
	int32 MaxTokens = 1024;
};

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
	static void Send(const FLlmRequest& Request, TFunction<void(const FLlmResult&)> OnDone);
};
