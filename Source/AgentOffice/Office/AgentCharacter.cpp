#include "Office/AgentCharacter.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Office/OfficeLayout.h"
#include "Office/OfficeShapes.h"
#include "Office/SpeechBubble.h"

namespace
{
	constexpr float WalkSpeed = 320.f;
}

AAgentCharacter::AAgentCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(RootComponent);
}

void AAgentCharacter::Dress(EAgentLook Look)
{
	const bool bShadow = Look == EAgentLook::Inspector;
	const FLinearColor Skin = Pastel(255, 224, 200);
	const FLinearColor Dark = Pastel(55, 40, 65);
	const FLinearColor Blush = Pastel(255, 140, 160);
	const FLinearColor Glint = Pastel(225, 245, 255);
	auto Ball = [this](USceneComponent* Parent, const FVector& At, const FVector& Size, const FLinearColor& Color)
	{
		return AddShape(this, Parent, EShape::Sphere, At, Size, Color);
	};
	auto Part = [this](EShape Shape, const FVector& At, const FVector& Size, const FLinearColor& Color,
		const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Mesh = AddShape(this, Visual, Shape, At, Size, Color);
		Mesh->SetRelativeRotation(Turn);
		return Mesh;
	};
	// A thin disc facing forwards.
	const FRotator Facing(90, 0, 0);

	FString Name;
	FLinearColor Body, Hand = Skin, Shoe = Dark;
	switch (Look)
	{
	case EAgentLook::Scout: Name = TEXT("Scout"); Body = Pastel(205, 185, 140); Shoe = Pastel(120, 80, 55); break;
	case EAgentLook::Tailor: Name = TEXT("Tailor"); Body = Pastel(120, 55, 110); break;
	case EAgentLook::Editor: Name = TEXT("Editor"); Body = Pastel(90, 175, 165); Shoe = Pastel(245, 245, 250); break;
	case EAgentLook::Inspector: Name = TEXT("Inspector"); Body = Pastel(185, 150, 105); Hand = Dark; break;
	}

	Ball(Visual, FVector(0, 0, 58), FVector(70, 76, 76), Body);
	Ball(Visual, FVector(0, 0, 126), FVector(86, 92, 82), bShadow ? Pastel(8, 8, 10) : Skin);

	EyeSpread = bShadow ? 18.f : 17.f;
	EyeHeight = bShadow ? 0.07f : 0.16f;
	for (const float Side : { -1.f, 1.f })
	{
		UStaticMeshComponent* Eye;
		if (bShadow)
		{
			// Narrow green slits, low on the inside: a glare.
			Eye = Ball(Visual, FVector(43, Side * EyeSpread, 122), FVector(7, 19, 7), Pastel(60, 255, 90));
			Eye->SetRelativeRotation(FRotator(0, 0, -Side * 22.f));
		}
		else
		{
			Eye = Ball(Visual, FVector(40, Side * EyeSpread, 124), FVector(9, 12, 16), Dark);
			Ball(Eye, FVector(45, -18, 22), FVector(32), FLinearColor::White);
			Ball(Visual, FVector(37, Side * 31, 109), FVector(7, 15, 8), Blush);
		}
		Eyes.Add(Eye);
		Hands.Add(Ball(Visual, FVector(18, Side * 44, 64), FVector(22), Hand));
		Feet.Add(Ball(Visual, FVector(8, Side * 19, 12), FVector(34, 26, 20), Shoe));
	}
	if (!bShadow)
	{
		Ball(Visual, FVector(43, 0, 106), FVector(5, 13, 6), Dark);
	}

	switch (Look)
	{
	case EAgentLook::Scout:
	{
		const FLinearColor Green = Pastel(55, 120, 70);
		const FLinearColor Leather = Pastel(110, 70, 45);
		const FLinearColor Wood = Pastel(160, 105, 60);
		// Archer's hood, up: shell, rim round the face, and a pointed tip falling back.
		Ball(Visual, FVector(-14, 0, 136), FVector(92, 108, 100), Green);
		for (int32 Angle = -115; Angle <= 115; Angle += 4)
		{
			const float Turn = FMath::DegreesToRadians(float(Angle));
			Ball(Visual, FVector(15 + 6 * FMath::Cos(Turn), 48 * FMath::Sin(Turn), 130 + 44 * FMath::Cos(Turn)), FVector(24), Green);
		}
		Part(EShape::Cone, FVector(-42, 0, 180), FVector(46, 52, 52), Green, FRotator(55, 0, 0));
		// Short cape, clasp and harness straps.
		Ball(Visual, FVector(-26, 0, 74), FVector(44, 104, 68), Green);
		Ball(Visual, FVector(30, 0, 90), FVector(14, 20, 12), Pastel(240, 200, 90));
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(35, Side * 13, 64), FVector(4, 8, 52), Leather, FRotator(0, 0, Side * 20.f));
		}
		Part(EShape::Cube, FVector(35, 0, 46), FVector(5, 52, 8), Leather);
		// A bow hanging at one side: curved limbs and a straight string.
		auto Rod = [&](const FVector& A, const FVector& B, float Thick, const FLinearColor& Color)
		{
			Part(EShape::Cylinder, (A + B) / 2, FVector(Thick, Thick, FVector::Dist(A, B) + 2), Color,
				FRotationMatrix::MakeFromZ(B - A).Rotator());
		};
		auto Limb = [](float S) { return FVector(14, -46 - 26 * (1 - S * S), 58 + 48 * S); };
		for (int32 i = 0; i < 8; ++i)
		{
			Rod(Limb(-1 + i * 0.25f), Limb(-0.75f + i * 0.25f), 6, Wood);
		}
		Rod(Limb(-1), Limb(1), 2, Pastel(245, 240, 225));
		// An arrow beside it, head down.
		Rod(FVector(20, -54, 20), FVector(20, -54, 100), 4, Pastel(215, 180, 120));
		Part(EShape::Cone, FVector(20, -54, 14), FVector(13, 13, 18), Pastel(150, 155, 170), FRotator(180, 0, 0));
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(20, -54 + Side * 5, 96), FVector(2, 8, 20), Pastel(230, 90, 80), FRotator(0, 0, -Side * 15.f));
		}
		break;
	}
	case EAgentLook::Tailor:
	{
		const FLinearColor Hair = Pastel(75, 45, 65);
		const FLinearColor Gold = Pastel(240, 195, 80);
		const FLinearColor Tape = Pastel(255, 225, 90);
		// Swept-back hair with a side wave and a bun.
		Ball(Visual, FVector(-10, 0, 144), FVector(82, 96, 62), Hair);
		Ball(Visual, FVector(16, -22, 164), FVector(46, 50, 26), Hair);
		Ball(Visual, FVector(-40, 0, 164), FVector(38), Hair);
		// Monocle on one eye, with its chain.
		Part(EShape::Cylinder, FVector(40, 17, 124), FVector(30, 30, 2), Gold, Facing);
		Part(EShape::Cylinder, FVector(41, 17, 124), FVector(23, 23, 2), Glint, Facing);
		Eyes[1]->SetRelativeLocation(FVector(43, 17, 124));
		Part(EShape::Cube, FVector(40, 32, 99), FVector(2, 2, 32), Gold, FRotator(0, 0, 10));
		// Cravat and a measuring tape round the neck.
		Ball(Visual, FVector(34, 0, 84), FVector(16, 26, 24), Pastel(250, 245, 240));
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(33, Side * 20, 65), FVector(3, 8, 44), Tape, FRotator(0, 0, -Side * 6.f));
		}
		break;
	}
	case EAgentLook::Editor:
	{
		const FLinearColor Hair = Pastel(60, 55, 80);
		const FLinearColor Frame = Pastel(25, 20, 35);
		// Messy hair.
		Ball(Visual, FVector(-10, 0, 144), FVector(82, 96, 62), Hair);
		Ball(Visual, FVector(12, -18, 170), FVector(34), Hair);
		Ball(Visual, FVector(-4, 12, 178), FVector(30), Hair);
		Ball(Visual, FVector(18, 22, 164), FVector(28), Hair);
		// Thick square glasses.
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(40, Side * 17, 124), FVector(3, 31, 27), Frame);
			Part(EShape::Cube, FVector(41, Side * 17, 124), FVector(3, 24, 20), Glint);
			Eyes[Side < 0 ? 0 : 1]->SetRelativeLocation(FVector(43, Side * 17, 124));
		}
		Part(EShape::Cube, FVector(42, 0, 128), FVector(3, 8, 5), Frame);
		// Hoodie pouch, and a pencil behind the ear.
		Part(EShape::Cube, FVector(33, 0, 47), FVector(6, 40, 18), Pastel(70, 140, 135));
		Part(EShape::Cylinder, FVector(8, 47, 140), FVector(7, 7, 44), Pastel(255, 200, 60), FRotator(60, 0, 0));
		break;
	}
	case EAgentLook::Inspector:
	{
		const FLinearColor Coat = Pastel(185, 150, 105);
		const FLinearColor Trim = Pastel(140, 105, 70);
		const FLinearColor Hat = Pastel(75, 60, 55);
		// Long coat with a belt and turned-up collar.
		Part(EShape::Cylinder, FVector(0, 0, 45), FVector(74, 80, 54), Coat);
		Part(EShape::Cylinder, FVector(0, 0, 58), FVector(77, 83, 9), Trim);
		Part(EShape::Cube, FVector(39, 0, 58), FVector(4, 14, 12), Pastel(240, 195, 80));
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(24, Side * 29, 93), FVector(16, 24, 30), Coat, FRotator(0, Side * 25.f, Side * 30.f));
		}
		// Brimmed hat pulled low.
		Part(EShape::Cylinder, FVector(2, 0, 150), FVector(120, 128, 8), Hat, FRotator(-5, 0, 0));
		Part(EShape::Cylinder, FVector(-2, 0, 172), FVector(72, 78, 40), Hat);
		Part(EShape::Cylinder, FVector(-2, 0, 158), FVector(75, 81, 10), Pastel(30, 25, 30));
		break;
	}
	}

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
	Bubble->SetRelativeLocation(FVector(0, 0, 215));
	Bubble->Lift = 32.f;
	Bubble->RegisterComponent();
	NameTag = NewObject<USpeechBubble>(this);
	NameTag->SetupAttachment(RootComponent);
	NameTag->SetRelativeLocation(FVector(0, 0, 215));
	NameTag->RegisterComponent();
	NameTag->Say(Name);

	// The Inspector never naps: he is reviewing or on patrol.
	bNaps = !bShadow;
	IdleYaw = bShadow ? 0.f : 180.f;
	for (int32 i = 0; bNaps && i < 3; ++i)
	{
		UTextRenderComponent* Zee = NewObject<UTextRenderComponent>(this);
		Zee->SetupAttachment(RootComponent);
		Zee->SetHorizontalAlignment(EHTA_Center);
		Zee->SetVerticalAlignment(EVRTA_TextCenter);
		Zee->SetText(FText::FromString(TEXT("z")));
		Zee->SetTextRenderColor(FColor(70, 40, 120));
		Zee->SetWorldSize(40.f);
		Zee->SetCastShadow(false);
		Zee->SetVisibility(false);
		Zee->RegisterComponent();
		Zees.Add(Zee);
	}

	SetActorRotation(FRotator(0.f, IdleYaw, 0.f));
	Clock = FMath::FRandRange(0.f, 5.f);
}

