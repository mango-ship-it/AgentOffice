#include "Misc/AutomationTest.h"
#include "Office/OfficeLayout.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWallsTest, "AgentOffice.Office.Walls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOfficeWallsTest::RunTest(const FString& Parameters)
{
	using namespace OfficeLayout;

	TArray<FVector> Spots = { TrayStand };
	for (int32 Room = 0; Room < RoomCount; ++Room)
	{
		Spots.Add(Home(Room));
		Spots.Add(Visit(Room));
	}
	auto Walkable = [](const TArray<FVector>& Path)
	{
		for (int32 i = 1; i < Path.Num(); ++i)
		{
			for (float Alpha = 0.f; Alpha <= 1.f; Alpha += 0.002f)
			{
				if (!CanStand(FMath::Lerp(Path[i - 1], Path[i], Alpha)))
				{
					return false;
				}
			}
		}
		return true;
	};
	for (const FVector& From : Spots)
	{
		for (const FVector& To : Spots)
		{
			const TArray<FVector> Path = Route(From, To);
			TestTrue(FString::Printf(TEXT("route %s to %s avoids walls"), *From.ToString(), *To.ToString()), Walkable(Path));
			TestTrue(TEXT("route arrives"), Path.Last().Equals(To));
		}
	}

	const float Y = RoomY(Tailor);
	TestTrue(TEXT("camera stops at a wall"), Slide(FVector(-200, Y + 250, 200), FVector(600, 0, 0), 25).X < -30);
	TestTrue(TEXT("camera goes through a doorway"), Slide(FVector(-200, Y, 200), FVector(400, 0, 0), 25).X > 190);
	TestTrue(TEXT("camera stops at the lintel"), Slide(FVector(-200, Y, 340), FVector(400, 0, 0), 25).X < -30);
	TestTrue(TEXT("camera enters the Inspector's office"), Slide(FVector(-200, 0, 200), FVector(-600, 0, 0), 25).X < -750);
	TestTrue(TEXT("camera cannot leave by the hall"), Slide(FVector(-200, -700, 200), FVector(-2000, 0, 0), 25).X > HallFront);
	TestTrue(TEXT("camera cannot leave by the Inspector's office"), Slide(FVector(-800, 0, 200), FVector(-2000, 0, 0), 25).X > InspectorBack);
	return true;
}

#endif
