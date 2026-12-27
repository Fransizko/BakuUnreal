#pragma once
#include "CoreMinimal.h"
#include "Misc/App.h"
#include "GameFramework/HUD.h"
#include "BakuGuide.h"
#include "BakuHUD.generated.h"

/** Speed, street and district names, prompts, the GPS and the big map with search. */
UCLASS()
class ABakuHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;
	int32 bMap = 0; double OpenedAt = 0; void Map2() { if (FApp::GetCurrentTime() - OpenedAt > .25) Open(!bMap); } void Open(bool b); float Hello = 14;
	/** For the automatic pictures: the map at a place with so many metres across. */
	void Look(const FVector& World, float Metres) { Centre = World; Wide = Metres; }
private:
	struct FView2 { FVector2D Mid; float Scale = 1, Turn = 0; FVector Eye; FVector2D At(const FVector& W) const; };
	UPROPERTY() TObjectPtr<class UTexture2D> Map; UPROPERTY() TObjectPtr<class UCanvasRenderTarget2D> Small; FString Typed; bool bSearch = false; int32 Pick = 0; TArray<ABakuGuide::FHit> Hits; FVector Centre = FVector::ZeroVector; float Wide = 2400, SmallNext = 0; FVector2D Drag = FVector2D::ZeroVector, Down = FVector2D::ZeroVector; bool bDrag = false; TArray<int32> Big; FVector SmallAt; float SmallYaw = 0, SmallWide = 340;
	void Dial(const class ABakuCar& Car, float X, float Y);
	void Say(const FString& T, float X, float Y, int32 Size, const FLinearColor& C, bool bCentre = false, bool bBold = true); static float Text(class UCanvas* C, const FString& T, FVector2D At, int32 Px, const FLinearColor& K, bool bCentre, bool bBold = true);
	void Mini(const FVector& At, float Yaw); /** Böyük xəritənin yerini və yaxınlığını onun kənarları ilə məhdudlaşdırır. */ void Bound(); void Full(const FVector& At, float Yaw); void Keys(const FVector& At); void Streets(class UCanvas* C, const FView2& V, float W, float H, float Metres, bool bNames); void Arrow(class UCanvas* C, FVector2D At, float Angle, float Size, const FLinearColor& K); void TurnSign(float X, float Y, float S, int32 Turn);
	UFUNCTION() void PaintSmall(class UCanvas* On, int32 W, int32 H);
};
