#include "Office/GhostPawn.h"

#include "Camera/CameraComponent.h"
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
	// -OfficePanel=N opens an agent's panel for automated screenshots.
	FParse::Value(FCommandLine::Get(), TEXT("OfficePanel="), Selected);
}

AOfficeDirector* AGhostPawn::Director() const
{
	TActorIterator<AOfficeDirector> It(GetWorld());
	return It ? *It : nullptr;
}

void AGhostPawn::Interact(APlayerController& Player)
{
	// Flying, you aim with the crosshair; from overhead, with the mouse pointer.
	FVector Eye = GetActorLocation();
	FVector Direction = GetActorForwardVector();
	if (bOverhead && !Player.DeprojectMousePositionToWorld(Eye, Direction))
	{
		return;
	}
	const int32 Hit = Director() ? Director()->AgentAt(Eye, Direction) : INDEX_NONE;
	// E again, or E at nothing, closes the panel.
	Selected = Hit == Selected ? INDEX_NONE : Hit;
	PanelTime = 0.f;
}

void AGhostPawn::UpdatePanel(APlayerController& Player, float DeltaSeconds)
{
	if (!Panel)
	{
		Panel = CreateWidget<UTaskPanel>(&Player);
		Panel->AddToViewport();
	}
	Panel->SetCrosshair(!bOverhead && Blend == 0.f);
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
	// Automated screenshots keep the camera still, whatever the mouse is doing.
	if (Player)
	{
		UpdatePanel(*Player, DeltaSeconds);
	}
	FString Shots;
	if (!Player || FParse::Value(FCommandLine::Get(), TEXT("OfficeShots="), Shots))
	{
		Place(DeltaSeconds);
		return;
	}

	if (Player->WasInputKeyJustPressed(EKeys::V))
	{
		bOverhead = !bOverhead;
		Velocity = FVector::ZeroVector;
		// A pointer to aim with from above.
		Player->bShowMouseCursor = bOverhead;
		if (bOverhead)
		{
			FInputModeGameAndUI Mode;
			Mode.SetHideCursorDuringCapture(false);
			Player->SetInputMode(Mode);
		}
		else
		{
			Player->SetInputMode(FInputModeGameOnly());
		}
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
