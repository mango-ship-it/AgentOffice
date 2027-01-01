#include "Agents/AgentBase.h"

#include "Data/EventLog.h"

void FAgentBase::AskForJson(const FString& Agent, const FString& JobId, const FLlmRequest& Request,
	TFunction<void(TSharedPtr<FJsonObject>, const FString& Error)> OnDone)
{
	FLlmClient::Send(Request, [Agent, JobId, OnDone](const FLlmResult& Result)
	{
		FEventLog::Event(Agent, JobId, TEXT("tokens"),
			FString::Printf(TEXT("in %d, out %d"), Result.InputTokens, Result.OutputTokens));
		const TSharedPtr<FJsonObject> Json = Result.bOk ? FEventLog::ParseJson(Result.Text) : nullptr;
		OnDone(Json, Json.IsValid() ? FString() : Result.Text);
	});
}
