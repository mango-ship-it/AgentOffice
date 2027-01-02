#include "Office/AgentCharacter.h"

#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Office/OfficeLayout.h"
#include "Office/OfficeShapes.h"
#include "Office/SpeechBubble.h"

namespace
{
	constexpr float WalkSpeed = 320.f;
	/** Shrinks the KayKit models (about 217 cm) to fit the offices. */
	constexpr float ModelScale = 0.78f;
}

AAgentCharacter::AAgentCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(RootComponent);
}

void AAgentCharacter::Wear(const TCHAR* Model, const TCHAR* Prefix, std::initializer_list<const TCHAR*> Parts)
{
	const FString Folder3D = FString::Printf(TEXT("/Game/Office/KayKit/%s/%s/SkeletalMeshes/"), Model, Model);
	for (const TCHAR* Part : Parts)
	{
		const FString Asset = FString::Printf(TEXT("%s_%s"), Prefix, Part);
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *(Folder3D + Asset + TEXT(".") + Asset));
		if (!ensureMsgf(Mesh, TEXT("Missing character part %s"), *Asset))
		{
			continue;
		}
		USkeletalMeshComponent* Piece = NewObject<USkeletalMeshComponent>(this);
		Piece->SetupAttachment(Body ? static_cast<USceneComponent*>(Body.Get()) : Visual.Get());
		Piece->SetSkeletalMeshAsset(Mesh);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (!Body)
		{
			// The first part drives the skeleton; the models face +Y, so turn them forwards.
			Piece->SetRelativeRotation(FRotator(0, -90, 0));
			Piece->SetRelativeScale3D(FVector(ModelScale));
			Body = Piece;
		}
		else
		{
			Piece->SetLeaderPoseComponent(Body);
		}
		Piece->RegisterComponent();
	}
}

void AAgentCharacter::Play(UAnimSequence* Anim)
{
	if (Body && Anim && Anim != Playing)
	{
		Playing = Anim;
		Body->PlayAnimation(Anim, true);
	}
}

