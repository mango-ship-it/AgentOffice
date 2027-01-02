#include "Llm/LlmClient.h"

#include "AgentOffice.h"
#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	// The key lives outside the project so it can never be committed or packaged.
	FString KeyFilePath()
	{
		return FPaths::Combine(FPlatformProcess::UserDir(), TEXT("AgentOfficeData/api_key.txt"));
	}

	FString LoadApiKey()
	{
		FString Key;
		if (!FFileHelper::LoadFileToString(Key, *KeyFilePath()))
		{
			Key = FPlatformMisc::GetEnvironmentVariable(TEXT("ANTHROPIC_API_KEY"));
		}
		return Key.TrimStartAndEnd();
	}

	FLlmResult ParseResponse(FHttpResponsePtr Response, bool bConnected)
	{
		FLlmResult Result;
		if (!bConnected || !Response.IsValid())
		{
			Result.Text = TEXT("Could not reach the API");
			return Result;
		}

		const int32 Status = Response->GetResponseCode();
		TSharedPtr<FJsonObject> Json;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
		if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
		{
			Result.Text = FString::Printf(TEXT("HTTP %d: response was not JSON"), Status);
			return Result;
		}

		if (Status != 200)
		{
			FString Message = TEXT("unknown error");
			const TSharedPtr<FJsonObject>* Error = nullptr;
			if (Json->TryGetObjectField(TEXT("error"), Error))
			{
				(*Error)->TryGetStringField(TEXT("message"), Message);
			}
			Result.Text = FString::Printf(TEXT("HTTP %d: %s"), Status, *Message);
			return Result;
		}

		const TSharedPtr<FJsonObject>* Usage = nullptr;
		if (Json->TryGetObjectField(TEXT("usage"), Usage))
		{
			(*Usage)->TryGetNumberField(TEXT("input_tokens"), Result.InputTokens);
			(*Usage)->TryGetNumberField(TEXT("output_tokens"), Result.OutputTokens);
		}

		const TArray<TSharedPtr<FJsonValue>>* Content = nullptr;
		if (Json->TryGetArrayField(TEXT("content"), Content))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Content)
			{
				const TSharedPtr<FJsonObject>* Block = nullptr;
				FString Type, Text;
				if (Value->TryGetObject(Block)
					&& (*Block)->TryGetStringField(TEXT("type"), Type) && Type == TEXT("text")
					&& (*Block)->TryGetStringField(TEXT("text"), Text))
				{
					Result.Text += Text;
				}
			}
		}

		FString StopReason;
		Json->TryGetStringField(TEXT("stop_reason"), StopReason);
		Result.bOk = StopReason == TEXT("end_turn") && !Result.Text.IsEmpty();
		if (!Result.bOk)
		{
			Result.Text = FString::Printf(TEXT("No complete reply (stop_reason: %s)"), *StopReason);
		}
		return Result;
	}
}

void FLlmClient::Send(const FLlmRequest& Params, TFunction<void(const FLlmResult&)> OnDone)
{
	const FString ApiKey = LoadApiKey();
	if (ApiKey.IsEmpty())
	{
		FLlmResult Result;
		Result.Text = FString::Printf(TEXT("No API key. Put it in %s"), *KeyFilePath());
		OnDone(Result);
		return;
	}

	const TSharedRef<FJsonObject> Message = MakeShared<FJsonObject>();
	Message->SetStringField(TEXT("role"), TEXT("user"));
	if (Params.PdfBase64.IsEmpty())
	{
		Message->SetStringField(TEXT("content"), Params.Prompt);
	}
	else
	{
		const TSharedRef<FJsonObject> Source = MakeShared<FJsonObject>();
		Source->SetStringField(TEXT("type"), TEXT("base64"));
		Source->SetStringField(TEXT("media_type"), TEXT("application/pdf"));
		Source->SetStringField(TEXT("data"), Params.PdfBase64);
		const TSharedRef<FJsonObject> Document = MakeShared<FJsonObject>();
		Document->SetStringField(TEXT("type"), TEXT("document"));
		Document->SetObjectField(TEXT("source"), Source);
		const TSharedRef<FJsonObject> Text = MakeShared<FJsonObject>();
		Text->SetStringField(TEXT("type"), TEXT("text"));
		Text->SetStringField(TEXT("text"), Params.Prompt);
		Message->SetArrayField(TEXT("content"), { MakeShared<FJsonValueObject>(Document), MakeShared<FJsonValueObject>(Text) });
	}

	const TSharedRef<FJsonObject> OutputConfig = MakeShared<FJsonObject>();
	OutputConfig->SetStringField(TEXT("effort"), Params.Effort);
	if (!Params.Schema.IsEmpty())
	{
		TSharedPtr<FJsonObject> Schema;
		const TSharedRef<TJsonReader<>> SchemaReader = TJsonReaderFactory<>::Create(Params.Schema);
		FJsonSerializer::Deserialize(SchemaReader, Schema);
		const TSharedRef<FJsonObject> Format = MakeShared<FJsonObject>();
		Format->SetStringField(TEXT("type"), TEXT("json_schema"));
		Format->SetObjectField(TEXT("schema"), Schema);
		OutputConfig->SetObjectField(TEXT("format"), Format);
	}

	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("model"), Params.Model);
	if (!Params.System.IsEmpty())
	{
		Body->SetStringField(TEXT("system"), Params.System);
	}
	// If Sonnet declines a request, the API retries it on a fallback model. Haiku has no fallback.
	const bool bFallback = Params.Model.StartsWith(TEXT("claude-sonnet"));
	if (bFallback)
	{
		Body->SetStringField(TEXT("fallbacks"), TEXT("default"));
	}
	Body->SetNumberField(TEXT("max_tokens"), Params.MaxTokens);
	Body->SetObjectField(TEXT("output_config"), OutputConfig);
	Body->SetArrayField(TEXT("messages"), { MakeShared<FJsonValueObject>(Message) });

	FString BodyString;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyString);
	FJsonSerializer::Serialize(Body, Writer);

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(TEXT("https://api.anthropic.com/v1/messages"));
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("content-type"), TEXT("application/json"));
	Request->SetHeader(TEXT("anthropic-version"), TEXT("2026-10-21"));
	Request->SetHeader(TEXT("x-api-key"), ApiKey);
	if (bFallback)
	{
		Request->SetHeader(TEXT("anthropic-beta"), TEXT("server-side-fallback-2026-07-01"));
	}
	Request->SetContentAsString(BodyString);
	Request->SetTimeout(180.f);
	Request->SetActivityTimeout(180.f);
	Request->OnProcessRequestComplete().BindLambda(
		[OnDone](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
		{
			OnDone(ParseResponse(Response, bConnected));
		});
	Request->ProcessRequest();
}

// Type AgentOffice.TestLlm in the editor's Cmd box to make one cheap call.
static FAutoConsoleCommand TestLlmCommand(
	TEXT("AgentOffice.TestLlm"),
	TEXT("Make one test model call and log the reply and token counts."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		FLlmRequest Request;
		Request.Model = TEXT("claude-haiku-5-5");
		Request.Prompt = TEXT("Reply with exactly: Hello from AgentOffice");
		FLlmClient::Send(Request,
			[](const FLlmResult& Result)
			{
				UE_LOG(LogAgentOffice, Display, TEXT("TestLlm %s: %s (tokens in %d, out %d)"),
					Result.bOk ? TEXT("OK") : TEXT("FAILED"), *Result.Text,
					Result.InputTokens, Result.OutputTokens);
			});
	}));
