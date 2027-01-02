#include "Office/OfficeDirector.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/EventLog.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Office/AgentCharacter.h"
#include "Office/OfficeLayout.h"
#include "Office/OfficeShapes.h"
#include "Office/SpeechBubble.h"
#include "Pipeline/Filler.h"
#include "Pipeline/Pipeline.h"
#include "UnrealClient.h"

namespace
{
	const TCHAR* Names[] = { TEXT("Scout"), TEXT("Tailor"), TEXT("Editor"), TEXT("Inspector") };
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

	// Floor, walls and ceiling. The Inspector's office is a separate slab across the hall.
	using namespace OfficeLayout;
	auto Slab = [&](float FromX, float ToX, float HalfY)
	{
		const float MidX = (FromX + ToX) / 2;
		Box(FVector(MidX, 0, -10), FVector(ToX - FromX, HalfY * 2, 20), Pastel(226, 190, 150));
		UStaticMeshComponent* Top = Box(FVector(MidX, 0, WallHeight + 5), FVector(ToX - FromX, HalfY * 2, 10), Pastel(250, 245, 250));
		Top->SetCastShadow(false);
		Ceiling.Add(Top);
	};
	Slab(HallFront - 10, BackWall + 20, SideWall + 20);
	Slab(InspectorBack - 20, HallFront - 10, RoomWidth / 2 + 10);
	for (const FBox& Wall : Walls())
	{
		const bool bInner = FMath::Abs(Wall.GetCenter().Y) < SideWall && Wall.Max.X < BackWall && Wall.Min.X > InspectorBack;
		Box(Wall.GetCenter(), Wall.GetSize(), bInner ? Pastel(245, 232, 225) : Pastel(215, 205, 245))->SetCastShadow(false);
	}

	// Each office: rug, window, plant, desk with a laptop and a mug, and a sign over the door.
	const FLinearColor Rugs[] = { Pastel(240, 205, 160), Pastel(255, 200, 215), Pastel(180, 225, 215), Pastel(195, 200, 230) };
	for (int32 Room = 0; Room < RoomCount; ++Room)
	{
		const float Y = RoomY(Room);
		const float Out = Away(Room);
		const float Back = Room == OfficeLayout::Inspector ? InspectorBack : BackWall;
		const FVector Table = Desk(Room);
		Round(EShape::Cylinder, FVector(Table.X - Out * 35, Y, 1), FVector(420, 500, 2), Rugs[Room]);
		Box(FVector(Back - Out * 3, Y, 230), FVector(6, 260, 160), FLinearColor::White);
		Box(FVector(Back - Out * 7, Y, 230), FVector(6, 236, 136), Pastel(160, 215, 255));
		Box(FVector(Back - Out * 11, Y, 230), FVector(6, 10, 136), FLinearColor::White);

		const FVector Pot(Back - Out * 90, Y + 250, 0);
		Round(EShape::Cylinder, Pot + FVector(0, 0, 30), FVector(65, 65, 60), Pastel(230, 140, 110));
		Round(EShape::Sphere, Pot + FVector(0, 0, 90), FVector(90, 90, 80), Pastel(130, 200, 140));
		Round(EShape::Sphere, Pot + FVector(15, -18, 135), FVector(55), Pastel(160, 220, 160));

		Box(Table + FVector(0, 0, 70), FVector(80, 170, 10), Pastel(250, 235, 215));
		for (const float Side : { -1.f, 1.f })
		{
			Round(EShape::Cylinder, Table + FVector(0, Side * 72, 33), FVector(14, 14, 66), Pastel(200, 160, 130));
		}
		Box(Table + FVector(Out * 8, 0, 77), FVector(36, 50, 4), Pastel(180, 180, 200));
		Box(Table + FVector(-Out * 12, 0, 94), FVector(4, 50, 34), Pastel(180, 180, 200));
		Round(EShape::Cylinder, Table + FVector(0, 58, 85), FVector(18, 18, 20), Pastel(255, 150, 165));

		// A sign fixed flat on the wall above the door, facing the hall.
		const float DoorX = Room == OfficeLayout::Inspector ? HallFront : 0.f;
		USpeechBubble* Sign = NewObject<USpeechBubble>(this);
		Sign->SetupAttachment(RootComponent);
		Sign->SetRelativeLocation(FVector(DoorX - Out * 14, Y, 345));
		Sign->SetRelativeRotation(FRotator(0, Out > 0 ? 180 : 0, 0));
		Sign->bFixed = true;
		Sign->RegisterComponent();
		Sign->Say(FString::Printf(TEXT("%s's office"), Names[Room]));
	}

