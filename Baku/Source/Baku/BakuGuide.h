#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuGuide.generated.h"

/** Where am I and how do I get there: district names, metro stations, the GPS route, and name signs on street corners. */
UCLASS()
class ABakuGuide : public AActor
{
	GENERATED_BODY()
public:
	struct FArea { FString Name; FVector At; int32 Kind = 1; };
	struct FStation { FString Name; FVector At; int32 Line = 0, Twin = -1; TArray<FVector> Doors; };
	struct FLine { FString Name; FLinearColor Color; TArray<int32> Stops; };
	struct FHit { FString Name, Kind; FVector At; float Rank = 0; };
	ABakuGuide();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	static ABakuGuide* Get(const UObject* World);
	TArray<FArea> Areas; TArray<FStation> Stations; TArray<FLine> Lines;
	/** The street here, or the nearest one with a name, and the district. */
	FString Street, District;
	const FArea* AreaAt(const FVector& World) const;
	/** The route in world points, starting at the player; empty without a goal. */
	TArray<FVector> Route; bool bGoal = false; FVector Goal; FString GoalName; float Left = 0; FString Hint; int32 Turn = 0; float Arrived = 0;
	void Aim(const FVector& World, const FString& Name); void Drop();
	TArray<FHit> Find(const FString& Text, const FVector& Near) const;
	static FString Plain(const FString& Text);
	/** The font of the game. The canvas draws nothing at all with a font that is not an asset: that once hid every word on the screen. */
	static struct FSlateFontInfo Letters(bool bBold, int32 Size);
private:
	struct FSign { int64 Key = 0; FString Text; FVector At; float Yaw = 0; };
	TArray<int32> Edges; TArray<TArray<int32>> In; float Next = 0, NextSigns = 0, NextRoute = 0; FVector SignsAt = FVector(1e12); TArray<FSign> Shown; TMap<FString, int32> Cells; int32 CellNext = 0; TArray<FString> CellText; bool bDraw = false; bool bWalk = false;
	UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Plates; UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Posts; UPROPERTY() TObjectPtr<class UCanvasRenderTarget2D> Atlas;
	UFUNCTION() void Paint(class UCanvas* Canvas, int32 W, int32 H);
	void Signs(const FVector& Me); bool Plan(const FVector& From, const FVector& Heading); void Follow(const FVector& Me); void Where(const FVector& Me); FVector Heading() const;
};
