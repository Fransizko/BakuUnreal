#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuTraffic.generated.h"

/** Cars that drive the real streets, cars parked along them, and the traffic lights. Everything is drawn as instances. */
UCLASS()
class ABakuTraffic : public AActor
{
	GENERATED_BODY()
public:
	ABakuTraffic();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	static class UStaticMesh* Mesh(const FString& Name, const TCHAR* Folder = TEXT("Cars"));
	/** 0 day, 1 night; set by ABakuSky */
	static float Night() { return NightNow; }
	static float NightNow;
	/** The closest parked car: name for the prompt, or taken away so that the player can drive it. */
	bool Near(const FVector& At, float Reach, FString& Name);
	bool Take(const FVector& At, float Reach, int32& Model, FLinearColor& Color, FTransform& Where);
	/** Puts a car the player left back into the street furniture is not needed: it stays as it is. */
	int32 Moving() const;
	/** Every moving street car: where it is and half its length in metres. */
	void EachCar(TFunctionRef<void(const FVector&, float)> F) const;
	friend class ABakuBuses;
	/** Street cars that were hit and now obey physics like the player's car. */
	int32 LooseCars() const { return Loose.Num(); } int32 Woken = 0;
	/** Cars parked along the streets of one block, called by ABakuWorld when the block has come or goes. */
	void ParkBlock(int32 Block); void ClearBlock(int32 Block);
	UPROPERTY(EditAnywhere, Category = "Baku") int32 Count = 105;
	/** Hər yolayrıcının yarı eni, m (küçənin ortasındakı nöqtələrdə 0). */
	static TArray<float> NodeHalf;
	/** Şəkil sınağı üçün nümunə maşın: 0 dönmə işığı yanan, 1 əyləc edən, 2 dönən. */
	bool Example(int32 Kind, FTransform& Where) const;
private:
	struct FMover { int32 Model = 0, Edge = -1, Lane = 0, Index = 0; bool bIn = false; float WinkEnd = 0, NextPass = 0, Aside = 0 /* maneəni ötəndə sola çıxma, m */, AsideTill = 0, Waited = 0; float BrakeTime = 0, Zeal = .5f /* 0 sakit, 1 tələsən sürücü */, Rate = 0 /* dönmə, rad/s */, Push = 0 /* sürətlənmə, m/s2 */; TArray<int32, TInlineAllocator<8>> Route /* qarşıdakı küçələr */; int32 Turn = 0 /* -1 sola, 1 sağa dönəcək */, Wink = 0 /* zolaq dəyişəndə yanan işıq */, Signal = 0 /* yanan dönmə işığı */; float Nod = 0, NodV = 0, Lean = 0, LeanV = 0 /* kuzovun yay üstündə hərəkəti */; float Speed = 0, Cruise = 10, Spin = 0, Blocked = 0, Retry = 0; FLinearColor Color = FLinearColor::White; FVector Pos = FVector(0, 0, -1e6); FQuat Rot = FQuat::Identity; FVector Up = FVector::UpVector, Soft = FVector::UpVector; double Road = 1e9; };
	/** Yolda olan hər şey: 0 küçə maşını, 1 oyunçunun maşını, 2 vurulmuş və ya qoyulub gedilmiş maşın, 3 avtobus. Half, Wide: yarı ölçülər, m. */
	struct FThing { FVector Pos, Nose; float Speed, Half, Wide; int32 Kind, Car; }; TArray<FThing> Things; void Look();
	struct FSlot { FVector Pos; FQuat Rot; int32 Model, Index; FLinearColor Color; bool bTaken = false; };
	struct FSet { TObjectPtr<class UInstancedStaticMeshComponent> Body, Wheel; int32 Num = 0; TArray<FTransform> WasBody, WasWheel; };
	struct FParked { TArray<FSlot> Slots; TArray<FSet> Sets; };
	TArray<FMover> Cars; TMap<int32, FParked> Parked; TSet<uint32> Gone; TArray<float> Trim; TArray<FSet> Moves; TArray<int32> Shown; FIntPoint ShownAt = FIntPoint(MAX_int32, 0); FRandomStream Dice;
	UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Keep; UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> Boxes; UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> ParkBoxes; UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Lamps;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> BrakeBars;
    /** Hər maşına 6 işıq: iki arxa, dörd dönmə. */
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Glow; TArray<TPair<FVector, FVector>> LampAt; TArray<FTransform> GlowNow, GlowWas; void Shine(int32 I, const FTransform& T, bool bBrake);
    TArray<FVector> RearGlass;
	UPROPERTY() TArray<TObjectPtr<class ABakuCar>> Loose; TArray<TWeakObjectPtr<class ABakuCar>> Others; float NextOthers = 0; void Wake(); void Report(float Dt); class ABakuCar* Free(int32 Model, const FLinearColor& Color, const FVector& Foot, const FQuat& Rot, const FVector& Velocity);
	float NextBoxes = 0; TArray<int32> LampState;
	FVector Focus() const; FVector PlayerCar() const; FVector LaneAt(int32 Edge, const FVector& At, int32 Lane) const; FVector Gate(int32 Edge, bool bEnd, int32 Lane) const; bool Spawn(int32 I, float Near); int32 Next(int32 Edge); float Closed(int32 Edge, float Remaining, float Speed) const; int32 Pick(bool bBus, float MaxLength);
	FSet MakeSet(int32 Model, bool bParked); void WheelsOf(const FTransform& T, int32 Model, float Spin, TArray<FTransform>& Out, float Steer = 0) const; void Lights(); void Hide(FParked& Pk, FSlot& S); FSlot* Closest(const FVector& At, float Reach, int32* Block = nullptr); static uint32 NameOf(const FVector& P) { return HashCombine(GetTypeHash(FMath::RoundToInt32(P.X / 50)), GetTypeHash(FMath::RoundToInt32(P.Y / 50))); }
};

