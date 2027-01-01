#include "Office/OfficeLayout.h"

namespace
{
	constexpr float Cell = 25.f;

	/** A wall standing on the floor, from one corner to the other. */
	FBox Wall(float X0, float Y0, float X1, float Y1, float Bottom = 0.f)
	{
		return FBox(FVector(X0, Y0, Bottom), FVector(X1, Y1, OfficeLayout::WallHeight));
	}

	/** Floor footprints a walker's centre must stay out of: walls, desks and the tray, widened by a body. */
	const TArray<FBox2D>& Blocked()
	{
		using namespace OfficeLayout;
		static const TArray<FBox2D> All = []()
		{
			TArray<FBox2D> Boxes;
			auto Add = [&Boxes](const FVector& Centre, double HalfX, double HalfY)
			{
				const FVector2D Half(HalfX + BodyRadius, HalfY + BodyRadius);
				Boxes.Emplace(FVector2D(Centre) - Half, FVector2D(Centre) + Half);
			};
			for (const FBox& Box : Walls())
			{
				// Lintels are overhead.
				if (Box.Min.Z < DoorHeight)
				{
					Add(Box.GetCenter(), Box.GetExtent().X, Box.GetExtent().Y);
				}
			}
			for (int32 Room = 0; Room < RoomCount; ++Room)
			{
				Add(Desk(Room), 40, 85);
			}
			Add(Tray, 30, 40);
			return Boxes;
		}();
		return All;
	}

	bool ClearLine(const FVector& A, const FVector& B)
	{
		for (const FBox2D& Box : Blocked())
		{
			const FBox Solid(FVector(Box.Min.X, Box.Min.Y, -1), FVector(Box.Max.X, Box.Max.Y, 1));
			if (FMath::LineBoxIntersection(Solid, A, B, B - A))
			{
				return false;
			}
		}
		return true;
	}
}

const TArray<FBox>& OfficeLayout::Walls()
{
	static const TArray<FBox> All = []()
	{
		TArray<FBox> Boxes;
		// Outer walls round the hall and the three offices.
		Boxes.Add(Wall(BackWall, -SideWall - 20, BackWall + 20, SideWall + 20));
		Boxes.Add(Wall(HallFront, -SideWall - 20, BackWall, -SideWall));
		Boxes.Add(Wall(HallFront, SideWall, BackWall, SideWall + 20));
		// The Inspector's office sticks out across the hall.
		const float Half = RoomWidth / 2;
		Boxes.Add(Wall(InspectorBack - 20, -Half - 10, InspectorBack, Half + 10));
		Boxes.Add(Wall(InspectorBack, -Half - 10, HallFront, -Half + 10));
		Boxes.Add(Wall(InspectorBack, Half - 10, HallFront, Half + 10));
		Boxes.Add(Wall(HallFront - 10, -SideWall - 20, HallFront + 10, -DoorHalfWidth));
		Boxes.Add(Wall(HallFront - 10, DoorHalfWidth, HallFront + 10, SideWall + 20));
		Boxes.Add(Wall(HallFront - 10, -DoorHalfWidth, HallFront + 10, DoorHalfWidth, DoorHeight));
		// Between neighbouring offices.
		for (const float Y : { -Half, Half })
		{
			Boxes.Add(Wall(10, Y - 10, BackWall, Y + 10));
		}
		// Hall side of the three: two pieces and a lintel around each doorway.
		for (int32 Room = Scout; Room <= Editor; ++Room)
		{
			const float Y = RoomY(Room);
			Boxes.Add(Wall(-10, Y - Half, 10, Y - DoorHalfWidth));
			Boxes.Add(Wall(-10, Y + DoorHalfWidth, 10, Y + Half));
			Boxes.Add(Wall(-10, Y - DoorHalfWidth, 10, Y + DoorHalfWidth, DoorHeight));
		}
		return Boxes;
	}();
	return All;
}

bool OfficeLayout::HitsWall(const FVector& Point, float Radius)
{
	for (const FBox& Box : Walls())
	{
		if (FMath::SphereAABBIntersection(Point, FMath::Square(double(Radius)), Box))
		{
			return true;
		}
	}
	return false;
}

