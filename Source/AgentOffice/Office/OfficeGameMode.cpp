#include "Office/OfficeGameMode.h"

#include "Office/GhostPawn.h"
#include "Office/OfficeDirector.h"

AOfficeGameMode::AOfficeGameMode()
{
	DefaultPawnClass = AGhostPawn::StaticClass();
}

void AOfficeGameMode::StartPlay()
{
	Super::StartPlay();
	GetWorld()->SpawnActor<AOfficeDirector>();
}
