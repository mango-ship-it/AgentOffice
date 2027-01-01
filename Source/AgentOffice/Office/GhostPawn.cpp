#include "Office/GhostPawn.h"

#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Office/OfficeDirector.h"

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
	SetActorLocationAndRotation(FVector(-520.f, 0.f, 320.f), Look);
}

void AGhostPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* Player = Cast<APlayerController>(GetController());
	// Automated screenshots keep the camera still, whatever the mouse is doing.
	FString Shots;
	if (!Player || FParse::Value(FCommandLine::Get(), TEXT("OfficeShots="), Shots))
	{
		return;
	}

	float MouseX = 0.f, MouseY = 0.f;
	Player->GetInputMouseDelta(MouseX, MouseY);
	Look.Yaw += MouseX * 1.6f;
	Look.Pitch = FMath::Clamp(Look.Pitch + MouseY * 1.6f, -80.f, 80.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Look, DeltaSeconds, 22.f));

	auto Axis = [Player](const FKey& Positive, const FKey& Negative)
	{
		return (Player->IsInputKeyDown(Positive) ? 1.f : 0.f) - (Player->IsInputKeyDown(Negative) ? 1.f : 0.f);
	};
	const FRotator Heading(0.f, GetActorRotation().Yaw, 0.f);
	const FVector Move = Heading.RotateVector(FVector(Axis(EKeys::W, EKeys::S), Axis(EKeys::D, EKeys::A), 0.f))
		+ FVector(0.f, 0.f, Axis(EKeys::SpaceBar, EKeys::LeftShift));
	Velocity = FMath::VInterpTo(Velocity, Move.GetSafeNormal() * 450.f, DeltaSeconds, 4.f);
	AddActorWorldOffset(Velocity * DeltaSeconds);

	if (Player->WasInputKeyJustPressed(EKeys::R))
	{
		for (TActorIterator<AOfficeDirector> It(GetWorld()); It; ++It)
		{
			It->Replay();
		}
	}
}
