#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuParade.generated.h"

/** All cars in rows on a level plate 600 m above the city, for pictures: -BakuParade [-ParadeFar] */
UCLASS()
class ABakuParade : public AActor
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
};
