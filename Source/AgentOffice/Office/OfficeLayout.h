#pragma once

#include "CoreMinimal.h"

/** Floor plan: three offices in a row, the Inspector's centred across a shared hall from them. Plain maths, so it can be tested. */
namespace OfficeLayout
{
	enum ERoom { Scout, Tailor, Editor, Inspector, RoomCount };

	constexpr float RoomWidth = 700.f;
	constexpr float HallFront = -500.f;
	constexpr float BackWall = 700.f;
	constexpr float InspectorBack = HallFront - 700.f;
	constexpr float SideWall = RoomWidth * 3 / 2.f;
	constexpr float WallHeight = 400.f;
	constexpr float DoorHalfWidth = 110.f;
	constexpr float DoorHeight = 290.f;
	constexpr float BodyRadius = 45.f;

	/** Which way is "away from the hall": +X for the row of three, -X for the Inspector. */
	inline float Away(int32 Room) { return Room == Inspector ? -1.f : 1.f; }
	inline float RoomY(int32 Room) { return Room == Inspector ? 0.f : RoomWidth * (Room - Tailor); }
	/** Where an agent stands behind its desk. */
	inline FVector Home(int32 Room) { return FVector(Room == Inspector ? -965.f : 465.f, RoomY(Room), 0.f); }
	/** Where a visitor stands, in front of the desk. */
	inline FVector Visit(int32 Room) { return FVector(Room == Inspector ? -735.f : 240.f, RoomY(Room), 0.f); }
	inline FVector Desk(int32 Room) { return FVector(Room == Inspector ? -865.f : 365.f, RoomY(Room), 0.f); }
	const FVector Tray(-390.f, 480.f, 0.f);
	const FVector TrayStand(-280.f, 480.f, 0.f);
	/** Your bulletin board, on the left as you face the three offices. */
	const FVector Board(-250.f, -SideWall + 30.f, 0.f);

	const TArray<FBox>& Walls();
	/** True if a sphere at Point touches a wall. */
	bool HitsWall(const FVector& Point, float Radius);
	/** Moves from From by Delta, sliding along walls instead of passing through them. */
	FVector Slide(const FVector& From, const FVector& Delta, float Radius);
	/** True if a walker can stand here: clear of walls, desks and the inbox tray. */
	bool CanStand(const FVector& Point);
	/** Floor waypoints from From to To that go through doorways. Starts with From, ends with To. */
	TArray<FVector> Route(const FVector& From, const FVector& To);
	/** Which of the agents standing at Bodies a look along Direction lands on, or INDEX_NONE. Walls block it. */
	int32 Pick(const FVector& Eye, const FVector& Direction, const TArray<FVector>& Bodies);
}