	// Your inbox tray.
	const FVector TrayAt = OfficeLayout::Tray;
	TrayParts.Add(Round(EShape::Cylinder, Tray + FVector(0, 0, 30), FVector(30, 30, 60), Pastel(200, 160, 130)));
	TrayParts.Add(Box(TrayAt + FVector(0, 0, 64), FVector(60, 80, 8), Pastel(150, 110, 200)));
	TrayFolder = Box(TrayAt + FVector(0, 0, 72), FVector(44, 60, 8), Pastel(255, 214, 110));
	TrayFolder->SetVisibility(false);
	Stamp = Round(EShape::Cylinder, Tray + FVector(0, 0, 78), FVector(34, 34, 4), Pastel(110, 210, 140));
	Stamp->SetVisibility(false);
	TrayLabel = NewObject<USpeechBubble>(this);
	TrayLabel->SetupAttachment(RootComponent);
	TrayLabel->SetRelativeLocation(TrayAt + FVector(150, 200, 5));
	TrayLabel->SetRelativeRotation(FRotator(90, 180, 0));
	TrayLabel->bFixed = true;
	TrayLabel->TextScale = 1.5f;
	TrayLabel->RegisterComponent();
	TrayLabel->Say(TEXT("Your inbox"));

	// Your bulletin board: a cork board on two legs with pinned notes.
	{
		const FVector At = OfficeLayout::Board;
		auto Pin = [&](const FVector& Offset, const FVector& Size, const FLinearColor& Color)
		{
			BoardParts.Add(Box(At + Offset, Size, Color));
		};
		Pin(FVector(0, 0, 165), FVector(260, 14, 160), Pastel(150, 100, 70));
		Pin(FVector(0, 6, 165), FVector(240, 6, 140), Pastel(215, 165, 110));
		for (const float Side : { -1.f, 1.f })
		{
			Pin(FVector(Side * 105, 0, 45), FVector(12, 12, 90), Pastel(150, 100, 70));
		}
		const FLinearColor Notes[] = { Pastel(255, 245, 150), Pastel(255, 190, 210), Pastel(185, 230, 255), Pastel(245, 245, 245) };
		const FVector2D Spots[] = { { -75, 190 }, { 5, 150 }, { 75, 195 }, { -50, 135 } };
		for (int32 i = 0; i < 4; ++i)
		{
			Pin(FVector(Spots[i].X, 11, Spots[i].Y), FVector(55, 3, 45), Notes[i]);
			Pin(FVector(Spots[i].X, 14, Spots[i].Y + 17), FVector(8, 5, 8), Pastel(230, 80, 90));
		}
		USpeechBubble* Label = NewObject<USpeechBubble>(this);
		Label->SetupAttachment(RootComponent);
		Label->SetRelativeLocation(At + FVector(0, 12, 280));
		Label->SetRelativeRotation(FRotator(0, 90, 0));
		Label->bFixed = true;
		Label->RegisterComponent();
		Label->Say(TEXT("Your board"));
	}
	Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Office/M_Glow.M_Glow"));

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

