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
	/** Hamar kənarlı ekran şəkilləri (Generator/Tools/ui_art.ps1). */
	enum EArt { ADial, ARing, APanel, ADot, ARingDot, AMe, APin, ALimit, AGlow, ALine, ArtCount }; UPROPERTY() TArray<TObjectPtr<class UTexture2D>> Art; UPROPERTY() TObjectPtr<class UTexture2D> Ground;
	void Put(class UCanvas* C, int32 I, FVector2D Mid, FVector2D Size, const FLinearColor& K, float Deg = 0); void Plate(class UCanvas* C, float X, float Y, float W, float H, float R, const FLinearColor& K); void Flush(class UCanvas* C, TArray<struct FCanvasUVTri>& L);
	/** Binaların konturları: 240 metrlik xanalar, fayldan lazım olanda oxunur (Generator/Tools/prints.js). */
	TUniquePtr<class IFileHandle> Prints; TArray<int32> PrintAt; int32 PX0 = 0, PZ0 = 0, PNX = 0, PNZ = 0; TMap<int32, TArray<int16>> PrintCells; void Houses(class UCanvas* C, const FView2& V, float W, float H); void Backdrop(class UCanvas* C, const FView2& V, float W, float H);
	/** Böyük xəritədə tutulmuş yerlər: lövhələr, nişanlar və yazılar bir-birinin üstünə düşmür. */ TArray<FBox2D> Taken; bool Claim(const FVector2D& Mid, const FVector2D& Half); FVector2D Room = FVector2D::ZeroVector;
	int32 Limit = 0; float LimitNext = 0; /** Bu küçədə icazə verilən sürət, km/saat; xəritədə yoxdursa 0. */ void Limits(const FVector& At);
	void Dial(const class ABakuCar& Car, float X, float Y);
	void Say(const FString& T, float X, float Y, int32 Size, const FLinearColor& C, bool bCentre = false, bool bBold = true); static float Text(class UCanvas* C, const FString& T, FVector2D At, int32 Px, const FLinearColor& K, bool bCentre, bool bBold = true);
	void Mini(const FVector& At, float Yaw); /** Böyük xəritənin yerini və yaxınlığını onun kənarları ilə məhdudlaşdırır. */ void Bound(); void Reserve(const FView2& V, float W, float H, float K); TSet<FString> Stops; TSet<const void*> Marks; void Full(const FVector& At, float Yaw); void Keys(const FVector& At); void Streets(class UCanvas* C, const FView2& V, float W, float H, float Metres, bool bNames); void Arrow(class UCanvas* C, FVector2D At, float Angle, float Size, const FLinearColor& K); void TurnSign(float X, float Y, float S, int32 Turn);
	UFUNCTION() void PaintSmall(class UCanvas* On, int32 W, int32 H);
};
