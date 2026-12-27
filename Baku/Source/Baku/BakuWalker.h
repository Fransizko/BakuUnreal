#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "BakuWalker.generated.h"

/** The player on foot: WASD, mouse, Shift to run, Space to jump. */
UCLASS()
class ABakuWalker : public ACharacter
{
	GENERATED_BODY()
public:
	/** Waits in the air until the street under the feet has come; optionally put down on it. */
	void Hold(bool bToGround);
	ABakuWalker();
	/** Puts the player on the street below or above the starting place, whatever its height. */
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* Input) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<class UCameraComponent> Camera;
	/** Back on foot beside a car. */
	void GetOut(class ABakuCar* Car);
	void GetIn(class ABakuCar* Car);
	/** Oyun maşının içində başlayır: ən yaxın küçənin sağ zolağında. */
	void StartInCar();
	/** Text for the screen: what the E key would do here. */
	FString Prompt; FString Place;
	virtual void Tick(float Delta) override;
private:
	UPROPERTY() TObjectPtr<class USpringArmComponent> Arm; UPROPERTY() TObjectPtr<class UCameraComponent> Back; bool bDrop = false, bHeld = false, bEyes = false; void View(); void MapKey();
	float NextLook = 0; void Use(); void NightKey();
	void Forward(float V);
	void Right(float V);
	void Run();
	void Walk();
};

UCLASS()
class ABakuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ABakuGameMode();
	virtual void BeginPlay() override;
};