	for (int32 Room = 0; Room < OfficeLayout::RoomCount; ++Room)
	{
		AAgentCharacter* Agent = GetWorld()->SpawnActor<AAgentCharacter>(OfficeLayout::Home(Room), FRotator::ZeroRotator);
		// Room order and look order match.
		Agent->Dress(static_cast<EAgentLook>(Room));
		Agents.Add(Agent);
	}
	Tailor = Agents[OfficeLayout::Tailor];
	Inspector = Agents[OfficeLayout::Inspector];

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
	int32 FirstRun = INDEX_NONE;
	while (Start > 0)
	{
		const TSharedPtr<FJsonObject> Record = Records[--Start]->AsObject();
		if (Record->GetStringField(TEXT("action")) == TEXT("start") && Record->GetStringField(TEXT("agent")) == TEXT("Scout"))
		{
			break;
		}
		if (FirstRun == INDEX_NONE && Record->GetStringField(TEXT("action")) == TEXT("start")
			&& Record->GetStringField(TEXT("message")) == TEXT("draft 1"))
		{
			FirstRun = Start;
		}
	}
	// No hunt in the log: just the latest run.
	if (Start == 0 && FirstRun != INDEX_NONE && Records[0]->AsObject()->GetStringField(TEXT("agent")) != TEXT("Scout"))
	{
		Start = FirstRun;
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
	bReviewing = false;
	RoundsRoom = 0;
	RoundsWait = 0.f;
	for (int32 Room = 0; Room < Agents.Num(); ++Room)
	{
		Agents[Room]->SetCarrying(false);
		Agents[Room]->SetMood(EAgentMood::Idle);
		Agents[Room]->Say(TEXT(""));
		if (Room != OfficeLayout::Inspector)
		{
			Agents[Room]->WalkTo(OfficeLayout::Home(Room));
		}
	}
	Poll();
}

void AOfficeDirector::Then(float Delay, TFunction<void()> Step)
{
	Steps.Emplace(Delay, MoveTemp(Step));
}

void AOfficeDirector::Act(const FOfficeEvent& Event)
{
	AAgentCharacter* Agent = Event.Agent == TEXT("Inspector") ? Inspector.Get()
		: Event.Agent == TEXT("Scout") ? Agents[OfficeLayout::Scout].Get()
		: Event.Agent == TEXT("Editor") ? Agents[OfficeLayout::Editor].Get() : Tailor.Get();

	AAgentCharacter* Scout = Agents[OfficeLayout::Scout];
	if (Event.Agent == TEXT("Scout") && Event.Action == TEXT("start"))
	{
		Then(0.f, [Scout, Event]()
		{
			Scout->SetMood(EAgentMood::Typing);
			Scout->Say(TEXT("Searching: ") + Event.Message);
		});
		Then(3.f, []() {});
	}
	else if (Event.Agent == TEXT("Scout") && Event.Action == TEXT("found"))
	{
		Then(0.f, [Scout, Event]() { Scout->Say(Event.Message, Green); });
		Then(3.f, []() {});
	}
	else if (Event.Agent == TEXT("Scout") && Event.Action == TEXT("finished"))
	{
		Then(0.f, [Scout]()
		{
			Scout->SetMood(EAgentMood::Idle);
			Scout->Say(TEXT(""));
			Scout->SetCarrying(true);
			Scout->WalkTo(OfficeLayout::Visit(OfficeLayout::Tailor));
		});
		Then(0.8f, [Scout]()
		{
			Scout->SetCarrying(false);
			Scout->WalkTo(OfficeLayout::Home(OfficeLayout::Scout));
		});
	}
	else if (Event.Agent == TEXT("Tailor") && Event.Action == TEXT("start"))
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
			Tailor->WalkTo(OfficeLayout::Visit(OfficeLayout::Editor));
		});
		Then(0.8f, [this]()
		{
			Tailor->SetCarrying(false);
			Agents[OfficeLayout::Editor]->SetCarrying(true);
			Tailor->Say(TEXT(""));
			Tailor->WalkTo(OfficeLayout::Home(OfficeLayout::Tailor));
		});
		Then(0.f, [this]() { Agents[OfficeLayout::Editor]->SetCarrying(false); });
	}
	else if (Event.Agent == TEXT("Editor") && Event.Action == TEXT("start"))
	{
		AAgentCharacter* Editor = Agents[OfficeLayout::Editor];
		Then(0.f, [Editor]()
		{
			Editor->SetMood(EAgentMood::Typing);
			Editor->Say(TEXT("Polishing..."));
		});
		Then(3.f, []() {});
	}
	else if (Event.Agent == TEXT("Editor") && Event.Action == TEXT("tokens"))
	{
		AAgentCharacter* Editor = Agents[OfficeLayout::Editor];
		Then(0.f, [this, Editor]()
		{
			Editor->SetMood(EAgentMood::Idle);
			Editor->Say(TEXT("Polished!"), Green);
			Editor->SetCarrying(true);
			Editor->WalkTo(OfficeLayout::Visit(OfficeLayout::Inspector));
			StartReview();
		});
		Then(0.8f, [this, Editor]()
		{
			Editor->SetCarrying(false);
			Inspector->SetCarrying(true);
			Editor->Say(TEXT(""));
			Editor->WalkTo(OfficeLayout::Home(OfficeLayout::Editor));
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
		Then(0.f, [this]() { StartReview(); });
		Then(0.f, [this]()
		{
			Inspector->SetMood(EAgentMood::Inspecting);
			Inspector->Say(TEXT("Let me look..."));
		});
		Then(2.5f, []() {});
	}
	else if (Event.Action == TEXT("fill"))
	{
		Then(0.f, [this]() { StartReview(); });
		Then(0.f, [this]()
		{
			Inspector->SetMood(EAgentMood::Typing);
			Inspector->Say(TEXT("Filling in the form..."));
		});
	}
	else if (Event.Action == TEXT("filled"))
	{
		Then(0.f, [this]()
		{
			Inspector->SetMood(EAgentMood::Happy);
			Inspector->Say(TEXT("Filled. You press Submit."), Green);
		});
		Then(4.f, [this]() { EndReview(); });
	}
	else if (Event.Action == TEXT("send_back"))
	{
		Then(0.f, [this]()
		{
			bReviewing = true;
			Inspector->SetMood(EAgentMood::Inspecting);
			Inspector->Say(TEXT("Hmm..."));
			Tailor->Say(TEXT(""));
			Inspector->WalkTo(OfficeLayout::Visit(OfficeLayout::Tailor));
		});
		Then(0.3f, [this, Event]() { Inspector->Say(Event.Message, Red); });
		Then(5.f, [this]()
		{
			EndReview();
		});
	}
	else if (Event.Action == TEXT("pass") || Event.Action == TEXT("flagged"))
	{
		const bool bPass = Event.Action == TEXT("pass");
		Then(0.f, [this]()
		{
			bReviewing = true;
			Inspector->SetMood(EAgentMood::Idle);
			Inspector->Say(TEXT(""));
			Inspector->SetCarrying(true);
			Inspector->WalkTo(OfficeLayout::TrayStand);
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
			EndReview();
		});
	}
	else if (Event.Action == TEXT("error"))
	{
		Then(0.f, [this, Agent, Event]()
		{
			EndReview();
			Agent->SetMood(EAgentMood::Idle);
			Agent->Say(TEXT("Oh no! ") + Event.Message, Red);
		});
		Then(5.f, []() {});
	}
}

void AOfficeDirector::DoRounds(float DeltaSeconds)
{
	if (Inspector->IsWalking())
	{
		RoundsWait = 0.f;
		return;
	}
	// A short look, then on to the next office.
	RoundsWait += DeltaSeconds;
	if (RoundsWait < 1.5f)
	{
		return;
	}
	RoundsWait = 0.f;
	Inspector->SetMood(EAgentMood::Inspecting);
	Inspector->WalkTo(OfficeLayout::Visit(RoundsRoom));
	RoundsRoom = (RoundsRoom + 1) % OfficeLayout::Inspector;
}

void AOfficeDirector::StartReview()
{
	bReviewing = true;
	Inspector->SetMood(EAgentMood::Idle);
	Inspector->Say(TEXT(""));
	Inspector->WalkTo(OfficeLayout::Home(OfficeLayout::Inspector));
}

void AOfficeDirector::EndReview()
{
	bReviewing = false;
	Inspector->SetMood(EAgentMood::Inspecting);
	Inspector->Say(TEXT(""));
}

void AOfficeDirector::ShowCeiling(bool bShow)
{
	for (UStaticMeshComponent* Top : Ceiling)
	{
		Top->SetVisibility(bShow);
	}
}

int32 AOfficeDirector::Nearby(const FVector& Eye, const FVector& Forward) const
{
	constexpr float Reach = 320.f;
	int32 Best = INDEX_NONE;
	float BestScore = 0.f;
	const FVector Ahead = Forward.GetSafeNormal2D();
	for (int32 Thing = 0; Thing <= InboxThing; ++Thing)
	{
		const FVector At = Thing == BoardThing ? OfficeLayout::Board
			: Thing == InboxThing ? OfficeLayout::Tray : Agents[Thing]->GetActorLocation();
		const FVector To = (At - Eye) * FVector(1, 1, 0);
		const float Distance = To.Size();
		const float Facing = FVector::DotProduct(Ahead, To.GetSafeNormal());
		// Closer than the reach, roughly in front, and not behind a wall.
		bool bClear = Distance < Reach && (Facing > 0.5f || Distance < 90.f);
		for (float Step = 30.f; bClear && Step < Distance - 60.f; Step += 20.f)
		{
			bClear = !OfficeLayout::HitsWall(FVector(Eye.X, Eye.Y, 100.f) + To.GetSafeNormal() * Step, 5.f);
		}
		const float Score = bClear ? Facing + (Reach - Distance) / Reach : 0.f;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Thing;
		}
	}
	return Best;
}

