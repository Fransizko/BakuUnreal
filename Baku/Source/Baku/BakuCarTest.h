#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuCarTest.generated.h"

/** Measures how a car drives on a level plate high above the city: -BakuCarTest [-CarModel=<number>]. Writes Shots/car.txt. */
UCLASS()
class ABakuCarTest : public AActor
{
	GENERATED_BODY()
public:
	ABakuCarTest() { PrimaryActorTick.bCanEverTick = true; }
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
private:
	UPROPERTY() TObjectPtr<class ABakuCar> Car; UPROPERTY() TObjectPtr<class ABakuCar> Other; UPROPERTY() TObjectPtr<class UStaticMesh> Cube; FString Out; FVector Start = FVector::ZeroVector; int32 Phase = -1, To = 99; float T = 0, Wait = 4, Peak = 0, Slip = 0, Tilt = 0, Mark = 0, Sum = 0, Last = 0, Sum2 = 0; int32 N = 0; bool bFlag = false;
	void Next(float Kmh); void Say(const FString& S); void Plate(const FVector& At, const FVector& Size); void Hold(float Kmh);
};

/** Oyunun başlanğıcını yoxlayır: -BakuStartTest. Maşındamı başlayır, yerə düz oturubmu, qaz veriləndə gedirmi. */
UCLASS()
class ABakuStreetShots : public AActor
{
	GENERATED_BODY()
public:
	ABakuStreetShots() { PrimaryActorTick.bCanEverTick = true; }
	virtual void Tick(float Delta) override;
private:
	float T = 0, Wait = 0; int32 K = 0; bool bAsked = false; UPROPERTY() TObjectPtr<class ACameraActor> Cam;
};
UCLASS()
class ABakuStartTest : public AActor
{
	GENERATED_BODY()
public:
	ABakuStartTest() { PrimaryActorTick.bCanEverTick = true; }
	virtual void Tick(float Delta) override;
private:
	float T = 0, Sum = 0; int32 Step = 0, Frames = 0;
};
