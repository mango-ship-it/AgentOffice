#include "Office/OfficeShapes.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

UStaticMeshComponent* AddShape(AActor* Owner, USceneComponent* Parent, EShape Shape,
	const FVector& Location, const FVector& Size, const FLinearColor& Color)
{
	const TCHAR* Path = Shape == EShape::Cube ? TEXT("/Engine/BasicShapes/Cube.Cube")
		: Shape == EShape::Sphere ? TEXT("/Engine/BasicShapes/Sphere.Sphere")
		: Shape == EShape::Cylinder ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
		: TEXT("/Engine/BasicShapes/Cone.Cone");

	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Owner);
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path));
	Mesh->SetupAttachment(Parent);
	Mesh->SetRelativeLocation(Location);
	Mesh->SetRelativeScale3D(Size / 100.f);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->RegisterComponent();

	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, Mesh);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Mesh->SetMaterial(0, Material);
	return Mesh;
}
