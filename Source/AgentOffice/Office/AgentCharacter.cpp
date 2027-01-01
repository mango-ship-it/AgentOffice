#include "Office/AgentCharacter.h"

#include "Components/StaticMeshComponent.h"
#include "Office/OfficeShapes.h"
#include "Office/SpeechBubble.h"

namespace
{
	constexpr float WalkSpeed = 230.f;
	// Characters face the front of the room when they are not walking.
	const FRotator FaceFront(0.f, 180.f, 0.f);
}

AAgentCharacter::AAgentCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(RootComponent);
}

void AAgentCharacter::Dress(const FString& InName, const FLinearColor& BodyColor, bool bGlasses)
{
	const FLinearColor Skin = Pastel(255, 224, 200);
	const FLinearColor Dark = Pastel(55, 40, 65);
	const FLinearColor Blush = Pastel(255, 140, 160);
	auto Ball = [this](USceneComponent* Parent, const FVector& At, const FVector& Size, const FLinearColor& Color)
	{
		return AddShape(this, Parent, EShape::Sphere, At, Size, Color);
	};

	Ball(Visual, FVector(0, 0, 58), FVector(70, 76, 76), BodyColor);
	Ball(Visual, FVector(0, 0, 126), FVector(86, 92, 82), Skin);
	// Hair cap and a bouncy tuft in the agent's colour.
	Ball(Visual, FVector(-10, 0, 142), FVector(82, 96, 66), BodyColor);
	Ball(Visual, FVector(-6, 0, 180), FVector(22), BodyColor);

	for (const float Side : { -1.f, 1.f })
	{
		UStaticMeshComponent* Eye = Ball(Visual, FVector(40, Side * 17, 124), FVector(9, 12, 16), Dark);
		Ball(Eye, FVector(45, -18, 22), FVector(32), FLinearColor::White);
		Eyes.Add(Eye);
		Ball(Visual, FVector(37, Side * 31, 109), FVector(7, 15, 8), Blush);
		Hands.Add(Ball(Visual, FVector(18, Side * 44, 64), FVector(22), Skin));
		Feet.Add(Ball(Visual, FVector(8, Side * 19, 12), FVector(34, 26, 20), Dark));
		if (bGlasses)
		{
			UStaticMeshComponent* Rim = AddShape(this, Visual, EShape::Cylinder, FVector(40, Side * 17, 124), FVector(26, 26, 2), Dark);
			Rim->SetRelativeRotation(FRotator(90, 0, 0));
			UStaticMeshComponent* Lens = AddShape(this, Visual, EShape::Cylinder, FVector(41, Side * 17, 124), FVector(21, 21, 2), Pastel(225, 245, 255));
			Lens->SetRelativeRotation(FRotator(90, 0, 0));
			Eye->SetRelativeLocation(FVector(43, Side * 17, 124));
		}
	}
	Ball(Visual, FVector(43, 0, 106), FVector(5, 13, 6), Dark);

	Folder = AddShape(this, Visual, EShape::Cube, FVector(50, 0, 66), FVector(8, 46, 34), Pastel(255, 214, 110));
	Folder->SetVisibility(false);

	Magnifier = NewObject<USceneComponent>(this);
	Magnifier->SetupAttachment(Visual);
	Magnifier->SetRelativeLocation(FVector(46, 50, 92));
	Magnifier->RegisterComponent();
	UStaticMeshComponent* Ring = AddShape(this, Magnifier, EShape::Cylinder, FVector::ZeroVector, FVector(36, 36, 4), Pastel(150, 110, 200));
	Ring->SetRelativeRotation(FRotator(90, 0, 0));
	UStaticMeshComponent* Glass = AddShape(this, Magnifier, EShape::Cylinder, FVector(2, 0, 0), FVector(27, 27, 2), Pastel(200, 240, 255));
	Glass->SetRelativeRotation(FRotator(90, 0, 0));
	AddShape(this, Magnifier, EShape::Cylinder, FVector(0, 0, -30), FVector(7, 7, 28), Dark);
	Magnifier->SetVisibility(false, true);

	Bubble = NewObject<USpeechBubble>(this);
	Bubble->SetupAttachment(RootComponent);
	Bubble->SetRelativeLocation(FVector(0, 0, 285));
	Bubble->RegisterComponent();
	NameTag = NewObject<USpeechBubble>(this);
	NameTag->SetupAttachment(RootComponent);
	NameTag->SetRelativeLocation(FVector(0, 0, 210));
	NameTag->RegisterComponent();
	NameTag->Say(InName);

	SetActorRotation(FaceFront);
	Clock = FMath::FRandRange(0.f, 5.f);
	WalkGoal = GetActorLocation();
}

