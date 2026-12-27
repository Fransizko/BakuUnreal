#pragma once
#include "CoreMinimal.h"
#include "Misc/Paths.h"

/** Game space of the city: metres, x east, y up, z north. Unreal: X west, Y north, Z up, centimetres. */
namespace Baku
{
	// Pictures and results of the test runs: the Shots folder beside the Unreal project
	inline FString Shots() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../Shots")); }
	inline FVector ToWorld(double X, double Y, double Z) { return FVector(-X * 100, Z * 100, Y * 100); }
	inline FVector ToWorld(const FVector& G) { return ToWorld(G.X, G.Y, G.Z); }
	inline bool Urban(const FVector& W)
    {
        const double X=-W.X*.01, Z=W.Y*.01;
        if(X>=-1800 && X<=1100 && Z>=-4750 && Z<=-950) return false;
        static constexpr double Zones[][4]={
#include "UrbanZones.inl"
        };
        for(const auto& R:Zones)
            if(FMath::Square((X-R[0])/R[2])+FMath::Square((Z-R[1])/R[3])<1.) return true;
        return false;
    }
    inline bool CoreLamp(const FVector& W)
    {
        const double East=-W.X*.01, North=W.Y*.01;
        if(!Urban(W)) return false;
        return (East>-1450 && East<1590 && North<1650) ||
            (East>=1590 && East<3200 && North<1170) ||
            (East>-2480 && East<=-1450 && North>550 && North<1780);
    }
    inline bool StreetZone(const FVector& W) { return W.Y < -475000 || W.Y > -95000 || W.X < -110000 || W.X > 180000; }
	inline FVector ToGame(const FVector& W) { return FVector(-W.X / 100, W.Z / 100, W.Y / 100); }
	/** Direction of a compass heading in degrees (0 north, 90 east). */
	inline FVector Heading(double Degrees) { const double R = FMath::DegreesToRadians(Degrees); return FVector(-FMath::Sin(R), FMath::Cos(R), 0); }
	/** Models look along +Y in Unreal. */
	inline FRotator Facing(const FVector& Dir) { return FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)) - 90, 0); }

	struct FStreet { int32 A, B; float W; bool One; int32 Lanes, Direction; float Speed; FString Name; };
	struct FSignal { int32 Edge; float Back; FVector At; float Heading; int32 Group, Phase; };
	struct FCarModel { FString Id, Name; float Length, Width, Height, AxleF, AxleR, Radius, Track, Weight, Power = 70, Mass = 1400; TCHAR Colors; bool Fine, Room = false; FString Kind; };
	struct FFront { FString Id, Text, Kind, Brand; FVector At, Normal, Door; float Width; int32 Cat; FLinearColor Color;  bool bHome = false; };
	struct FPlace { FString Name; FVector At; };
	/** A square of 480 m: the full pieces drawn near the player, the light version for the distance, and everything that stands in it. */
	struct FThing { int32 Kind; TArray<FVector3f> At; TArray<FVector2f> SizeYaw; };
	struct FBlock { FIntPoint Key; TArray<int32> Far; TArray<FIntVector> Tiles, Fine; TArray<FThing> Things; TArray<int32> Streets, Lots, Signals; TArray<FVector> Posts; };
	constexpr float BlockSize = 480;
	inline FIntPoint BlockOf(const FVector& W) { return FIntPoint(FMath::FloorToInt32(-W.X / 100 / BlockSize), FMath::FloorToInt32(W.Y / 100 / BlockSize)); }

	struct FCity
	{
		TArray<FVector> Nodes; TArray<FStreet> Edges; TArray<TArray<int32>> Out; TArray<FSignal> Signals; TMap<int32, TArray<int32>> SignalsOf;
		TArray<FVector4> Jets; // world place, height in metres in W
		TArray<FVector> Lanterns; TArray<FPlace> Places;
		TArray<FVector> Lots; // world X, Y, heading in Z
		TArray<FVector> Paths; TArray<TArray<int32>> Links; TMap<FIntPoint, TArray<int32>> PathGrid;
		TArray<FString> Kinds, Regions; TArray<FBlock> Blocks; TMap<FIntPoint, int32> BlockAt; const FBlock* Block(const FIntPoint& K) const { const int32* I = BlockAt.Find(K); return I ? &Blocks[*I] : nullptr; }
		TArray<FCarModel> Cars; TMap<FIntPoint, TArray<int32>> FrontGrid; TArray<FFront> Fronts; struct FHome { FVector3f Door; FVector2f Normal; uint8 Cat; }; TArray<FHome> Homes; TMap<FIntPoint, TArray<int32>> HomeGrid; TMap<FIntPoint, TArray<int32>> EdgeGrid;
		int32 PathNear(const FVector& World, float Min, float Max) const;
		/** The street under a place, or null. */
		const FStreet* StreetAt(const FVector& World, float Reach) const;
		const FFront* ShopNear(const FVector& World, float Reach) const; const FFront* HomeFront(int32 Index) const;
		/** The nearest door: of a shop, or of any other building unless only shops are wanted. */
		const FFront* FrontNear(const FVector& World, float Reach, bool bShops = false) const;
	};
	const FCity& City();
	FLinearColor PaintFor(TCHAR Set, FRandomStream& R);
	/** 0 green, 1 yellow, 2 red */
	int32 SignalState(const FSignal& S, double Time);
}
