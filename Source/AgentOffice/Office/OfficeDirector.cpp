#include "Office/OfficeDirector.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/EventLog.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Office/AgentCharacter.h"
#include "Office/OfficeShapes.h"
#include "Office/SpeechBubble.h"
#include "UnrealClient.h"

namespace
{
	const FVector TailorHome(230, -230, 0);
	const FVector InspectorHome(230, 230, 0);
	const FVector TailorVisit(60, -150, 0);
	const FVector InspectorVisit(60, 150, 0);
	const FVector TraySpot(40, 0, 0);
	const FColor Red(130, 0, 35);
	const FColor Green(0, 80, 35);
	const FColor Orange(120, 45, 0);
}

AOfficeDirector::AOfficeDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AOfficeDirector::BuildRoom()
{
	auto Box = [this](const FVector& At, const FVector& Size, const FLinearColor& Color)
	{
		return AddShape(this, RootComponent, EShape::Cube, At, Size, Color);
	};
	auto Round = [this](EShape Shape, const FVector& At, const FVector& Size, const FLinearColor& Color)
	{
		return AddShape(this, RootComponent, Shape, At, Size, Color);
	};

	// Floor, rug and walls.
	Box(FVector(0, 0, -10), FVector(1100, 1100, 20), Pastel(226, 190, 150));
	Round(EShape::Cylinder, FVector(60, 0, 1), FVector(520, 620, 2), Pastel(255, 200, 210));
	Box(FVector(550, 0, 390), FVector(20, 1100, 800), Pastel(190, 220, 245))->SetCastShadow(false);
	Box(FVector(0, -550, 390), FVector(1100, 20, 800), Pastel(215, 205, 245))->SetCastShadow(false);
	Box(FVector(0, 550, 390), FVector(1100, 20, 800), Pastel(215, 205, 245))->SetCastShadow(false);

	// A window and two plants.
	Box(FVector(538, 0, 230), FVector(6, 300, 170), FLinearColor::White);
	Box(FVector(534, 0, 230), FVector(6, 276, 146), Pastel(160, 215, 255));
	Box(FVector(530, 0, 230), FVector(6, 10, 146), FLinearColor::White);
	for (const float Side : { -1.f, 1.f })
	{
		const FVector Pot(450, Side * 450, 0);
		Round(EShape::Cylinder, Pot + FVector(0, 0, 35), FVector(80, 80, 70), Pastel(230, 140, 110));
		Round(EShape::Sphere, Pot + FVector(0, 0, 110), FVector(110, 110, 100), Pastel(130, 200, 140));
		Round(EShape::Sphere, Pot + FVector(20, -Side * 25, 165), FVector(70), Pastel(160, 220, 160));
	}

	// One desk per agent, with a laptop and a mug.
	for (const FVector& Home : { TailorHome, InspectorHome })
	{
		const FVector Desk = Home + FVector(-85, 0, 0);
		Box(Desk + FVector(0, 0, 70), FVector(80, 170, 10), Pastel(250, 235, 215));
		for (const float Side : { -1.f, 1.f })
		{
			Round(EShape::Cylinder, Desk + FVector(0, Side * 72, 33), FVector(14, 14, 66), Pastel(200, 160, 130));
		}
		Box(Desk + FVector(8, 0, 77), FVector(36, 50, 4), Pastel(180, 180, 200));
		Box(Desk + FVector(-12, 0, 94), FVector(4, 50, 34), Pastel(180, 180, 200));
		Round(EShape::Cylinder, Desk + FVector(0, 58, 85), FVector(18, 18, 20), Pastel(255, 150, 165));
	}

	// Your inbox tray.
	const FVector Tray = TraySpot + FVector(-80, 0, 0);
	Round(EShape::Cylinder, Tray + FVector(0, 0, 30), FVector(30, 30, 60), Pastel(200, 160, 130));
	Box(Tray + FVector(0, 0, 64), FVector(60, 80, 8), Pastel(150, 110, 200));
	TrayFolder = Box(Tray + FVector(0, 0, 72), FVector(44, 60, 8), Pastel(255, 214, 110));
	TrayFolder->SetVisibility(false);
	Stamp = Round(EShape::Cylinder, Tray + FVector(0, 0, 78), FVector(34, 34, 4), Pastel(110, 210, 140));
	Stamp->SetVisibility(false);
	TrayLabel = NewObject<USpeechBubble>(this);
	TrayLabel->SetupAttachment(RootComponent);
	TrayLabel->SetRelativeLocation(Tray + FVector(-40, 0, 28));
	TrayLabel->RegisterComponent();
	TrayLabel->Say(TEXT("Your inbox"));

	// Soft sunlight plus a fill light so shadows stay gentle.
	for (const bool bKey : { true, false })
	{
		UDirectionalLightComponent* Light = NewObject<UDirectionalLightComponent>(this);
		Light->SetupAttachment(RootComponent);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetWorldRotation(bKey ? FRotator(-52, 28, 0) : FRotator(-20, -55, 0));
		Light->SetIntensity(bKey ? 2.4f : 1.1f);
		Light->SetLightColor(bKey ? FLinearColor(1.f, 0.93f, 0.85f) : FLinearColor(0.82f, 0.86f, 1.f));
		Light->SetCastShadows(bKey);
		Light->ForwardShadingPriority = bKey ? 1 : 0;
		Light->RegisterComponent();
	}
}

