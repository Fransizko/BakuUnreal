#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuSea.generated.h"

/** Xəzər: kameranın altında sıx, uzaqda seyrək şəbəkə. Dalğanı, şəffaflığı və köpüyü M_BakuWater çəkir (Baku/Scripts/sea.py). Xəritədəki köhnə düz səthi gizlədir. */
UCLASS()
class ABakuSea : public AActor
{
	GENERATED_BODY()
public:
	ABakuSea();
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
private:
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Water;
	UPROPERTY() TObjectPtr<class UStaticMesh> Net;
	/** Kart suyun şeyderini hazırlayana qədər köhnə düz dəniz qalır, yoxsa qarşı sahil göydə asılı görünür. */
	bool bFlat = true; float Shown = 0; void HideFlat();
};
