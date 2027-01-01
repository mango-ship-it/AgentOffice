#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;

enum class EShape : uint8 { Cube, Sphere, Cylinder, Cone };

/** Adds a coloured basic shape to an actor. Size is in cm. */
UStaticMeshComponent* AddShape(AActor* Owner, USceneComponent* Parent, EShape Shape,
	const FVector& Location, const FVector& Size, const FLinearColor& Color);

/** A pastel colour written the way a colour picker shows it. */
inline FLinearColor Pastel(uint8 R, uint8 G, uint8 B)
{
	return FLinearColor::FromSRGBColor(FColor(R, G, B));
}