void AAgentCharacter::WalkTo(const FVector& Target)
{
	Path = OfficeLayout::Route(GetActorLocation(), Target);
	PathLength = 0.f;
	for (int32 i = 1; i < Path.Num(); ++i)
	{
		PathLength += FVector::Dist(Path[i - 1], Path[i]);
	}
	WalkTime = 0.f;
	WalkDuration = PathLength < 1.f ? 0.f : FMath::Max(PathLength / WalkSpeed, 0.8f);
}

void AAgentCharacter::SetCarrying(bool bCarrying)
{
	Folder->SetVisibility(bCarrying);
}

void AAgentCharacter::Say(const FString& Message, const FColor& Color)
{
	bSpeaking = !Message.IsEmpty();
	Bubble->Say(Message, Color);
}

void AAgentCharacter::Snooze()
{
	const bool bAsleep = bNaps && Mood == EAgentMood::Idle && !IsWalking() && !bSpeaking && !Folder->IsVisible();
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APlayerCameraManager* Camera = Player ? Player->PlayerCameraManager.Get() : nullptr;
	for (int32 i = 0; i < Zees.Num(); ++i)
	{
		Zees[i]->SetVisibility(bAsleep && Camera);
		if (!bAsleep || !Camera)
		{
			continue;
		}
		// Each Z appears by the head, grows while floating up, shrinks away and starts over.
		const float Life = FMath::Frac(Clock / 2.4f + i / 3.f);
		const FRotationMatrix Screen(Camera->GetCameraRotation());
		const FVector Start = GetActorLocation() + FVector(0, 0, 175);
		const FVector Right = Screen.GetUnitAxis(EAxis::Y);
		const FVector Up = Screen.GetUnitAxis(EAxis::Z);
		Zees[i]->SetWorldLocation(Start + Right * (55 + 35 * Life + 8 * FMath::Sin(Life * 2 * PI)) + Up * (100 * Life));
		Zees[i]->SetWorldRotation((-Screen.GetUnitAxis(EAxis::X)).Rotation());
		const float Far = FMath::Clamp(FVector::Dist(Camera->GetCameraLocation(), Start) / 900.f, 1.f, 1.8f);
		Zees[i]->SetWorldScale3D(FVector(FMath::Sin(Life * PI) * (0.6f + 0.6f * Life) * Far));
	}
}

void AAgentCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;

	Snooze();

	FRotator Facing(0.f, IdleYaw, 0.f);
	const bool bWalking = IsWalking();
	if (bWalking)
	{
		WalkTime = FMath::Min(WalkTime + DeltaSeconds, WalkDuration);
		// Ease in and out so starts and stops are soft.
		float Left = FMath::SmoothStep(0.f, 1.f, WalkTime / WalkDuration) * PathLength;
		for (int32 i = 1; i < Path.Num(); ++i)
		{
			const float Length = FVector::Dist(Path[i - 1], Path[i]);
			if (Left <= Length || i == Path.Num() - 1)
			{
				SetActorLocation(FMath::Lerp(Path[i - 1], Path[i], Length > 0.f ? FMath::Min(Left / Length, 1.f) : 1.f));
				Facing = (Path[i] - Path[i - 1]).Rotation();
				break;
			}
			Left -= Length;
		}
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
		Scale.Z = FMath::FInterpTo(Scale.Z, bBlink ? 0.01f : EyeHeight, DeltaSeconds, 30.f);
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