/** Sun, sky and lamps for day, dusk and night. */
UCLASS()
class ABakuSky : public AActor
{
	GENERATED_BODY()
public:
	ABakuSky();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	/** 0 day, 1 dusk, 2 night */
	void Set(int32 NewPart, bool bNow = false); int32 Part = 0;
	/** 0 günəşli, 1 yağışdan sonra: buludlu səma, yaş yol. */
	void SetWeather(int32 New, bool bSave = true); int32 Weather = 1;
	/** Yolun yaşlığı, 0 quru, 1 yaş: sürüş üçün. */
	static float Wet() { return WetNow; }
	/** Sürətdə bulanıqlıq, 0 yox. */
	void SetBlur(bool b, bool bSave = true); bool bBlur = true;
	/** Eyes get used to the light of a room. */
	void SetInside(bool b, bool bUnderground = false) { bInside = b; bDeep = b && bUnderground; bDirty = true; }
private:
	float Mix = 0; bool bDirty = true, bInside = false, bDeep = false; float NextLamps = 0, Settle = 0, Veil = 0; UPROPERTY() TObjectPtr<class ADirectionalLight> Sun; UPROPERTY() TObjectPtr<class ASkyLight> Sky; float SkyWas = 1; UPROPERTY() TObjectPtr<class APostProcessVolume> Post; UPROPERTY() TObjectPtr<class UMaterialParameterCollection> Mood; UPROPERTY() TArray<TObjectPtr<class USpotLightComponent>> Pool; TArray<FVector> Posts; FIntPoint PostsAt = FIntPoint(MAX_int32, 0);
	void Apply(); void Rain(float D, float N); static float WetNow; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Dome; UPROPERTY() TObjectPtr<class UMaterialParameterCollection> Air; UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Fog; UPROPERTY() TArray<TObjectPtr<class USceneComponent>> Clear; float FogWas[3] = {}; FLinearColor FogHue; bool bShown = false;
};
