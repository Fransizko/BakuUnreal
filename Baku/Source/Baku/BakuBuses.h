#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuBuses.generated.h"

/** The city buses. Every bus of every line has its place at every second of the real clock; only those near the player are drawn. */
UCLASS()
class ABakuBuses : public AActor
{
	GENERATED_BODY()
public:
	ABakuBuses();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	static ABakuBuses* Get(const UObject* World);
	/** Middles of the drawn buses, so that the street cars keep their distance. */
	static TArray<float> Speed; static TArray<FVector> Where; /** Onların duruşu və şirkəti (1 BakuBus, 2 Xaliq Faiqoğlu, 0 digər), Where ilə eyni sırada. */ static TArray<TPair<FQuat, int32>> Which;
	/** Next arrivals at the stop beside this place: "6  Azadlıq prospekti m/st" and seconds to wait. False if there is no stop. */
	bool Arrivals(const FVector& At, FString& Stop, TArray<TPair<FString, int32>>& Next) const;
	/** Seconds since midnight the buses go by. */
	double Clock() const;
private:
	struct FLine { FString Ref, To; int32 Kind = 0; float Length = 0, Total = 0; TArray<FVector2f> P; TArray<float> C; TArray<float> At, When; TArray<FString> Stop; int32 Every = 600, Shift = 0; };
	struct FBus { int32 Line = -1, Run = 0; double S = 0; float V = 0, Side = 3, Spin = 0, Look = 0, Nod = 0, NodV = 0, Push = 0; int32 Edge = -1, Ahead = -1; float Z0 = 1e9, Z1 = 1e9; FVector Mid = FVector::ZeroVector; TObjectPtr<class UStaticMeshComponent> Body; TObjectPtr<class UStaticMeshComponent> Wheel[4]; TObjectPtr<class UBoxComponent> Box; };
	TArray<FLine> Lines; TArray<FBus> Buses; TFuture<TArray<FLine>> Loading; bool bReady = false; float NextLook = 0; double Day0 = 0; TMap<int32, TArray<TObjectPtr<class UTextureRenderTarget2D>>> Signs; UPROPERTY() TArray<TObjectPtr<UObject>> Keep;
	static TArray<FLine> Load(); static double Along(const FLine& L, double Since, bool& bStop); static FVector2f PointAt(const FLine& L, double S); void Dress(FBus& B); class UTextureRenderTarget2D* Sign(const FString& Text, int32 W, int32 H); void Move(FBus& B, float Delta); void Say() const;
};