void AAgentCharacter::WalkTo(const FVector& Target)
{
	WalkFrom = GetActorLocation();
	WalkGoal = Target;
	WalkTime = 0.f;
	const float Distance = FVector::Dist(WalkFrom, Target);
	WalkDuration = Distance < 1.f ? 0.f : FMath::Max(Distance / WalkSpeed, 0.8f);
}

void AAgentCharacter::SetCarrying(bool bCarrying)
{
	Folder->SetVisibility(bCarrying);
}

void AAgentCharacter::Say(const FString& Message, const FColor& Color)
{
	Bubble->Say(Message, Color);
}

void AAgentCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;

	FRotator Facing = FaceFront;
	const bool bWalking = IsWalking();
	if (bWalking)
	{
		WalkTime = FMath::Min(WalkTime + DeltaSeconds, WalkDuration);
		// Ease in and out so starts and stops are soft.
		const float Alpha = FMath::SmoothStep(0.f, 1.f, WalkTime / WalkDuration);
		SetActorLocation(FMath::Lerp(WalkFrom, WalkGoal, Alpha));
		Facing = (WalkGoal - WalkFrom).Rotation();
	}
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, 8.f));

	// Bounce fades in and out instead of snapping.
	Bounce = FMath::FInterpTo(Bounce, bWalking || Mood == EAgentMood::Happy ? 1.f : 0.f, DeltaSeconds, 6.f);
	const float Hop = FMath::Abs(FMath::Sin(Clock * 9.f)) * Bounce;
	const float Breathe = FMath::Sin(Clock * 2.2f) * 0.018f;
	const float Squash = Breathe + (Hop - 0.5f * Bounce) * 0.09f;
	Visual->SetRelativeLocation(FVector(0, 0, Hop * 16.f));
	Visual->SetRelativeScale3D(FVector(1.f - Squash * 0.6f, 1.f - Squash * 0.6f, 1.f + Squash));
	Visual->SetRelativeRotation(FRotator(0, 0, FMath::Sin(Clock * 9.f) * 4.f * Bounce));

	const bool bBlink = FMath::Fmod(Clock, 3.4f) < 0.12f;
	for (int32 i = 0; i < Eyes.Num(); ++i)
	{
		FVector Scale = Eyes[i]->GetRelativeScale3D();
		Scale.Z = FMath::FInterpTo(Scale.Z, bBlink ? 0.02f : 0.16f, DeltaSeconds, 30.f);
		Eyes[i]->SetRelativeScale3D(Scale);

		const float Side = i == 0 ? -1.f : 1.f;
		FVector Hand(18, Side * 44, 64);
		if (Mood == EAgentMood::Typing && !bWalking)
		{
			Hand = FVector(52, Side * 22, 84 + FMath::Max(0.f, FMath::Sin(Clock * 14.f + i * PI)) * 9.f);
		}
		else if (Folder->IsVisible())
		{
			Hand = FVector(48, Side * 28, 62);
		}
		else if (Mood == EAgentMood::Happy)
		{
			Hand = FVector(10, Side * 54, 112);
		}
		Hands[i]->SetRelativeLocation(FMath::VInterpTo(Hands[i]->GetRelativeLocation(), Hand, DeltaSeconds, 14.f));
		const float Step = FMath::Sin(Clock * 9.f + i * PI) * Bounce;
		Feet[i]->SetRelativeLocation(FVector(8 + Step * 14.f, Side * 19, 12 + FMath::Max(0.f, Step) * 10.f));
	}

	Magnifier->SetVisibility(Mood == EAgentMood::Inspecting, true);
	Magnifier->SetRelativeRotation(FRotator(0, 0, FMath::Sin(Clock * 2.5f) * 14.f));
}
