#pragma once

#include "CoreMinimal.h"

/** Floor plan: one office per agent in a row, each with a doorway onto a shared hall. Plain maths, so it can be tested. */
namespace OfficeLayout
{
	enum ERoom { Scout, Tailor, Editor, Inspector, RoomCount };

	constexpr float RoomWidth = 700.f;
	constexpr float HallFront = -500.f;
	constexpr float BackWall = 700.f;
	constexpr float SideWall = RoomWidth * RoomCount / 2.f;
	constexpr float WallHeight = 400.f;
	constexpr float DoorHalfWidth = 110.f;
	constexpr float DoorHeight = 290.f;
	constexpr float BodyRadius = 45.f;

	inline float RoomY(int32 Room) { return -SideWall + RoomWidth * (Room + 0.5f); }
	/** Where an agent stands behind its desk. */
	inline FVector Home(int32 Room) { return FVector(465.f, RoomY(Room), 0.f); }
	/** Where a visitor stands, in front of the desk. */
	inline FVector Visit(int32 Room) { return FVector(240.f, RoomY(Room), 0.f); }
	inline FVector Desk(int32 Room) { return FVector(365.f, RoomY(Room), 0.f); }
	const FVector Tray(-380.f, 0.f, 0.f);
	const FVector TrayStand(-280.f, 0.f, 0.f);

	const TArray<FBox>& Walls();
	/** True if a sphere at Point touches a wall. */
	bool HitsWall(const FVector& Point, float Radius);
	/** Moves from From by Delta, sliding along walls instead of passing through them. */
	FVector Slide(const FVector& From, const FVector& Delta, float Radius);
	/** True if a walker can stand here: clear of walls, desks and the inbox tray. */
	bool CanStand(const FVector& Point);
	/** Floor waypoints from From to To that go through doorways. Starts with From, ends with To. */
	TArray<FVector> Route(const FVector& From, const FVector& To);
}
