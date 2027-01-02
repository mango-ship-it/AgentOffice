#include "Office/GhostPawn.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/CameraComponent.h"
#include "Data/Jobs.h"
#include "Data/Settings.h"
#include "HAL/PlatformProcess.h"
#include "Pipeline/Filler.h"
#include "UI/BoardWidget.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Office/OfficeDirector.h"
#include "Office/OfficeLayout.h"
#include "UI/TaskPanel.h"

AGhostPawn::AGhostPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	Camera->SetFieldOfView(75.f);
	// Fixed exposure keeps the pastel colours steady as you fly.
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.bOverride_AutoExposureMethod = true;
	Post.AutoExposureMethod = AEM_Manual;
	Post.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Post.AutoExposureApplyPhysicalCameraExposure = false;
	Post.bOverride_AutoExposureBias = true;
	Post.AutoExposureBias = -0.35f;
	Post.bOverride_MotionBlurAmount = true;
	Post.MotionBlurAmount = 0.f;
}

void AGhostPawn::BeginPlay()
{
	Super::BeginPlay();
	// -OfficeCam=x,y,z,pitch,yaw and -OfficeOverhead set the view for automated screenshots.
	FString Cam;
	TArray<FString> Values;
	if (FParse::Value(FCommandLine::Get(), TEXT("OfficeCam="), Cam, false) && Cam.ParseIntoArray(Values, TEXT(",")) == 5)
	{
		Roam = FVector(FCString::Atof(*Values[0]), FCString::Atof(*Values[1]), FCString::Atof(*Values[2]));
		Look = Smoothed = FRotator(FCString::Atof(*Values[3]), FCString::Atof(*Values[4]), 0.f);
	}
	bOverhead = FParse::Param(FCommandLine::Get(), TEXT("OfficeOverhead"));
	Blend = bOverhead ? 1.f : 0.f;
	SetActorLocationAndRotation(Roam, Look);
	// -OfficePanel=N opens a panel for automated screenshots.
	FParse::Value(FCommandLine::Get(), TEXT("OfficePanel="), Selected);
}

AOfficeDirector* AGhostPawn::Director() const
{
	TActorIterator<AOfficeDirector> It(GetWorld());
	return It ? *It : nullptr;
}

void AGhostPawn::Interact(APlayerController& Player)
{
	if (Focus == AOfficeDirector::BoardThing)
	{
		OpenBoard(Player);
		return;
	}
	// E again, or E at nothing, closes the panel.
	Selected = Focus == Selected ? INDEX_NONE : Focus;
	PanelTime = 0.f;
}

void AGhostPawn::OpenBoard(APlayerController& Player)
{
	if (!Board)
	{
		Board = CreateWidget<UBoardWidget>(&Player);
		TWeakObjectPtr<AGhostPawn> Self(this);
		Board->OnClose = [Self]()
		{
			if (Self.IsValid())
			{
				Self->bBoardOpen = false;
				Self->Board->RemoveFromParent();
			}
		};
	}
	bBoardOpen = true;
	Selected = INDEX_NONE;
	Velocity = FVector::ZeroVector;
	Board->AddToViewport(1);
	Board->Open();
}

void AGhostPawn::Act(const FString& Action)
{
	FString Verb = Action, Value;
	Action.Split(TEXT(":"), &Verb, &Value);
	if (Verb == TEXT("close"))
	{
		Selected = INDEX_NONE;
	}
	else if (Verb == TEXT("url") && Value.StartsWith(TEXT("https://")))
	{
		FPlatformProcess::LaunchURL(*Value, nullptr, nullptr);
	}
	else if (Verb == TEXT("open"))
	{
		FPlatformProcess::LaunchFileInDefaultExternalApplication(*Value);
	}
	else if (Verb == TEXT("fill"))
	{
		const FString Message = FFiller::Start(Value);
		if (const TSharedPtr<FJsonObject> Job = Jobs::Find(Value))
		{
			Job->SetStringField(TEXT("fill_note"), Message);
			Jobs::Put(Job.ToSharedRef());
		}
	}
	else if (Verb == TEXT("done"))
	{
		Jobs::SetStatus(Value, TEXT("submitted"));
	}
	else if (Verb == TEXT("skip"))
	{
		Jobs::SetStatus(Value, TEXT("skipped"));
	}
	PanelTime = 0.f;
}

void AGhostPawn::UpdatePanel(APlayerController& Player, float DeltaSeconds)
{
	if (!Panel)
	{
		Panel = CreateWidget<UTaskPanel>(&Player);
		TWeakObjectPtr<AGhostPawn> Self(this);
		Panel->OnAction = [Self](const FString& Action)
		{
			if (Self.IsValid())
			{
				Self->Act(Action);
			}
		};
		Panel->AddToViewport();
	}
	Panel->SetCrosshair(!bOverhead && Blend == 0.f && Selected == INDEX_NONE && !bBoardOpen);
	if (Selected == INDEX_NONE || !Director())
	{
		Panel->Close();
		return;
	}
	PanelTime -= DeltaSeconds;
	if (PanelTime <= 0.f)
	{
		PanelTime = 0.5f;
		Panel->Show(Director()->Report(Selected));
	}
	const float Wheel = (Player.WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1.f : 0.f)
		- (Player.WasInputKeyJustPressed(EKeys::MouseScrollUp) ? 1.f : 0.f);
	Panel->Scroll(Wheel * 60.f);
}

