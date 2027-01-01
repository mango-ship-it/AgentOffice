#include "Office/SpeechBubble.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Office/OfficeShapes.h"

namespace
{
	FString Wrap(const FString& Message, int32 Width, int32 MaxLines)
	{
		TArray<FString> Words, Lines;
		Message.ParseIntoArrayWS(Words);
		FString Line;
		for (const FString& Word : Words)
		{
			if (!Line.IsEmpty() && Line.Len() + Word.Len() + 1 > Width)
			{
				Lines.Add(Line);
				Line.Reset();
			}
			Line += Line.IsEmpty() ? Word : TEXT(" ") + Word;
		}
		if (!Line.IsEmpty())
		{
			Lines.Add(Line);
		}
		if (Lines.Num() > MaxLines)
		{
			Lines.SetNum(MaxLines);
			Lines.Last() += TEXT("...");
		}
		return FString::Join(Lines, TEXT("<br>"));
	}
}

USpeechBubble::USpeechBubble()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USpeechBubble::OnRegister()
{
	Super::OnRegister();
	if (Text || !GetOwner())
	{
		return;
	}
	Panel = AddShape(GetOwner(), this, EShape::Cube, FVector(-3.f, 0.f, 0.f), FVector(1.f), Pastel(255, 250, 245));
	Panel->SetCastShadow(false);

	Text = NewObject<UTextRenderComponent>(GetOwner());
	Text->SetupAttachment(this);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetWorldSize(22.f);
	Text->SetCastShadow(false);
	Text->RegisterComponent();
	SetVisibility(false, true);
}

void USpeechBubble::Say(const FString& Message, const FColor& TextColor)
{
	bShown = !Message.IsEmpty();
	if (!bShown || !Text)
	{
		return;
	}
	Text->SetText(FText::FromString(Wrap(Message, 30, 5)));
	Text->SetTextRenderColor(TextColor);
	const FVector Size = Text->GetTextLocalSize();
	Panel->SetRelativeScale3D(FVector(1.f, Size.Y + 30.f, Size.Z + 20.f) / 100.f);
	if (Lift > 0.f)
	{
		const float Up = Lift + Size.Z / 2.f;
		Text->SetRelativeLocation(FVector(0.f, 0.f, Up));
		Panel->SetRelativeLocation(FVector(-3.f, 0.f, Up));
	}
	Pop = 0.6f;
	SetVisibility(true, true);
}

void USpeechBubble::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Pop = FMath::FInterpTo(Pop, bShown ? 1.f : 0.f, DeltaTime, 12.f);
	if (!bShown && Pop < 0.05f)
	{
		SetVisibility(false, true);
		return;
	}
	if (bFixed)
	{
		SetWorldScale3D(FVector(Pop * TextScale));
		return;
	}
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player && Player->PlayerCameraManager)
	{
		const FVector ToCamera = Player->PlayerCameraManager->GetCameraLocation() - GetComponentLocation();
		// Flat to the screen, so labels stay level even when seen from above.
		SetWorldRotation((-Player->PlayerCameraManager->GetCameraRotation().Vector()).Rotation());
		// Grow with distance so text stays readable from overhead.
		SetWorldScale3D(FVector(Pop * FMath::Clamp(ToCamera.Size() / 900.f, 1.f, 1.8f)));
	}
}
