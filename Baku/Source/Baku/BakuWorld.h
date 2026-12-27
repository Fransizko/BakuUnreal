#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuWorld.generated.h"

/** Keeps the city around the player: full blocks nearby, light ones to the horizon. Pieces are read in the background and put in place a few at a time. */
UCLASS()
class ABakuWorld : public AActor
{
	GENERATED_BODY()
public:
	ABakuWorld();
	/** The one of this world, made when it is asked for first. */
	static ABakuWorld* Get(const UObject* World);
	virtual void Tick(float Delta) override;
	/** Brings the surroundings of a place at once; the game waits. For the start and for quick travel. */
	void Rush(const FVector& At);
	/** There is ground to stand on. */
	bool Solid(const FVector& At) const;
	/** Nothing near this place is still on its way. */
	bool Settled(const FVector& At) const;
	/** The height of the ground, without trees and lamps. */
	bool Ground(const FVector& At, FVector& Out) const;
	int32 NearCount = 0, FarCount = 0;
private:
    TSharedPtr<struct FBakuStreetDetail> StreetDetails;
	struct FState { int32 Trim = 0; TSharedPtr<struct FStreamableHandle> TrimHandle; TArray<TWeakObjectPtr<class UPrimitiveComponent>> TrimParts; /* small things: signs, mouldings, railings */ int32 Far = 0, Near = 0; int32 Step = 0; uint64 Placed = 0; TSharedPtr<struct FStreamableHandle> FarHandle, NearHandle; TArray<TWeakObjectPtr<class UPrimitiveComponent>> FarParts, NearParts, Things; };
	TMap<int32, FState> States; float Next = 0; bool bRush = false;
	FVector Focus() const; double Away(int32 Block, const FVector& At) const; void Want(const FVector& At); void Work(double Seconds); bool NearStep(int32 Block, FState& S); void PutFar(int32 Block, FState& S); void DropNear(int32 Block, FState& S); void DropFar(FState& S); void DropTrim(FState& S); void DoTrim(int32 Index, FState& S, double Metres); void Ask(int32 Block, FState& S, bool bFar);
	class UStaticMeshComponent* Put(class UStaticMesh* M, const FVector& At, bool bSolid);
};