void AOfficeDirector::BeginPlay()
{
	Super::BeginPlay();
	BuildRoom();

	Tailor = GetWorld()->SpawnActor<AAgentCharacter>(TailorHome, FRotator::ZeroRotator);
	Tailor->Dress(TEXT("Tailor"), Pastel(255, 150, 180), false);
	Inspector = GetWorld()->SpawnActor<AAgentCharacter>(InspectorHome, FRotator::ZeroRotator);
	Inspector->Dress(TEXT("Inspector"), Pastel(140, 180, 255), true);
	Tailor->Say(TEXT("z z z"));
	Inspector->Say(TEXT("z z z"));

	// Only new events are acted out; press R for the last run.
	Poll();
	Queue.Reset();

	// For automated checks: -OfficeReplay -OfficeShots=2,10 saves screenshots and quits.
	if (FParse::Param(FCommandLine::Get(), TEXT("OfficeReplay")))
	{
		Replay();
	}
	FString Times;
	if (FParse::Value(FCommandLine::Get(), TEXT("OfficeShots="), Times, false))
	{
		TArray<FString> Parts;
		Times.ParseIntoArray(Parts, TEXT(","));
		for (const FString& Part : Parts)
		{
			ShotTimes.Add(FCString::Atof(*Part));
		}
	}
}

void AOfficeDirector::Poll()
{
	const TArray<TSharedPtr<FJsonValue>> Records = FEventLog::LoadArray(TEXT("events.json"));
	for (; Seen < Records.Num(); ++Seen)
	{
		const TSharedPtr<FJsonObject> Record = Records[Seen]->AsObject();
		Queue.Add({ Record->GetStringField(TEXT("agent")), Record->GetStringField(TEXT("action")),
			Record->GetStringField(TEXT("message")) });
	}
}

void AOfficeDirector::Replay()
{
	const TArray<TSharedPtr<FJsonValue>> Records = FEventLog::LoadArray(TEXT("events.json"));
	int32 Start = Records.Num();
	while (Start > 0)
	{
		const TSharedPtr<FJsonObject> Record = Records[--Start]->AsObject();
		if (Record->GetStringField(TEXT("action")) == TEXT("start") && Record->GetStringField(TEXT("message")) == TEXT("draft 1"))
		{
			break;
		}
	}
	Queue.Reset();
	Steps.Reset();
	Wait = 0.f;
	Seen = Start;
	bStamped = false;
	StampPop = 0.f;
	Stamp->SetVisibility(false);
	TrayFolder->SetVisibility(false);
	TrayLabel->Say(TEXT("Your inbox"));
	for (AAgentCharacter* Agent : { Tailor.Get(), Inspector.Get() })
	{
		Agent->SetCarrying(false);
		Agent->SetMood(EAgentMood::Idle);
		Agent->Say(TEXT(""));
	}
	Tailor->WalkTo(TailorHome);
	Inspector->WalkTo(InspectorHome);
	Poll();
}

void AOfficeDirector::Then(float Delay, TFunction<void()> Step)
{
	Steps.Emplace(Delay, MoveTemp(Step));
}