void AAgentCharacter::Dress(EAgentLook Look)
{
	const bool bShadow = Look == EAgentLook::Inspector;
	const FLinearColor Dark = Pastel(55, 40, 65);
	const FLinearColor Glint = Pastel(225, 245, 255);
	auto Part = [this](EShape Shape, const FVector& At, const FVector& Size, const FLinearColor& Color,
		const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Mesh = AddShape(this, Visual, Shape, At, Size, Color);
		Mesh->SetRelativeRotation(Turn);
		return Mesh;
	};
	FString Name;
	switch (Look)
	{
	case EAgentLook::Scout:
		Name = TEXT("Scout");
		Wear(TEXT("Rogue_Hooded"), TEXT("RogueHooded"), { TEXT("Body"), TEXT("Head"), TEXT("ArmLeft"), TEXT("ArmRight"), TEXT("LegLeft"), TEXT("LegRight"), TEXT("Cape") });
		break;
	case EAgentLook::Tailor:
		Name = TEXT("Tailor");
		Wear(TEXT("Mage"), TEXT("Mage"), { TEXT("Body"), TEXT("Head"), TEXT("ArmLeft"), TEXT("ArmRight"), TEXT("LegLeft"), TEXT("LegRight"), TEXT("Cape") });
		break;
	case EAgentLook::Editor:
		Name = TEXT("Editor");
		Wear(TEXT("Rogue"), TEXT("Rogue"), { TEXT("Body"), TEXT("Head"), TEXT("ArmLeft"), TEXT("ArmRight"), TEXT("LegLeft"), TEXT("LegRight") });
		break;
	case EAgentLook::Inspector:
		Name = TEXT("Inspector");
		// No head: a shadow ball with green eyes replaces it.
		Wear(TEXT("Ranger"), TEXT("Ranger"), { TEXT("Body"), TEXT("ArmLeft"), TEXT("ArmRight"), TEXT("LegLeft"), TEXT("LegRight") });
		break;
	}
	auto Load = [](const TCHAR* Set, const TCHAR* Anim)
	{
		const FString Asset = FString::Printf(TEXT("Rig_Medium_%s%s"), Set, Anim);
		return LoadObject<UAnimSequence>(nullptr, *FString::Printf(
			TEXT("/Game/Office/KayKit/Anim_%s/Rig_Medium_%s/SkeletalMeshes/%s.%s"), Set, Set, *Asset, *Asset));
	};
	IdleAnim = Load(TEXT("General"), TEXT("Idle_A"));
	NapAnim = Load(TEXT("General"), TEXT("Idle_B"));
	TypeAnim = Load(TEXT("General"), TEXT("Use_Item"));
	HappyAnim = Load(TEXT("MovementBasic"), TEXT("Jump_Full_Short"));
	WalkAnim = Load(TEXT("MovementBasic"), TEXT("Walking_A"));
	Play(IdleAnim);

	// Hats, hair and glasses ride on the head bone, placed in the same space as everything else.
	USceneComponent* Head = NewObject<USceneComponent>(this);
	Head->SetupAttachment(Body ? static_cast<USceneComponent*>(Body.Get()) : Visual.Get(), TEXT("head"));
	Head->RegisterComponent();
	Head->SetWorldTransform(Visual->GetComponentTransform());
	auto Face = [this, Head](EShape Shape, const FVector& At, const FVector& Size, const FLinearColor& Color,
		const FRotator& Turn = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Mesh = AddShape(this, Head, Shape, At, Size, Color);
		Mesh->SetRelativeRotation(Turn);
		return Mesh;
	};

	switch (Look)
	{
	case EAgentLook::Scout:
	{
		const FLinearColor Wood = Pastel(160, 105, 60);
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
		const FLinearColor Gold = Pastel(240, 195, 80);
		const FLinearColor Tape = Pastel(255, 225, 90);
		// Monocle on one eye, with its chain.
		for (int32 Angle = 0; Angle < 360; Angle += 15)
		{
			const float Turn = FMath::DegreesToRadians(float(Angle));
			Face(EShape::Sphere, FVector(46, 16 + 13 * FMath::Cos(Turn), 135 + 13 * FMath::Sin(Turn)), FVector(5), Gold);
		}
		Face(EShape::Cube, FVector(45, 30, 110), FVector(2, 2, 32), Gold, FRotator(0, 0, 10));
		// Cravat and a measuring tape round the neck.
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(33, Side * 20, 65), FVector(3, 8, 44), Tape, FRotator(0, 0, -Side * 6.f));
		}
		break;
	}
	case EAgentLook::Editor:
	{
		const FLinearColor Frame = Pastel(25, 20, 35);
		// Thick square glasses, and a pencil behind the ear.
		for (const float Side : { -1.f, 1.f })
		{
			for (const float Edge : { -1.f, 1.f })
			{
				Face(EShape::Cube, FVector(46, Side * 17, 135 + Edge * 11), FVector(4, 29, 5), Frame);
				Face(EShape::Cube, FVector(46, Side * 17 + Edge * 13, 135), FVector(4, 5, 25), Frame);
			}
		}
		Face(EShape::Cube, FVector(46, 0, 138), FVector(4, 8, 5), Frame);
		Face(EShape::Cylinder, FVector(8, 43, 146), FVector(7, 7, 44), Pastel(255, 200, 60), FRotator(60, 0, 0));
		break;
	}
	case EAgentLook::Inspector:
	{
		const FLinearColor Coat = Pastel(185, 150, 105);
		const FLinearColor Trim = Pastel(140, 105, 70);
		const FLinearColor Hat = Pastel(75, 60, 55);
		// Shadow-black face with narrow green slits, low on the inside: a glare.
		Face(EShape::Sphere, FVector(0, 0, 126), FVector(86, 92, 82), Pastel(8, 8, 10));
		for (const float Side : { -1.f, 1.f })
		{
			Face(EShape::Sphere, FVector(43, Side * 18, 122), FVector(7, 19, 7), Pastel(60, 255, 90), FRotator(0, 0, -Side * 22.f));
		}
		// Long coat with a belt and turned-up collar.
		Part(EShape::Cylinder, FVector(0, 0, 45), FVector(74, 80, 54), Coat);
		Part(EShape::Cylinder, FVector(0, 0, 58), FVector(77, 83, 9), Trim);
		Part(EShape::Cube, FVector(39, 0, 58), FVector(4, 14, 12), Pastel(240, 195, 80));
		for (const float Side : { -1.f, 1.f })
		{
			Part(EShape::Cube, FVector(24, Side * 29, 93), FVector(16, 24, 30), Coat, FRotator(0, Side * 25.f, Side * 30.f));
		}
		// Brimmed hat pulled low.
		Face(EShape::Cylinder, FVector(2, 0, 150), FVector(120, 128, 8), Hat, FRotator(-5, 0, 0));
		Face(EShape::Cylinder, FVector(-2, 0, 172), FVector(72, 78, 40), Hat);
		Face(EShape::Cylinder, FVector(-2, 0, 158), FVector(75, 81, 10), Pastel(30, 25, 30));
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

void AAgentCharacter::SetGlow(UMaterialInterface* Glow)
{
	TInlineComponentArray<UMeshComponent*> Meshes(this);
	for (UMeshComponent* Mesh : Meshes)
	{
		Mesh->SetOverlayMaterial(Glow);
	}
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

	Play(bWalking ? WalkAnim
		: Mood == EAgentMood::Typing ? TypeAnim
		: Mood == EAgentMood::Happy ? HappyAnim
		: Mood == EAgentMood::Idle && bNaps && !bSpeaking ? NapAnim
		: IdleAnim);

	Magnifier->SetVisibility(Mood == EAgentMood::Inspecting, true);
	Magnifier->SetRelativeRotation(FRotator(0, 0, FMath::Sin(Clock * 2.5f) * 14.f));
}
