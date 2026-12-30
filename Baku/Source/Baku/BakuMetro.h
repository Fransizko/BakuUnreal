#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuMetro.generated.h"

/** The metro: entrances on the streets, a hall for every station, trains in both directions, and the ride to the next station. */
UCLASS()
class ABakuMetro : public AActor
{
	GENERATED_BODY()
public:
	ABakuMetro();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	static ABakuMetro* Get(const UObject* World);
	/** The street door that belongs to where the player is underground; false when he is outside. */
	static bool Below(const UObject* World, FVector& Door);
	/** What E would do here, for the prompt; empty if nothing. Use does it. */
	FString Ask(const FVector& At); bool Use(class ABakuWalker* Who);
	void Out(class ABakuWalker* Who) { Leave(Who, false); }
	int32 Station = -1, Exit = 0; bool bRide = false; FString News; static float Rumble;
	/** For the automatic test. */
	void Enter(class ABakuWalker* Who, int32 NewStation, int32 Door); float TrainStands(int32 Side) const; int32 Built() const { return Doors.Num(); } FVector Home() const;
private:
	struct FDoor { int32 Station, Door; FTransform At; };
	struct FTrain { float T = 0; float Z = 1e6; bool bStands = false; };
	TArray<FDoor> Doors; TMap<int32, TObjectPtr<class UTextureRenderTarget2D>> Boards; float NextDoors = 0, Clock = 0, Way = 0, Speed = 0, Trip = 0, Dwell = 0; int32 Dir = 1, Line = 0, Stop = 0; FTrain Trains[2]; int32 Tried = 0;
	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> DoorParts; UPROPERTY() TArray<TObjectPtr<UObject>> Keep; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Hall; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Coach; UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Cars; UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Leaves; UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Lamps; UPROPERTY() TArray<TObjectPtr<class USkeletalMeshComponent>> Folk; UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Tunnel;
	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Panels; UPROPERTY() TArray<TObjectPtr<class UTextureRenderTarget2D>> Faces; float NextFace = 0; float Since[2] = { 74, 131 }; void Face(float Delta); class UTextureRenderTarget2D* Board(const FString& Text, const FLinearColor& Back, int32 W, int32 H, bool bMetro = false, const FLinearColor& Ink = FLinearColor::White); void Write(); void Tell(const FString& Text); class UTextureRenderTarget2D* Plates(int32 Station); class UTextureRenderTarget2D* Screen(int32 Station); class UTextureRenderTarget2D* Memo(const TArray<FString>& Lines); class UTextureRenderTarget2D* Scheme(int32 Line, int32 At); class UTextureRenderTarget2D* NameBoard(int32 Station); void Dress(class UStaticMeshComponent* C, int32 Station); void Put(int32 Station, int32 Door); void Show(int32 Station); void Ride(class ABakuWalker* Who, int32 Side); void Leave(class ABakuWalker* Who, bool bFar); void Place(class ABakuWalker* Who, const FVector& At, float Yaw); FString Towards(int32 Side) const; int32 NextStop(int32 Side) const; void MoveTrains(float Delta); void Test(float Delta);
};
