#include "Pipeline/Filler.h"

#include "Data/EventLog.h"
#include "Data/Jobs.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FProcHandle Running;
	FString RunningJob;

	FString ResultPath()
	{
		return FPaths::Combine(FEventLog::DataDir(), TEXT("fill_result.json"));
	}
}

FString FFiller::Start(const FString& JobId)
{
	if (Running.IsValid())
	{
		return TEXT("Still filling the last one.");
	}
	const TSharedPtr<FJsonObject> Job = Jobs::Find(JobId);
	const TSharedPtr<FJsonObject> Profile = FEventLog::Load(TEXT("profile.json"));
	if (!Job.IsValid() || !Profile.IsValid())
	{
		return TEXT("I can't find that job or your profile.");
	}

	// Greenhouse's own form page, which is the same for every company.
	FString Url = Job->GetStringField(TEXT("url")), Board, Number;
	if (JobId.Split(TEXT("-"), &Board, &Number, ESearchCase::IgnoreCase, ESearchDir::FromEnd) && Number.IsNumeric())
	{
		Url = FString::Printf(TEXT("https://job-boards.greenhouse.io/%s/jobs/%s"), *Board, *Number);
	}

	FString Node;
	for (const TCHAR* Path : { TEXT("/opt/homebrew/bin/node"), TEXT("/usr/local/bin/node") })
	{
		if (Node.IsEmpty() && FPaths::FileExists(Path))
		{
			Node = Path;
		}
	}
	if (Node.IsEmpty() || !FPaths::DirectoryExists(TEXT("/Applications/Google Chrome.app")))
	{
		FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
		return TEXT("Opened the page. Filling it in needs Node and Google Chrome.");
	}

	const TSharedRef<FJsonObject> Request = MakeShared<FJsonObject>();
	Request->SetStringField(TEXT("url"), Url);
	Request->SetStringField(TEXT("workDir"), FEventLog::DataDir());
	Request->SetStringField(TEXT("result"), ResultPath());
	for (const TCHAR* Field : { TEXT("name"), TEXT("email"), TEXT("phone") })
	{
		FString Value;
		Profile->TryGetStringField(Field, Value);
		Request->SetStringField(Field, Value);
	}
	FString Resume;
	TArray<TSharedPtr<FJsonValue>> Answers;
	for (const TSharedPtr<FJsonValue>& Value : FEventLog::LoadArray(TEXT("drafts.json")))
	{
		const TSharedPtr<FJsonObject> Draft = Value->AsObject();
		if (Draft->GetStringField(TEXT("job_id")) == JobId)
		{
			Resume = Draft->GetStringField(TEXT("resume"));
			const TArray<TSharedPtr<FJsonValue>>* Written = nullptr;
			if (Draft->TryGetArrayField(TEXT("answers"), Written))
			{
				Answers = *Written;
			}
		}
	}
	if (Resume.IsEmpty())
	{
		return TEXT("There is no resume for that job yet.");
	}
	// Never send a resume written under another name.
	if (!Resume.StartsWith(Profile->GetStringField(TEXT("name"))))
	{
		return TEXT("This resume was written from an older profile. Skip it and the agents will find more.");
	}
	Request->SetStringField(TEXT("resume"), Resume);
	Request->SetArrayField(TEXT("answers"), Answers);

	const FString RequestPath = FPaths::Combine(FEventLog::DataDir(), TEXT("fill_request.json"));
	FFileHelper::SaveStringToFile(FEventLog::ToString(Request), *RequestPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	IFileManager::Get().Delete(*ResultPath(), false, true, true);
	const FString Script = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Tools/filler/fill.mjs")));
	Running = FPlatformProcess::CreateProc(*Node, *FString::Printf(TEXT("\"%s\" \"%s\""), *Script, *RequestPath),
		true, true, true, nullptr, 0, nullptr, nullptr);
	if (!Running.IsValid())
	{
		return TEXT("I could not start the form filler.");
	}
	RunningJob = JobId;
	FEventLog::Event(TEXT("Inspector"), JobId, TEXT("fill"), TEXT("filling in the form"));
	return TEXT("The Inspector is filling the form. Watch for the Chrome window.");
}

void FFiller::Poll()
{
	if (!Running.IsValid() || FPlatformProcess::IsProcRunning(Running))
	{
		return;
	}
	FPlatformProcess::CloseProc(Running);
	Running.Reset();
	const TSharedPtr<FJsonObject> Result = FEventLog::Load(TEXT("fill_result.json"));
	const bool bOk = Result.IsValid() && Result->GetBoolField(TEXT("ok"));
	const FString Note = Result.IsValid() ? Result->GetStringField(TEXT("note")) : FString(TEXT("The form filler stopped early."));
	if (const TSharedPtr<FJsonObject> Job = Jobs::Find(RunningJob))
	{
		Job->SetStringField(TEXT("fill_note"), Note);
		if (bOk)
		{
			Job->SetStringField(TEXT("status"), TEXT("filled"));
		}
		Jobs::Put(Job.ToSharedRef());
	}
	FEventLog::Event(TEXT("Inspector"), RunningJob, bOk ? TEXT("filled") : TEXT("error"), Note);
}
