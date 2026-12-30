#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BakuController.generated.h"

/** The Esc menu: quality, time of day, quick travel and leaving the game. */
UCLASS()
class ABakuController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
	bool bMenu = false; int32 Row = 0;
	TArray<FString> Rows() const;
	/** Sets the player down on the pavement nearest to a place. */
	void Travel(const FVector& To);
	virtual void Tick(float Delta) override; virtual void EndPlay(const EEndPlayReason::Type Why) override; void Keep();
	/** Video memory as Windows reports it, MB: used, allowed, moved out to slow memory. */
	static FString Video();
	/** Where the player was when the game was last closed. */
	static bool Last(FVector& Out);
	/** Test bayraqlarından biri ilə açılıb: oyun adi qaydada başlamır, yer yadda saxlanmır. */
	static bool Testing();
private:
	int32 PoolBase = 800, PoolNow = 800; float ScreenBase = 80, ScreenNow = 80, NextLook = 0, Calm = 0, NextKeep = 15; int32 Tight = 0; float SlowFor = 0, FastFor = 0; static int32 Best(double Mb); void Fit();
	int32 Quality = 2; void Menu(); void Up(); void Down(); void Ok(); void Side(int32 D); void Left() { Side(-1); } void Right() { Side(1); } void Apply(bool bSave);
};
