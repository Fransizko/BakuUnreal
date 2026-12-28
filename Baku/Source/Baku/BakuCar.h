#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "BakuCar.generated.h"

/** Sürülən maşın. Fizikanı Chaos Vehicles hesablayır (UBakuDrive), bu sinif modeli, kameranı, işıqları və idarəni idarə edir. Aktorun burnu +X-dir, maşın modellərinin burnu isə +Y. */
UCLASS()
class ABakuCar : public APawn
{
	GENERATED_BODY()
public:
	ABakuCar();
	void Setup(int32 Model, const FLinearColor& Color);
	/** Paints one drawn car: colour, plate and clear windows if it has seats inside. */
	static class UMaterialInstanceDynamic* Dress(class UStaticMeshComponent* Body, const FLinearColor& Color, bool bClear, float Plate);
	/** Height of the actor's middle above the road when the car stands on its wheels, in cm. */
	static float Middle(int32 Model);
	/** A car of the street that has just been hit: it rolls on with this speed (cm/s) and brakes by itself. */
	void Roll(const FVector& Velocity);
	bool Resting() const { return Still > 1.5f; }
	/** The last bump, 0 to 1, for the sound; it fades by itself. */
	static float Bump; static bool Horn; int32 Knocks = 0; float Worst = 0;
	virtual void Tick(float Delta) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* Input) override;
	float SpeedKmh() const { return Speed * 3.6f; }
	FVector Nose() const { return GetActorForwardVector(); }
	/** Modelin duruşundan (burun +Y, trafik və küçə bunu verir) maşın aktorunun duruşu (burun +X). */
	static FQuat Stand(const FQuat& Model) { return Model * FQuat(FVector::UpVector, UE_HALF_PI); }
	static FTransform Stand(const FTransform& Model) { return FTransform(Stand(Model.GetRotation()), Model.GetLocation()); }
	const FString& ModelName() const { return Name; }
	/** 0 is reverse, 1 to 5 forward. */
	int32 GearNow() const { return Gear; }
	float RpmNow() const { return Rpm; }
	float Throttle() const { return FMath::Abs(Pedal); }
	/** Testlər üçün: hər təkərin bucağı, sürüşmə bucağı və yükü. */
	FString Tyres() const;
	/** Ən yaxın küçənin sağ zolağına, təkərlərinin üstünə. */
	void ToRoad() { Flip(); }
	/** Oyun başlayanda: şəhər yüklənib avtobuslar yerini tutandan sonra bir də boş yerə keçir. */
	float Fresh = 0;
	float PedalNow() const { return Pedal; }
	bool Handbrake() const { return Hand > .5f; }
	/** ABS indi işləyir. */
	bool Abs() const;
	/** How hard the tyres slide, 0 to 1. */
	float Skid() const { return Sliding; }
	UPROPERTY() TObjectPtr<class ABakuWalker> Driver;
	/** Used by the automatic tests instead of the keyboard. */
	float TestGas = 0, TestSteer = 0; bool bTest = false, TestHand = false, TestBrake = false;
	int32 ModelIndex = 0; FLinearColor Paint;
private:
	friend class ABakuDriveTest;
	friend class ABakuStartTest;
	UPROPERTY() TObjectPtr<class UBoxComponent> Box; UPROPERTY() TObjectPtr<class UBakuDrive> Move; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Body; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Inside; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Tail; UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Wheels;
	UPROPERTY() TObjectPtr<class USpringArmComponent> Arm; UPROPERTY() TObjectPtr<class UCameraComponent> Eye; UPROPERTY() TArray<TObjectPtr<class USpotLightComponent>> Lamps;
	FString Name; float Radius = .34f, Speed = 0, Gas = 0, Steer = 0, Wheel = 0, Spin = 0, OrbitYaw = 0, OrbitPitch = 0, OrbitIdle = 0; bool bHand = false; int32 Cam = 0; float Pull = 0, Sway = 0, LastSpeed = 0; FVector Anchor[4]; float Drop[4] = { 0, 0, 0, 0 }, Turning[4] = { 0, 0, 0, 0 };
	UPROPERTY() TObjectPtr<class UPhysicalMaterial> Smooth; float Mass = 1300, Power = 90000, Base = 2.7f, HalfTrack = .75f, Drag = .5f, Pedal = 0, Hand = 0, Turned = 0, Rpm = 850, Shift = 0, Sliding = 0, Over = 0, Slope = 0, Fov = 78; int32 Gear = 1; double CamYaw = 0;
	bool bLoose = false, bOld = false; float WasSpeed = 0, PushF = 0, PushA = 0, Nod = 0, NodV = 0, Bank = 0, BankV = 0; float Still = 0, SinceHit = 9, HitSpeed = 0; FVector LastV = FVector::ZeroVector; void Calm(float Delta); UFUNCTION() void OnHit(class UPrimitiveComponent* Mine, AActor* Other, class UPrimitiveComponent* OtherPart, FVector Push, const FHitResult& H);
	float DirectionHold = 0, ImpactTime = 0, ImpactClimb = 0;
	bool bBrakeLight = false, bFootBrake = false, bRearView = false;
	void BrakeOn() { bFootBrake = true; }
	void BrakeOff() { bFootBrake = false; }
	void RearOn() { bRearView = true; }
	void RearOff() { bRearView = false; }
	void Force(float Delta); void Gearbox(float Delta); void OnGas(float V) { Gas = V; } void OnSteer(float V) { Steer = V; } void OnYaw(float V); void OnPitch(float V); void HandOn() { bHand = true; } void HandOff() { bHand = false; } void Leave(); void Flip(); bool bLeaving = false; void HornOn() { Horn = true; } void HornOff() { Horn = false; } void View(); void MapKey(); void NightKey(); bool bHeld = false; FVector HeldSpeed = FVector::ZeroVector;
};