FVector OfficeLayout::Slide(const FVector& From, const FVector& Delta, float Radius)
{
	// Small steps so a slow frame cannot jump over a wall; one axis at a time so you slide.
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(Delta.Size() / 10.f));
	FVector At = From;
	for (int32 i = 0; i < Steps; ++i)
	{
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			FVector Next = At;
			Next[Axis] += Delta[Axis] / Steps;
			if (!HitsWall(Next, Radius))
			{
				At = Next;
			}
		}
	}
	return At;
}

bool OfficeLayout::CanStand(const FVector& Point)
{
	for (const FBox2D& Box : Blocked())
	{
		if (Box.IsInside(FVector2D(Point)))
		{
			return false;
		}
	}
	return true;
}

TArray<FVector> OfficeLayout::Route(const FVector& From, const FVector& To)
{
	if (ClearLine(From, To))
	{
		return { From, To };
	}
	// Breadth-first search over a floor grid, then cut the corners that are in clear sight.
	const int32 NX = FMath::RoundToInt((BackWall - InspectorBack) / Cell) + 1;
	const int32 NY = FMath::RoundToInt(SideWall * 2 / Cell) + 1;
	auto Place = [NX](int32 Index)
	{
		return FVector(InspectorBack + Cell * (Index % NX), -SideWall + Cell * (Index / NX), 0.f);
	};
	auto Nearest = [&](const FVector& Point)
	{
		int32 Best = INDEX_NONE;
		double BestDistance = TNumericLimits<double>::Max();
		for (int32 i = 0; i < NX * NY; ++i)
		{
			const double Distance = FVector::DistSquared(Place(i), Point);
			if (Distance < BestDistance && CanStand(Place(i)))
			{
				Best = i;
				BestDistance = Distance;
			}
		}
		return Best;
	};
	const int32 Start = Nearest(From);
	const int32 Goal = Nearest(To);

	TArray<int32> Came;
	Came.Init(INDEX_NONE, NX * NY);
	Came[Start] = Start;
	TArray<int32> Open = { Start };
	for (int32 Head = 0; Head < Open.Num() && Came[Goal] == INDEX_NONE; ++Head)
	{
		const int32 Here = Open[Head];
		// Straight neighbours first keeps the paths tidy.
		for (const FIntPoint& Step : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1),
			FIntPoint(1, 1), FIntPoint(1, -1), FIntPoint(-1, 1), FIntPoint(-1, -1) })
		{
			const int32 X = Here % NX + Step.X;
			const int32 Y = Here / NX + Step.Y;
			const int32 Next = Y * NX + X;
			// Diagonal steps must not clip a corner.
			if (X >= 0 && X < NX && Y >= 0 && Y < NY && Came[Next] == INDEX_NONE && CanStand(Place(Next))
				&& ClearLine(Place(Here), Place(Next)))
			{
				Came[Next] = Here;
				Open.Add(Next);
			}
		}
	}

	TArray<FVector> Cells;
	for (int32 i = Goal; Came[Goal] != INDEX_NONE && i != Start; i = Came[i])
	{
		Cells.Insert(Place(i), 0);
	}
	Cells.Insert(Place(Start), 0);
	Cells.Add(To);

	TArray<FVector> Path = { From };
	for (int32 i = 0; i < Cells.Num(); )
	{
		int32 Far = Cells.Num() - 1;
		while (Far > i && !ClearLine(Path.Last(), Cells[Far]))
		{
			--Far;
		}
		Path.Add(Cells[Far]);
		i = Far + 1;
	}
	return Path;
}

int32 OfficeLayout::Pick(const FVector& Eye, const FVector& Direction, const TArray<FVector>& Bodies)
{
	int32 Best = INDEX_NONE;
	double BestAlong = TNumericLimits<double>::Max();
	for (int32 i = 0; i < Bodies.Num(); ++i)
	{
		const FVector Centre = Bodies[i] + FVector(0, 0, 125);
		const double Along = FVector::DotProduct(Centre - Eye, Direction);
		if (Along < 0 || Along >= BestAlong || FVector::Dist(Eye + Direction * Along, Centre) > 95)
		{
			continue;
		}
		bool bHidden = false;
		for (double At = 0; At < Along && !bHidden; At += 8)
		{
			bHidden = HitsWall(Eye + Direction * At, 1.f);
		}
		if (!bHidden)
		{
			Best = i;
			BestAlong = Along;
		}
	}
	return Best;
}
