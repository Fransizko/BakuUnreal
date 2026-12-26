#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuCity.h"
#include "BakuRooms.generated.h"

/** The inside of shops, cafes, banks and hotels. One room exists at a time, high above the city; the door takes the player there and back. */
UCLASS()
class ABakuRooms : public AActor
{
	GENERATED_BODY()
public:
	ABakuRooms();
	static ABakuRooms* Get(const UObject* World);
	/** True while the player is inside; Door is the place on the street. */
	static bool Inside(const UObject* World, FVector& Door);
	bool Enter(class ABakuWalker* Who, const Baku::FFront& Front); void Leave(class ABakuWalker* Who);
	bool AtDoor(const FVector& At) const; const Baku::FFront* Now = nullptr;
private:
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Room; UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Lamps; UPROPERTY() TArray<TObjectPtr<class USkeletalMeshComponent>> Folk;
	TSharedPtr<class FJsonObject> Data; FRotator Look = FRotator::ZeroRotator; FString Was;
};
