#include "Pipeline/Pipeline.h"

#include "AgentOffice.h"
#include "Agents/EditorAgent.h"
#include "Agents/InspectorAgent.h"
#include "Agents/ScoutAgent.h"
#include "Agents/TailorAgent.h"
#include "Data/EventLog.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{
	constexpr int32 MaxSendBacks = 2;
	bool bRunning = false;

	struct FRun
	{
		TSharedPtr<FJsonObject> Profile;
		TSharedPtr<FJsonObject> Job;
		FString JobId;
		int32 Version = 0;
		bool bPlantFakeSkill = false;
		/** Called with the verdict, or "error". */
		TFunction<void(const FString&)> OnDone;
	};

	void Draft(TSharedRef<FRun> Run, TArray<FString> Reasons);

	void Fail(const FString& Agent, TSharedRef<FRun> Run, const FString& Error)
	{
		FEventLog::Event(Agent, Run->JobId, TEXT("error"), Error);
		bRunning = false;
		Run->OnDone(TEXT("error"));
	}

	void Decide(TSharedRef<FRun> Run, const TSharedRef<FJsonObject>& Edited, const FString& Resume,
		const FInspection& Found)
	{
		const bool bSendBack = Found.Fixes.Num() > 0 && Run->Version <= MaxSendBacks;
		const FString Verdict = bSendBack ? TEXT("send_back")
			: (Found.Fixes.Num() + Found.Blockers.Num() > 0 ? TEXT("flagged") : TEXT("pass"));

		TArray<FString> Reasons = Found.Fixes;
		Reasons.Append(Found.Blockers);
		TArray<TSharedPtr<FJsonValue>> ReasonValues;
		for (const FString& Reason : Reasons)
		{
			ReasonValues.Add(MakeShared<FJsonValueString>(Reason));
		}

		const TSharedRef<FJsonObject> Record = MakeShared<FJsonObject>();
		Record->SetStringField(TEXT("job_id"), Run->JobId);
		Record->SetNumberField(TEXT("version"), Run->Version);
		Record->SetStringField(TEXT("resume"), Resume);
		const TArray<TSharedPtr<FJsonValue>>* Answers = nullptr;
		Edited->TryGetArrayField(TEXT("answers"), Answers);
		Record->SetArrayField(TEXT("answers"), Answers ? *Answers : TArray<TSharedPtr<FJsonValue>>());
		Record->SetStringField(TEXT("verdict"), Verdict);
		Record->SetArrayField(TEXT("reasons"), ReasonValues);
		FEventLog::Append(TEXT("drafts.json"), Record);

		FEventLog::Event(TEXT("Inspector"), Run->JobId, Verdict,
			Reasons.Num() > 0 ? FString::Join(Reasons, TEXT("; ")) : TEXT("all checks passed"));

		if (bSendBack)
		{
			Draft(Run, Found.Fixes);
			return;
		}

		const FString Path = FPaths::Combine(FEventLog::DataDir(),
			FString::Printf(TEXT("resume_%s_%s.txt"), *Run->JobId, *Verdict));
		FFileHelper::SaveStringToFile(Resume + FEditorAgent::RenderAnswers(Edited), *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		FEventLog::Event(TEXT("Pipeline"), Run->JobId, TEXT("done"), TEXT("Resume saved to ") + Path);
		bRunning = false;
		Run->OnDone(Verdict);
	}

	/** The Inspector's turn: code checks first, then the model. */
	void Review(TSharedRef<FRun> Run, TSharedRef<FJsonObject> Edited)
	{
		const TSharedRef<FJsonObject> Profile = Run->Profile.ToSharedRef();
		const TSharedRef<FJsonObject> Job = Run->Job.ToSharedRef();
		FEventLog::Event(TEXT("Inspector"), Run->JobId, TEXT("start"), TEXT("reviewing"));
		const FString Resume = FTailorAgent::Render(Profile, Edited);
		FInspection FromCode = FInspectorAgent::CheckWithCode(Profile, Job, Edited);
		const FInspection Answered = FInspectorAgent::CheckAnswers(Profile, Job, Edited);
		FromCode.Fixes.Append(Answered.Fixes);
		FromCode.Blockers.Append(Answered.Blockers);

		// Don't pay for a judgment call on a draft that is going back anyway.
		if (FromCode.Fixes.Num() > 0)
		{
			Decide(Run, Edited, Resume, FromCode);
			return;
		}
		FInspectorAgent::Judge(Profile, Job, Resume + FEditorAgent::RenderAnswers(Edited),
			[Run, Edited, Resume, FromCode](const FInspection& FromModel, const FString& JudgeError)
			{
				if (!JudgeError.IsEmpty())
				{
					Fail(TEXT("Inspector"), Run, JudgeError);
					return;
				}
				FInspection All = FromModel;
				All.Blockers.Append(FromCode.Blockers);
				Decide(Run, Edited, Resume, All);
			});
	}

	void Edit(TSharedRef<FRun> Run, TSharedRef<FJsonObject> Tailored, const TArray<FString>& Reasons)
	{
		const TSharedRef<FJsonObject> Profile = Run->Profile.ToSharedRef();
		const TSharedRef<FJsonObject> Job = Run->Job.ToSharedRef();

		// A draft with invented facts goes straight to the Inspector; no point paying to polish it.
		if (FInspectorAgent::CheckWithCode(Profile, Job, Tailored).Fixes.Num() > 0)
		{
			Review(Run, Tailored);
			return;
		}
		FEventLog::Event(TEXT("Editor"), Run->JobId, TEXT("start"), TEXT("polishing"));
		FEditorAgent::Run(Profile, Job, Tailored, Reasons,
			[Run](TSharedPtr<FJsonObject> Edited, const FString& Error)
			{
				if (!Edited.IsValid())
				{
					Fail(TEXT("Editor"), Run, Error);
					return;
				}
				// Planted after the Editor, so the Inspector is what has to catch it.
				if (Run->bPlantFakeSkill && Run->Version == 1)
				{
					TArray<TSharedPtr<FJsonValue>> Skills = Edited->GetArrayField(TEXT("skills"));
					Skills.Add(MakeShared<FJsonValueString>(TEXT("Kubernetes")));
					Edited->SetArrayField(TEXT("skills"), Skills);
					FEventLog::Event(TEXT("Pipeline"), Run->JobId, TEXT("test"), TEXT("planted fake skill Kubernetes"));
				}
				Review(Run, Edited.ToSharedRef());
			});
	}

	void Draft(TSharedRef<FRun> Run, TArray<FString> Reasons)
	{
		++Run->Version;
		FEventLog::Event(TEXT("Tailor"), Run->JobId, TEXT("start"), FString::Printf(TEXT("draft %d"), Run->Version));
		FTailorAgent::Run(Run->Profile.ToSharedRef(), Run->Job.ToSharedRef(), Reasons,
			[Run, Reasons](TSharedPtr<FJsonObject> DraftJson, const FString& Error)
			{
				if (!DraftJson.IsValid())
				{
					Fail(TEXT("Tailor"), Run, Error);
					return;
				}
				Edit(Run, DraftJson.ToSharedRef(), Reasons);
			});
	}

	bool Start(TSharedPtr<FJsonObject> Job, bool bPlantFakeSkill, TFunction<void(const FString&)> OnDone)
	{
		if (bRunning)
		{
			UE_LOG(LogAgentOffice, Warning, TEXT("A run is already in progress"));
			return false;
		}
		const TSharedRef<FRun> State = MakeShared<FRun>();
		State->Profile = FEventLog::Load(TEXT("profile.json"));
		State->Job = Job;
		State->bPlantFakeSkill = bPlantFakeSkill;
		State->OnDone = MoveTemp(OnDone);
		if (!State->Profile.IsValid() || !State->Job.IsValid())
		{
			UE_LOG(LogAgentOffice, Error, TEXT("profile.json or the job is missing or not valid JSON in %s"),
				*FEventLog::DataDir());
			return false;
		}
		State->JobId = State->Job->GetStringField(TEXT("id"));
		bRunning = true;
		Draft(State, {});
		return true;
	}

	/** -QuitWhenDone closes the app afterwards, for running without a window. */
	void Done()
	{
		UE_LOG(LogAgentOffice, Display, TEXT("Run finished"));
		if (FParse::Param(FCommandLine::Get(), TEXT("QuitWhenDone")))
		{
			FPlatformMisc::RequestExit(false);
		}
	}

	/** One job at a time, so the log reads in order. */
	void Apply(TSharedRef<TArray<TSharedPtr<FJsonObject>>> Jobs, int32 Index)
	{
		if (Index >= Jobs->Num() || !Start((*Jobs)[Index], false, [Jobs, Index](const FString& Verdict)
			{
				(*Jobs)[Index]->SetStringField(TEXT("status"), Verdict);
				TArray<TSharedPtr<FJsonValue>> Values;
				for (const TSharedPtr<FJsonObject>& Job : *Jobs)
				{
					Values.Add(MakeShared<FJsonValueObject>(Job));
				}
				FEventLog::SaveArray(TEXT("jobs.json"), Values);
				Apply(Jobs, Index + 1);
			}))
		{
			Done();
		}
	}
}

void FPipeline::Run(bool bPlantFakeSkill)
{
	Start(FEventLog::Load(TEXT("job.json")), bPlantFakeSkill, [](const FString&) { Done(); });
}

void FPipeline::Hunt()
{
	if (bRunning)
	{
		UE_LOG(LogAgentOffice, Warning, TEXT("A run is already in progress"));
		return;
	}
	bRunning = true;
	FScoutAgent::Find([](const TArray<TSharedPtr<FJsonObject>>& Jobs)
	{
		bRunning = false;
		Apply(MakeShared<TArray<TSharedPtr<FJsonObject>>>(Jobs), 0);
	});
}

static FAutoConsoleCommand HuntCommand(
	TEXT("AgentOffice.Hunt"),
	TEXT("Scout finds internships, then Tailor and Inspector work through each one."),
	FConsoleCommandDelegate::CreateStatic(&FPipeline::Hunt));

// Type AgentOffice.Run (or AgentOffice.Run plant) in the editor's Cmd box.
static FAutoConsoleCommand RunPipelineCommand(
	TEXT("AgentOffice.Run"),
	TEXT("Run Tailor and Inspector on job.json. Add 'plant' to test a fake skill."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		FPipeline::Run(Args.Contains(TEXT("plant")));
	}));
