#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuScatter.generated.h"

/** One kind of tree, lamp or bench, drawn many times. */
UCLASS()
class ABakuScatter : public AActor
{
	GENERATED_BODY()
public:
	ABakuScatter();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Baku") TObjectPtr<class UHierarchicalInstancedStaticMeshComponent> Field;
	UFUNCTION(BlueprintCallable, Category = "Baku") void Fill(class UStaticMesh* Mesh, const TArray<FTransform>& Places, float FarMetres, bool bCollide);
	/** Editor only: puts every surface on a freshly imported mesh in one go, so it is rebuilt at most once. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static bool Dress(class UStaticMesh* Mesh, const TArray<class UMaterialInterface*>& Surfaces, bool bNanite);
	/** Editor only: a lighter shape drawn when the object is smaller than this share of the screen. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static bool AddFar(class UStaticMesh* Mesh, class UStaticMesh* Far, float Screen, class UMaterialInterface* Surface = nullptr);
	/** Editor only: one picture stack from many equal pictures. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static bool Stack(class UTexture2DArray* Into, const TArray<class UTexture2D*>& Pictures);
	/** Editor only: walking and driving use the full mesh, not a simplified one. True when the mesh was changed. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static bool ExactGround(class UStaticMesh* Mesh);
};

/** Walks by itself and checks the ground and the walls. Works only with -BakuWalk. */
UCLASS()
class ABakuWalkTest : public AActor
{
	GENERATED_BODY()
public:
	ABakuWalkTest();
	virtual void Tick(float Delta) override;
private:
	int32 Leg = -1; float Left = 2; FVector From = FVector::ZeroVector; float Sum = 0; int32 Frames = 0; void Ground();
};

/** Takes the nearest parked car, drives it by itself along the street and reports. Works only with -BakuDrive. */
UCLASS()
class ABakuDriveTest : public AActor
{
	GENERATED_BODY()
public:
	ABakuDriveTest() { PrimaryActorTick.bCanEverTick = true; }
	virtual void Tick(float Delta) override;
private:
	UPROPERTY() TObjectPtr<class ABakuCar> Car; TArray<float> Slow; double Rough = 0, High = -1e9, LowZ = 1e9; float WasV = 0; float Fly = 0, T = -3, Top = 0, Tilt = 0, Sum = 0, Dist = 0, Air = 0; int32 Frames = 0, Shot = 0, Goal = -1, Street = -1; FVector Was = FVector::ZeroVector;
};

/** Automatic pictures and speed test. Works only when the game is started with -BakuShots=<file>. */
UCLASS()
class ABakuShots : public AActor
{
	GENERATED_BODY()
public:
	ABakuShots();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
private:
	struct FView { FString Name; FVector Eye, Look; FString Command; bool bGround = false; };
	TArray<FView> Views; int32 At = -1; float Wait = 0, Sum = 0, Worst = 0, Late = 0; FVector Seat = FVector::ZeroVector; bool bLift = false; UPROPERTY() TObjectPtr<class ACameraActor> Cam; int32 Frames = 0; bool bAsked = false; FString Out;
};
