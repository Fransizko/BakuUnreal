#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuSound.generated.h"

/** Engine, steps, wind and sea, made on the fly: no recorded files are needed. */
UCLASS()
class ABakuSound : public AActor
{
	GENERATED_BODY()
public:
	ABakuSound();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
private:
	UPROPERTY() TObjectPtr<class USoundWaveProcedural> Wave; UPROPERTY() TObjectPtr<class UAudioComponent> Out; FRandomStream R;
	float Phase = 0, Rpm = 800, Low = 0, Low2 = 0, Sea = 0, SeaT = 0, Step = 1, StepT = 0, Hum = 0, Vol = 0, SkidP = 0, HornT = 9, HornF = 420; int32 Gear = 1; TArray<uint8> Bytes;
};