void AGhostPawn::UpdateFocus(APlayerController& Player)
{
	AOfficeDirector* Office = Director();
	if (!Office || !Panel)
	{
		return;
	}
	Focus = INDEX_NONE;
	if (!bBoardOpen && Blend == 0.f)
	{
		Focus = Office->Nearby(GetActorLocation(), GetActorForwardVector());
	}
	else if (!bBoardOpen && Blend == 1.f)
	{
		FVector Eye, Direction;
		if (Player.DeprojectMousePositionToWorld(Eye, Direction))
		{
			Focus = Office->Hovered(Eye, Direction);
		}
	}
	Office->Highlight(Focus);
	FVector2D At;
	if (Focus != INDEX_NONE && Focus != Selected
		&& UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(&Player, Office->PromptSpot(Focus), At, false))
	{
		Panel->ShowPrompt(Office->PromptText(Focus), At, bOverhead);
	}
	else
	{
		Panel->HidePrompt();
	}
}

void AGhostPawn::UpdatePointer(APlayerController& Player)
{
	// A pointer from above, and whenever there are buttons to press.
	const bool bWanted = bOverhead || bBoardOpen || Selected != INDEX_NONE;
	if (bWanted == bPointer)
	{
		return;
	}
	bPointer = bWanted;
	Player.bShowMouseCursor = bWanted;
	if (bWanted)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Player.SetInputMode(Mode);
	}
	else
	{
		Player.SetInputMode(FInputModeGameOnly());
	}
}

void AGhostPawn::Place(float DeltaSeconds)
{
	Blend = FMath::FInterpConstantTo(Blend, bOverhead ? 1.f : 0.f, DeltaSeconds, 1.2f);
	const float Alpha = FMath::SmoothStep(0.f, 1.f, Blend);
	// High enough to see the whole building, tipped a little so it still looks 3D.
	const FRotator Down(-72.f, 0.f, 0.f);
	const FVector Above = FVector((OfficeLayout::InspectorBack + OfficeLayout::BackWall) / 2, 0.f, 0.f) - Down.Vector() * 2700.f;
	SetActorLocationAndRotation(FMath::Lerp(Roam, Above, Alpha),
		FQuat::Slerp(Smoothed.Quaternion(), Down.Quaternion(), Alpha));
	for (TActorIterator<AOfficeDirector> It(GetWorld()); It; ++It)
	{
		It->ShowCeiling(Blend == 0.f);
	}
}

void AGhostPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* Player = Cast<APlayerController>(GetController());
	if (Player && !bAskedBoard)
	{
		bAskedBoard = true;
		const bool bShot = FCString::Strstr(FCommandLine::Get(), TEXT("OfficeShots=")) != nullptr;
		if (FParse::Param(FCommandLine::Get(), TEXT("OfficeBoard")) || (!bShot && !FSettings::Load().bSetUp))
		{
			OpenBoard(*Player);
		}
	}
	// Automated screenshots keep the camera still, whatever the mouse is doing.
	if (Player)
	{
		UpdatePanel(*Player, DeltaSeconds);
		UpdateFocus(*Player);
	}
	FString Shots;
	if (!Player || FParse::Value(FCommandLine::Get(), TEXT("OfficeShots="), Shots))
	{
		Place(DeltaSeconds);
		return;
	}

	UpdatePointer(*Player);
	// While the board is open the keys are for typing.
	if (bBoardOpen)
	{
		Place(DeltaSeconds);
		return;
	}
	if (Player->WasInputKeyJustPressed(EKeys::V))
	{
		bOverhead = !bOverhead;
		Velocity = FVector::ZeroVector;
		Selected = INDEX_NONE;
	}
	if (Player->WasInputKeyJustPressed(EKeys::E) && (Blend == 0.f || Blend == 1.f))
	{
		Interact(*Player);
	}
	if (Player->WasInputKeyJustPressed(EKeys::R))
	{
		for (TActorIterator<AOfficeDirector> It(GetWorld()); It; ++It)
		{
			It->Replay();
		}
	}

	float MouseX = 0.f, MouseY = 0.f;
	Player->GetInputMouseDelta(MouseX, MouseY);
	if (!bOverhead && Blend == 0.f)
	{
		// The mouse steers only while no panel wants it.
		if (Selected != INDEX_NONE)
		{
			MouseX = MouseY = 0.f;
		}
		Look.Yaw += MouseX * 1.6f;
		Look.Pitch = FMath::Clamp(Look.Pitch + MouseY * 1.6f, -80.f, 80.f);
		Smoothed = FMath::RInterpTo(Smoothed, Look, DeltaSeconds, 22.f);

		auto Axis = [Player](const FKey& Positive, const FKey& Negative)
		{
			return (Player->IsInputKeyDown(Positive) ? 1.f : 0.f) - (Player->IsInputKeyDown(Negative) ? 1.f : 0.f);
		};
		const FRotator Heading(0.f, Smoothed.Yaw, 0.f);
		const FVector Move = Heading.RotateVector(FVector(Axis(EKeys::W, EKeys::S), Axis(EKeys::D, EKeys::A), 0.f))
			+ FVector(0.f, 0.f, Axis(EKeys::SpaceBar, EKeys::LeftShift));
		Velocity = FMath::VInterpTo(Velocity, Move.GetSafeNormal() * 450.f, DeltaSeconds, 4.f);
		// Walls stop you; the floor and ceiling do too.
		Roam = OfficeLayout::Slide(Roam, Velocity * DeltaSeconds, 25.f);
		Roam.Z = FMath::Clamp(Roam.Z, 60.f, OfficeLayout::WallHeight - 30.f);
	}
	Place(DeltaSeconds);
}
