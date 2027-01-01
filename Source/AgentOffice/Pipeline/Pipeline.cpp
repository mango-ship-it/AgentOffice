#include "Pipeline/Pipeline.h"

#include "AgentOffice.h"
#include "Agents/InspectorAgent.h"
#include "Agents/TailorAgent.h"
#include "Data/EventLog.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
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
	};

	void Draft(TSharedRef<FRun> Run, TArray<FString> Reasons);

	void Fail(const FString& Agent, TSharedRef<FRun> Run, const FString& Error)
	{
		FEventLog::Event(Agent, Run->JobId, TEXT("error"), Error);
		bRunning = false;
	}

	void Decide(TSharedRef<FRun> Run, const FString& Resume, const FInspection& Found)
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
		Record->SetArrayField(TEXT("answers"), {});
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
		FFileHelper::SaveStringToFile(Resume, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		FEventLog::Event(TEXT("Pipeline"), Run->JobId, TEXT("done"), TEXT("Resume saved to ") + Path);
		bRunning = false;
	}

	void Draft(TSharedRef<FRun> Run, TArray<FString> Reasons)
	{
		++Run->Version;
		FEventLog::Event(TEXT("Tailor"), Run->JobId, TEXT("start"), FString::Printf(TEXT("draft %d"), Run->Version));
		FTailorAgent::Run(Run->Profile.ToSharedRef(), Run->Job.ToSharedRef(), Reasons,
			[Run](TSharedPtr<FJsonObject> DraftJson, const FString& Error)
			{
				if (!DraftJson.IsValid())
				{
					Fail(TEXT("Tailor"), Run, Error);
					return;
				}
				if (Run->bPlantFakeSkill && Run->Version == 1)
				{
					TArray<TSharedPtr<FJsonValue>> Skills = DraftJson->GetArrayField(TEXT("skills"));
					Skills.Add(MakeShared<FJsonValueString>(TEXT("Kubernetes")));
					DraftJson->SetArrayField(TEXT("skills"), Skills);
					FEventLog::Event(TEXT("Pipeline"), Run->JobId, TEXT("test"), TEXT("planted fake skill Kubernetes"));
				}

				const TSharedRef<FJsonObject> Profile = Run->Profile.ToSharedRef();
				const TSharedRef<FJsonObject> Job = Run->Job.ToSharedRef();
				FEventLog::Event(TEXT("Inspector"), Run->JobId, TEXT("start"), TEXT("reviewing"));
				const FString Resume = FTailorAgent::Render(Profile, DraftJson.ToSharedRef());
				const FInspection FromCode = FInspectorAgent::CheckWithCode(Profile, Job, DraftJson.ToSharedRef());

				// Don't pay for a judgment call on a draft that is going back anyway.
				if (FromCode.Fixes.Num() > 0)
				{
					Decide(Run, Resume, FromCode);
					return;
				}
				FInspectorAgent::Judge(Profile, Job, Resume,
					[Run, Resume, FromCode](const FInspection& FromModel, const FString& JudgeError)
					{
						if (!JudgeError.IsEmpty())
						{
							Fail(TEXT("Inspector"), Run, JudgeError);
							return;
						}
						FInspection All = FromModel;
						All.Blockers.Append(FromCode.Blockers);
						Decide(Run, Resume, All);
					});
			});
	}
}

void FPipeline::Run(bool bPlantFakeSkill)
{
	if (bRunning)
	{
		UE_LOG(LogAgentOffice, Warning, TEXT("A run is already in progress"));
		return;
	}
	const TSharedRef<FRun> State = MakeShared<FRun>();
	State->Profile = FEventLog::Load(TEXT("profile.json"));
	State->Job = FEventLog::Load(TEXT("job.json"));
	State->bPlantFakeSkill = bPlantFakeSkill;
	if (!State->Profile.IsValid() || !State->Job.IsValid())
	{
		UE_LOG(LogAgentOffice, Error, TEXT("profile.json or job.json is missing or not valid JSON in %s"),
			*FEventLog::DataDir());
		return;
	}
	State->JobId = State->Job->GetStringField(TEXT("id"));
	bRunning = true;
	Draft(State, {});
}

// Type AgentOffice.Run (or AgentOffice.Run plant) in the editor's Cmd box.
static FAutoConsoleCommand RunPipelineCommand(
	TEXT("AgentOffice.Run"),
	TEXT("Run Tailor and Inspector on job.json. Add 'plant' to test a fake skill."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		FPipeline::Run(Args.Contains(TEXT("plant")));
	}));