int32 AOfficeDirector::Hovered(const FVector& Eye, const FVector& Direction) const
{
	const FVector End = Eye + Direction * 20000.f;
	auto Hits = [&](const FVector& Centre, const FVector& Half)
	{
		return FMath::LineBoxIntersection(FBox(Centre - Half, Centre + Half), Eye, End, End - Eye);
	};
	if (Hits(OfficeLayout::Board + FVector(0, 0, 150), FVector(140, 40, 110)))
	{
		return BoardThing;
	}
	if (Hits(OfficeLayout::Tray + FVector(0, 0, 50), FVector(50, 60, 50)))
	{
		return InboxThing;
	}
	return AgentAt(Eye, Direction);
}

void AOfficeDirector::Highlight(int32 Thing)
{
	if (Thing == Glowing)
	{
		return;
	}
	auto Paint = [this](int32 Which, UMaterialInterface* Material)
	{
		if (Agents.IsValidIndex(Which))
		{
			Agents[Which]->SetGlow(Material);
		}
		else if (Which == BoardThing || Which == InboxThing)
		{
			for (UStaticMeshComponent* Part : Which == BoardThing ? BoardParts : TrayParts)
			{
				Part->SetOverlayMaterial(Material);
			}
		}
	};
	Paint(Glowing, nullptr);
	Paint(Thing, Glow);
	Glowing = Thing;
}

