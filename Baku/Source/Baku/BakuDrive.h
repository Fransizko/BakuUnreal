#pragma once
#include "CoreMinimal.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "BakuDrive.generated.h"

/** Ön təkər: sükana tabedir. Ölçülər modeldən gəlir (UBakuDrive::Build). */
UCLASS()
class UBakuFrontWheel : public UChaosVehicleWheel
{
	GENERATED_BODY()
public:
	UBakuFrontWheel(const FObjectInitializer& Init);
};

/** Arxa təkər: əl əyləci ona təsir edir. */
UCLASS()
class UBakuRearWheel : public UChaosVehicleWheel
{
	GENERATED_BODY()
public:
	UBakuRearWheel(const FObjectInitializer& Init);
};

/** Chaos Vehicles əsasında sürüş: mühərrik, ötürücü, asqı, təkər tutuşu. Maşının skeleti yoxdur, kök cisim qutudur, burnu +X. */
UCLASS()
class UBakuDrive : public UChaosWheeledVehicleMovementComponent
{
	GENERATED_BODY()
public:
	UBakuDrive(const FObjectInitializer& Init);
	/** Modelin ölçülərini Chaos-a verir və fiziki maşını yaradır. At: təkərlərin sakit vəziyyətdə mərkəzi (sm, qutuya görə): ön sol, ön sağ, arxa sol, arxa sağ. */
	void Build(int32 InModel, const FVector (&At)[4], const FVector& Middle);
	/** Gas və Brake 0..1, Angle ön təkərin bucağı (dərəcə), InGear -1 geri, 1.. irəli. */
	void Drive(float Gas, float Brake, float Angle, bool bHand, int32 InGear);
	int32 Touching() const;
	/** Təkərlərin sürüşməsi, 0..1. */
	float Sliding() const;
	/** Tam qazda növbəti ötürücüyə keçid sürəti, km/saat. */
	float ShiftAt(int32 InGear) const { return Shift[FMath::Clamp(InGear, 0, 5)]; }
	/** ABS və dartı nəzarəti olmayan köhnə maşın. */
	static bool Plain(const FString& Id);
	static constexpr float Lock = 36;
	static constexpr int32 Gears = 5;
protected:
	virtual TUniquePtr<Chaos::FSimpleWheeledVehicle> CreatePhysicsVehicle() override;
	virtual void SetupVehicle(TUniquePtr<Chaos::FSimpleWheeledVehicle>& PVehicle) override;
private:
	bool bPulled = false; int32 Model = -1; float Shift[6] = { 0, 44, 80, 120, 160, 400 };
};