void AOfficeDirector::Act(const FOfficeEvent& Event)
{
	AAgentCharacter* Agent = Event.Agent == TEXT("Inspector") ? Inspector.Get() : Tailor.Get();

	if (Event.Agent == TEXT("Tailor") && Event.Action == TEXT("start"))
	{
		Then(0.f, [this, Event]()
		{
			Tailor->SetMood(EAgentMood::Typing);
			Tailor->Say(TEXT("Writing ") + Event.Message);
			Inspector->Say(TEXT(""));
		});
		Then(3.f, []() {});
	}
	else if (Event.Agent == TEXT("Tailor") && Event.Action == TEXT("tokens"))
	{
		Then(0.f, [this]()
		{
			Tailor->SetMood(EAgentMood::Idle);
			Tailor->Say(TEXT("Done!"), Green);
			Tailor->SetCarrying(true);
			Tailor->WalkTo(InspectorVisit);
		});
		Then(0.8f, [this]()
		{
			Tailor->SetCarrying(false);
			Inspector->SetCarrying(true);
			Tailor->Say(TEXT(""));
			Tailor->WalkTo(TailorHome);
		});
		Then(0.f, [this]() { Inspector->SetCarrying(false); });
	}
	else if (Event.Action == TEXT("test"))
	{
		Then(0.f, [this]() { Tailor->Say(TEXT("(test) slipping in a fake skill..."), Orange); });
		Then(3.f, []() {});
	}
	else if (Event.Agent == TEXT("Inspector") && Event.Action == TEXT("start"))
	{
		Then(0.f, [this]()
		{
			Inspector->SetMood(EAgentMood::Inspecting);
			Inspector->Say(TEXT("Let me look..."));
		});
		Then(2.5f, []() {});
	}
	else if (Event.Action == TEXT("send_back"))
	{
		Then(0.f, [this]()
		{
			Inspector->SetMood(EAgentMood::Inspecting);
			Inspector->Say(TEXT("Hmm..."));
			Inspector->WalkTo(TailorVisit);
		});
		Then(0.3f, [this, Event]() { Inspector->Say(Event.Message, Red); });
		Then(5.f, [this]()
		{
			Inspector->Say(TEXT(""));
			Inspector->SetMood(EAgentMood::Idle);
			Inspector->WalkTo(InspectorHome);
		});
	}
	else if (Event.Action == TEXT("pass") || Event.Action == TEXT("flagged"))
	{
		const bool bPass = Event.Action == TEXT("pass");
		Then(0.f, [this]()
		{
			Inspector->SetMood(EAgentMood::Idle);
			Inspector->Say(TEXT(""));
			Inspector->SetCarrying(true);
			Inspector->WalkTo(TraySpot);
		});
		Then(0.4f, [this, Event, bPass]()
		{
			Inspector->SetCarrying(false);
			TrayFolder->SetVisibility(true);
			bStamped = bPass;
			Stamp->SetVisibility(bPass);
			TrayLabel->Say(bPass ? TEXT("PASS! Ready for you") : TEXT("Needs your look"), bPass ? Green : Orange);
			Inspector->SetMood(bPass ? EAgentMood::Happy : EAgentMood::Idle);
			Inspector->Say(Event.Message, bPass ? Green : Orange);
		});
		Then(6.f, [this]()
		{
			Inspector->Say(TEXT(""));
			Inspector->SetMood(EAgentMood::Idle);
			Inspector->WalkTo(InspectorHome);
		});
	}
	else if (Event.Action == TEXT("error"))
	{
		Then(0.f, [Agent, Event]()
		{
			Agent->SetMood(EAgentMood::Idle);
			Agent->Say(TEXT("Oh no! ") + Event.Message, Red);
		});
		Then(5.f, []() {});
	}
}

void AOfficeDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PollTime += DeltaSeconds;
	if (PollTime > 0.5f)
	{
		PollTime = 0.f;
		Poll();
	}

	if (!Tailor->IsWalking() && !Inspector->IsWalking())
	{
		if (Steps.Num() > 0)
		{
			Wait += DeltaSeconds;
			if (Wait >= Steps[0].Key)
			{
				const TFunction<void()> Step = Steps[0].Value;
				Steps.RemoveAt(0);
				Wait = 0.f;
				Step();
			}
		}
		else if (Queue.Num() > 0)
		{
			const FOfficeEvent Event = Queue[0];
			Queue.RemoveAt(0);
			Act(Event);
		}
	}

	// The stamp drops in with a little bounce.
	StampPop = FMath::FInterpTo(StampPop, bStamped ? 1.f : 0.f, DeltaSeconds, 8.f);
	const float Size = StampPop + FMath::Sin(StampPop * PI) * 0.6f;
	Stamp->SetRelativeScale3D(FVector(0.34f * Size, 0.34f * Size, 0.04f));

	Age += DeltaSeconds;
	if (ShotTimes.Num() > 0 && Age >= ShotTimes[0])
	{
		FString Dir;
		FParse::Value(FCommandLine::Get(), TEXT("OfficeShotDir="), Dir);
		FScreenshotRequest::RequestScreenshot(
			FPaths::Combine(Dir, FString::Printf(TEXT("office_%d.png"), FMath::RoundToInt(ShotTimes[0]))), false, false);
		ShotTimes.RemoveAt(0);
		if (ShotTimes.Num() == 0)
		{
			FTimerHandle Quit;
			GetWorldTimerManager().SetTimer(Quit, []() { FPlatformMisc::RequestExit(false); }, 1.5f, false);
		}
	}
}