FVector AOfficeDirector::PromptSpot(int32 Thing) const
{
	return Thing == BoardThing ? OfficeLayout::Board + FVector(0, 0, 120)
		: Thing == InboxThing ? OfficeLayout::Tray + FVector(0, 0, 130)
		: Agents[Thing]->GetActorLocation() + FVector(0, 0, 45);
}

FString AOfficeDirector::PromptText(int32 Thing) const
{
	return Thing == BoardThing ? FString(TEXT("Your board")) : Thing == InboxThing ? FString(TEXT("Your inbox"))
		: FString(Names[Thing]);
}

int32 AOfficeDirector::AgentAt(const FVector& Eye, const FVector& Direction) const
{
	TArray<FVector> Bodies;
	for (const AAgentCharacter* Agent : Agents)
	{
		Bodies.Add(Agent->GetActorLocation());
	}
	return OfficeLayout::Pick(Eye, Direction, Bodies);
}

FPanelContent AOfficeDirector::Report(int32 Index) const
{
	if (Index == InboxThing)
	{
		return FPanelContent::ForInbox(FEventLog::LoadArray(TEXT("drafts.json")), FEventLog::LoadArray(TEXT("jobs.json")));
	}
	const AAgentCharacter* Agent = Agents[Index];
	FString Task = TEXT("Napping");
	if (Index == OfficeLayout::Inspector)
	{
		Task = bReviewing ? TEXT("Reviewing") : TEXT("On patrol");
	}
	else if (Agent->GetMood() == EAgentMood::Typing)
	{
		Task = Index == OfficeLayout::Scout ? TEXT("Searching job boards")
			: Index == OfficeLayout::Editor ? TEXT("Polishing") : TEXT("Writing a draft");
	}
	else if (Agent->IsWalking())
	{
		Task = TEXT("On the move");
	}
	return FPanelContent::ForAgent(Names[Index], Task, FEventLog::LoadArray(TEXT("events.json")),
		FEventLog::LoadArray(TEXT("drafts.json")), FEventLog::LoadArray(TEXT("jobs.json")));
}

void AOfficeDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PollTime += DeltaSeconds;
	if (PollTime > 0.5f)
	{
		PollTime = 0.f;
		Poll();
		FFiller::Poll();
		// Automated screenshot runs never spend money.
		if (ShotTimes.Num() == 0)
		{
			FPipeline::KeepStocked();
		}
	}

	if (!bReviewing)
	{
		DoRounds(DeltaSeconds);
	}
	// A patrolling Inspector does not hold up the next event.
	bool bBusy = false;
	for (const AAgentCharacter* Agent : Agents)
	{
		bBusy |= Agent->IsWalking() && !(!bReviewing && Agent == Inspector);
	}
	if (!bBusy)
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
			FPaths::Combine(Dir, FString::Printf(TEXT("office_%d.png"), FMath::RoundToInt(ShotTimes[0]))), true, false);
		ShotTimes.RemoveAt(0);
		if (ShotTimes.Num() == 0)
		{
			FTimerHandle Quit;
			GetWorldTimerManager().SetTimer(Quit, []() { FPlatformMisc::RequestExit(false); }, 1.5f, false);
		}
	}
}
