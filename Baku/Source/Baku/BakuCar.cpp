#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuBuses.h"
#include "BakuDrive.h"
#include "BakuLanes.h"
#include "BakuTraffic.h"
#include "BakuWalker.h"
#include "BakuHUD.h"
#include "BakuWorld.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

float ABakuCar::Bump = 0;
void ABakuCar::Roll(const FVector& Velocity) { bLoose = true; LastV = Velocity; Box->SetPhysicsLinearVelocity(Velocity); }
float ABakuCar::Middle(int32 Model) { const auto& M = Baku::City().Cars[Model]; return (M.Radius * 1.15f + M.Height * .92f) * 50; }
ABakuCar::ABakuCar()
{
	PrimaryActorTick.bCanEverTick = true; Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box")); RootComponent = Box; Box->SetSimulatePhysics(true); Box->SetCollisionProfileName(TEXT("PhysicsActor")); Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); Box->BodyInstance.bUseCCD = true; Box->SetNotifyRigidBodyCollision(true);
	// the wheels of one car must never take another car for the road: that threw cars into the air
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Move = CreateDefaultSubobject<UBakuDrive>(TEXT("Drive")); Move->SetUpdatedComponent(Box);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body")); Body->SetupAttachment(Box); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Inside = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Inside")); Inside->SetupAttachment(Body); Inside->SetCollisionEnabled(ECollisionEnabled::NoCollision); Inside->SetCastShadow(false);
	for (int32 I = 0; I < 4; I++) { auto* W = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), I)); W->SetupAttachment(Box); W->SetCollisionEnabled(ECollisionEnabled::NoCollision); Wheels.Add(W); }
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm")); Arm->SetupAttachment(Box); Arm->SetUsingAbsoluteRotation(true); Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 20; Arm->bUseCameraLagSubstepping = true; Arm->CameraLagMaxDistance = 90; Arm->TargetArmLength = 580; Arm->ProbeSize = 16; Arm->SocketOffset = FVector(0, 0, 62);
	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye")); Eye->SetupAttachment(Arm); Eye->SetFieldOfView(80);
	for (int32 I = 0; I < 2; I++) { auto* L = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("Lamp%d"), I)); L->SetupAttachment(Box); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetOuterConeAngle(32); L->SetInnerConeAngle(8); L->SetAttenuationRadius(6500); L->SetLightColor(FLinearColor(1, .93f, .8f)); L->SetCastShadows(I == 0); Lamps.Add(L); }
}
UMaterialInstanceDynamic* ABakuCar::Dress(UStaticMeshComponent* Body, const FLinearColor& Color, bool bClear, float Plate)
{
	UMaterialInstanceDynamic* Red = nullptr; const auto Names = Body->GetMaterialSlotNames(); static TWeakObjectPtr<UMaterialInterface> Glass; if (!Glass.IsValid()) Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_AutoGlassClear.M_AutoGlassClear"));
	for (int32 I = 0; I < Names.Num(); I++)
	{
		const FString N = Names[I].ToString(); if (N == TEXT("A_solid") || N.EndsWith(TEXT("glow"))) continue; if (N == TEXT("A_glass")) { if (bClear && Glass.IsValid()) Body->SetMaterial(I, Glass.Get()); continue; } if (!N.StartsWith(TEXT("A_")) && !N.Contains(TEXT("paint"))) continue;
		auto* D = Body->CreateDynamicMaterialInstance(I); if (!D) continue; D->SetVectorParameterValue(TEXT("Color"), Color); D->SetScalarParameterValue(TEXT("UseInstance"), 0); if (N == TEXT("A_plate")) D->SetScalarParameterValue(TEXT("Cell"), Plate); if (N == TEXT("A_tail")) Red = D;
	}
	return Red;
}
void ABakuCar::Setup(int32 Model, const FLinearColor& Color)
{
	const auto& M = Baku::City().Cars[Model]; ModelIndex = Model; Paint = Color; Name = M.Name; Radius = M.Radius; const float Low = M.Radius * 1.15f, High = M.Height * .92f; const float Mid = (Low + High) / 2;
	Box->SetBoxExtent(FVector(M.Length * 49, M.Width * 48.5f, (High - Low) * 50)); Body->SetRelativeLocationAndRotation(FVector(0, 0, -Mid * 100), FRotator(0, -90, 0)); Body->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Car_") + M.Id)); auto* W = ABakuTraffic::Mesh(TEXT("Wheel_") + M.Id);
	if (M.Room) Inside->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Room_") + M.Id)); Tail = Dress(Body, Color, M.Room, FMath::Frac(FMath::Abs(GetActorLocation().X * .137f + GetActorLocation().Y * .071f)));
	// ön sol, ön sağ, arxa sol, arxa sağ; sakit duranda təkərin mərkəzi
	for (int32 I = 0; I < 4; I++) { const bool bLeft = I % 2 == 0; Wheels[I]->SetStaticMesh(W); Anchor[I] = FVector((I < 2 ? M.AxleF : M.AxleR) * 100, (bLeft ? -1 : 1) * M.Track * 100, (M.Radius - Mid) * 100); }
	// weight from the size, engine from the kind of car (kilowatts per tonne)
	bOld = UBakuDrive::Plain(M.Id); Mass = M.Mass; const float PerTonne = M.Power; Power = Mass * PerTonne; Base = M.AxleF - M.AxleR; HalfTrack = M.Track; Drag = .19f * M.Width * M.Height;
	Smooth = NewObject<UPhysicalMaterial>(this); Smooth->Friction = .12f; Smooth->Restitution = .08f; Smooth->bOverrideFrictionCombineMode = true; Smooth->FrictionCombineMode = EFrictionCombineMode::Min; Box->SetPhysMaterialOverride(Smooth);
	Box->SetMassOverrideInKg(NAME_None, Mass, true); Box->BodyInstance.SetMaxDepenetrationVelocity(120); Box->SetPhysicsMaxAngularVelocityInDegrees(420); Box->OnComponentHit.AddUniqueDynamic(this, &ABakuCar::OnHit); Box->SetLinearDamping(0); Box->SetAngularDamping(.12f);
	// ağırlıq mərkəzi oxların arasındadır: yükün 54 %-i öndə, hündürlüyü təkərin yarıdan bir az yuxarısı
	Move->Build(Model, Anchor, FVector((M.AxleR + (M.AxleF - M.AxleR) * .54f) * 100, 0, (M.Radius * 1.3f - Mid) * 100));
	for (int32 I = 0; I < 2; I++) { Lamps[I]->SetRelativeLocation(FVector(M.Length * 50 + 4, (I ? 1 : -1) * M.Width * 34, (.62f - Mid) * 100)); Lamps[I]->SetRelativeRotation(FRotator(-4, 0, 0)); }
	Arm->TargetArmLength = 375 + M.Length * 62; Arm->SetRelativeLocation(FVector(0, 0, 40)); OrbitPitch = -9; CamYaw = GetActorRotation().Yaw; Arm->SetWorldRotation(FRotator(-12, GetActorRotation().Yaw, 0));
}
void ABakuCar::OnHit(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, FVector Push, const FHitResult& H)
{
	// Yanal zərbədə əvvəlki yoxuş sürətini saxla. Hər təmas yeni sıçrayış yaratmasın.
	if (Other && Other->IsA<ABakuCar>() && FMath::Abs(H.ImpactNormal.Z) < .65)
	{
		if (ImpactTime <= 0) ImpactClimb = FMath::Max(0.f, (float)LastV.Z);
		ImpactTime = .32f;
	}
	const float Dv = Push.Size() / FMath::Max(Mass, 1.f) / 100; const FVector O = Other ? Other->GetVelocity() : FVector::ZeroVector; SinceHit = 0; HitSpeed = FMath::Max3(HitSpeed, (float)LastV.Size2D(), (float)O.Size2D()); if (Dv > 1.2f) { Worst = FMath::Max(Worst, Dv); if (IsPlayerControlled() || bTest) { Knocks++; if (bTest) { const FVector Q = GetActorLocation(); UE_LOG(LogTemp, Display, TEXT("BAKU hit %s / %s at %.1f, %.1f, %.1f m/s"), *GetNameSafe(Other), *GetNameSafe(OtherComp), -Q.X / 100, Q.Y / 100, Dv); } Bump = FMath::Max(Bump, FMath::Clamp(Dv / 9, .12f, 1.f)); } }
}
// A crash may push, turn and stop a car, but it never throws it up or makes it faster than the two cars were.
void ABakuCar::Calm(float Dt)
{
	SinceHit += Dt; FVector V = Box->GetPhysicsLinearVelocity(); const FVector Old = V;
	if (ImpactTime > 0)
	{
		ImpactTime -= Dt;
		const double RoadClimb = FMath::Max(0., FVector::DotProduct(V, Nose()) * Nose().Z);
		V.Z = FMath::Min(V.Z, FMath::Max((double)ImpactClimb, RoadClimb) + 65.);
	}
	if (SinceHit < .3f) { V.Z = FMath::Min(V.Z, LastV.Z + 90 + 981 * Dt * 3); const double S = V.Size2D(), Most = HitSpeed + 150; if (S > Most) { V.X *= Most / S; V.Y *= Most / S; } FVector W = Box->GetPhysicsAngularVelocityInRadians(); const FVector Up = GetActorUpVector(); const double Turn = FMath::Clamp(FVector::DotProduct(W, Up), -5., 5.); FVector Tip = W - Up * FVector::DotProduct(W, Up); if (Tip.Size() > 1.6) Tip = Tip.GetSafeNormal() * 1.6; const FVector N = Up * Turn + Tip; if (!N.Equals(W, .01)) Box->SetPhysicsAngularVelocityInRadians(N); } else HitSpeed = 0;
	V.Z = FMath::Min(V.Z, 260 + .5 * V.Size2D()); if (!V.Equals(Old, .5)) Box->SetPhysicsLinearVelocity(V); LastV = V; Still = V.SizeSquared() < 400 ? Still + Dt : 0;
}
void ABakuCar::Gearbox(float Dt)
{
	// tam qazda mühərrikin gücü bitəndə, sakit sürəndə isə xeyli tez növbəti ötürücüyə keçir; qaza basanda bir pillə enir
	const float V = FMath::Abs(Speed) * 3.6f, Hard = FMath::Clamp((Pedal - .25f) / .6f, 0.f, 1.f); Shift = FMath::Max(0.f, Shift - Dt);
	if (Gear > 0 && Shift <= 0)
	{
		if (Gear < UBakuDrive::Gears && V > Move->ShiftAt(Gear) * FMath::Lerp(.5f, .985f, Hard)) { Gear++; Shift = .5f; }
		else if (Gear > 1 && V < Move->ShiftAt(Gear - 1) * FMath::Lerp(.36f, .72f, Hard)) { Gear--; Shift = .35f; }
	}
	Rpm = FMath::Clamp(FMath::Max(Move->GetEngineRotationSpeed(), 850.f), 850.f, 6600.f);
}
FString ABakuCar::Tyres() const { FString S = TEXT("   tyres (steer/slip/load):"); for (int32 I = 0; I < Move->Wheels.Num(); I++) S += FString::Printf(TEXT("  %.1f/%.1f/%.0f"), Move->Wheels[I]->GetSteerAngle(), FMath::RadiansToDegrees(Move->GetWheelState(I).SlipAngle), Move->GetWheelState(I).SpringForce / 100); S += FString::Printf(TEXT("  asked %.1f, awake %d, real gear %d, wheels down %d, physics %d, held %d, throttle %.2f brake %.2f"), Wheel, Box->RigidBodyIsAwake(), Move->GetCurrentGear(), Move->Touching(), Box->IsSimulatingPhysics(), bHeld, Move->GetThrottleInput(), Move->GetBrakeInput());
	TArray<FOverlapResult> O; FCollisionQueryParams Ask(NAME_None, false, this); GetWorld()->OverlapMultiByChannel(O, GetActorLocation(), GetActorQuat(), ECC_PhysicsBody, FCollisionShape::MakeBox(Box->GetScaledBoxExtent() + FVector(6)), Ask); for (const auto& Q : O) S += TEXT(" | ") + GetNameSafe(Q.GetActor()) + TEXT("/") + GetNameSafe(Q.GetComponent()); return S; }
// Pedallar və sükan. Qüvvələrin hamısını Chaos hesablayır.
void ABakuCar::Force(float Dt)
{
	const FVector Up = GetActorUpVector(), Vel = Box->GetPhysicsLinearVelocity() / 100, Spinning = Box->GetPhysicsAngularVelocityInRadians(); Speed = FVector::DotProduct(Vel, Nose()); const float V = FMath::Abs(Speed);
	const bool bDriven = bTest || IsPlayerControlled();
	if (bLeaving && (!bDriven || Gas * Speed > .1f)) bLeaving = false;
	const bool bStop = bLeaving || (bTest ? TestBrake : bDriven && bFootBrake);
	const float G = bDriven && !bStop ? FMath::Clamp(bTest ? TestGas : Gas, -1.f, 1.f) : 0.f;
	const float S = bDriven ? FMath::Clamp(bTest ? TestSteer : Steer, -1.f, 1.f) : 0.f;
	Hand = bDriven && (bTest ? TestHand : bHand) ? 1.f : 0.f;
	// Əyləc qazı dərhal kəsir. İstiqamət dəyişəndə əvvəlki pedalın qalığı saxlanmır.
	if (bStop || !bDriven || Pedal * G < 0) Pedal = 0;
	const float Rate = FMath::Abs(G) < FMath::Abs(Pedal) ? 14.f : G * Speed < 0 ? 12.f : 7.f;
	Pedal = FMath::FInterpConstantTo(Pedal, G, Dt, Rate);

	// Sürətli yolda kiçik sükan hərəkətlərinə həssaslığı azaldırıq.
	const float Fast = FMath::SmoothStep(12.f, 34.f, V);
	const bool bCenter = FMath::Abs(S) < .05f || S * Turned < 0;
	const float SteerRate = bCenter ? FMath::Lerp(9.f, 7.f, Fast) : FMath::Lerp(5.5f, 2.65f, Fast);
	Turned = FMath::FInterpConstantTo(Turned, S, Dt, SteerRate);
	const float Drift = V > 3 ? FMath::RadiansToDegrees(FMath::Atan2((float)FVector::DotProduct(Vel, GetActorRightVector()), V)) : 0;
	const float Lateral = FMath::Lerp(13.f, Mass > 6000 ? 6.f : 9.5f, Fast);
	float Limit = FMath::RadiansToDegrees(FMath::Atan(Base * Lateral / FMath::Max(V * V, 1.f)));
	Limit += FMath::Lerp(3.2f, 1.45f, FMath::Clamp(V / 38, 0.f, 1.f));
	if (Turned * Drift > 0) Limit += FMath::Abs(Drift);
	const float Curve = FMath::Lerp(.25f, .52f, Fast);
	Wheel = Turned * (1 - Curve + Curve * FMath::Abs(Turned)) * FMath::Min(UBakuDrive::Lock, Limit);

	float Go = 0, Halt = 0;
	const bool bReverse = G < -.02f;
	const bool bChange = FMath::Abs(G) > .02f && bReverse != (Gear == 0);
	// S ilə dayananda qısa fasilə təsadüfən geri getməyin qarşısını alır.
	if (!bChange || V > .45f || Hand > .5f) DirectionHold = 0;
	else DirectionHold += Dt;
	if (!bDriven) Halt = bLoose ? .42f : 1.f;
	else if (bStop) Halt = 1;
	else if (bChange && DirectionHold < (bReverse ? .26f : .12f))
	{
		Halt = V < .8f ? 1.f : FMath::Abs(Pedal);
	}
	else if (FMath::Abs(G) > .02f)
	{
		if (bChange) { Gear = bReverse ? 0 : 1; Shift = 0; Pedal = 0; }
		if (Pedal * Speed < 0 && V > .45f) Halt = FMath::Abs(Pedal);
		else Go = FMath::Abs(Pedal) * (Gear == 0 ? FMath::Clamp(1.2f - V / 11, 0.f, 1.f) : 1.f);
	}
	else if (V < .8f) Halt = 1;
	else if (Pedal * Speed < 0) Halt = FMath::Abs(Pedal);
	else Go = FMath::Abs(Pedal);
	bBrakeLight = bDriven && (bStop || Hand > .5f || (Halt > .02f && FMath::Abs(G) > .02f));
	if (Gear > 1 && V < 1.f) { Gear = 1; Shift = 0; }
	Gearbox(Dt); Move->Drive(Go, Halt, Wheel, Hand > .5f, Gear ? Gear : -1);
	{
		const float Fore = FMath::Clamp((Speed - WasSpeed) / FMath::Max(Dt, .004f), -14.f, 10.f), Across = FMath::Clamp(Speed * (float)FVector::DotProduct(Spinning, Up), -14.f, 14.f); WasSpeed = Speed; PushF = FMath::FInterpTo(PushF, Fore, Dt, 8); PushA = FMath::FInterpTo(PushA, Across, Dt, 8);
		NodV += (90 * (PushF * .17f - Nod) - 7 * NodV) * Dt; Nod += NodV * Dt; BankV += (90 * (PushA * .24f - Bank) - 7 * BankV) * Dt; Bank += BankV * Dt; Body->SetRelativeRotation(FQuat(FRotator(0, -90, 0)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(FMath::Clamp(Nod, -2.5f, 2.f))) * FQuat(FVector::RightVector, FMath::DegreesToRadians(FMath::Clamp(Bank, -3.5f, 3.5f))));
	}
	const int32 Touch = Move->Touching(); Sliding = FMath::FInterpTo(Sliding, Move->Sliding(), Dt, 9);
	for (int32 I = 0; I < 4 && I < Move->Wheels.Num(); I++) if (const auto* W = Move->Wheels[I].Get())
	{
		// təkərin şəkli: asqının gedişi, sükan bucağı və fırlanması Chaos-dan gəlir
		const bool bLeft = I % 2 == 0; Drop[I] = FMath::FInterpTo(Drop[I], FMath::Clamp(W->GetSuspensionOffset(), -13.f, 11.f), Dt, 22); Wheels[I]->SetRelativeLocation(Anchor[I] + FVector(0, 0, Drop[I])); Turning[I] = FMath::Fmod(Turning[I] + FMath::DegreesToRadians(W->GetRotationAngularVelocity()) * Dt, UE_TWO_PI);
		Wheels[I]->SetRelativeRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(I < 2 ? Wheel : 0) - UE_HALF_PI) * FQuat(FVector::ForwardVector, -Turning[I]) * FQuat(FVector::UpVector, bLeft ? UE_PI : 0));
	}
	// dayanıqlıq nəzarəti: arxa sürüşəndə, yəni maşın sükanın göstərdiyindən çox fırlananda onu sakitləşdirir. Köhnə maşınlarda zəifdir, əl əyləcində söndürülür.
	if (Touch >= 3 && V > 4) { const float Is = FVector::DotProduct(Spinning, Up), Most = Lateral / V, Aim = FMath::Clamp(Speed * FMath::Tan(FMath::DegreesToRadians(Wheel)) / (Base * (1 + V * V / 1500)), -Most, Most), Over2 = FMath::Abs(Is - Aim) - .1f; const float Heavy = Mass * (Base * Base * 2.6f + HalfTrack * HalfTrack * 5) / 12 * 10000;
		// sükanı çevirən kimi maşın dönməyə başlasın: çatmayan fırlanmanı əlavə edir, sürüşəndə qarışmır
		if (Hand < .5f && Is * Aim >= 0 && FMath::Abs(Is) < FMath::Abs(Aim) && FMath::Abs(Drift) < 9) Box->AddTorqueInRadians(Up * (Aim - Is) * Heavy * (Mass > 6000 ? 1.5f : 4.5f));
		if (Over2 > 0 && (Is * Aim <= 0 || FMath::Abs(Is) > FMath::Abs(Aim)) && Hand < .5f) Box->AddTorqueInRadians(Up * FMath::Sign(Aim - Is) * Over2 * Mass * (Base * Base * 2.6f + HalfTrack * HalfTrack * 5) / 12 * (bOld ? 3.f : 7.f) * 10000); }
	// havada burnunu yerə paralel saxlayır
	if (Touch == 0 && V > 2) { const float Inertia = Mass * (Base * Base * 2.6f + HalfTrack * HalfTrack * 5) / 12; const FVector Lean = FVector::CrossProduct(Up, FVector::UpVector); Box->AddTorqueInRadians((Lean * 2.2f - (Spinning - Up * FVector::DotProduct(Spinning, Up)) * 1.6f) * Inertia * 10000); }
	if (bLeaving && V < 1.5f) { Leave(); return; } Over = Up.Z < .35f && Vel.Size() < 1.5f ? Over + Dt : 0; if (Over > 2) { Over = 0; Flip(); }
}
void ABakuCar::Tick(float Delta)
{
	Super::Tick(Delta); if (auto* G = ABakuWorld::Get(this); G && GetActorLocation().Z < 80000) { const bool bOk = G->Solid(GetActorLocation()); if (!bOk && !bHeld) { bHeld = true; HeldSpeed = Box->GetPhysicsLinearVelocity(); Box->SetSimulatePhysics(false); } else if (bOk && bHeld) { bHeld = false; Box->SetSimulatePhysics(true); Box->SetPhysicsLinearVelocity(HeldSpeed); } if (bOk && Fresh > 0 && (Fresh -= Delta) <= 0) Flip(); if (bHeld) return; } if (IsPlayerControlled()) bLoose = false; Calm(FMath::Clamp(Delta, .004f, .05f)); Force(FMath::Clamp(Delta, .004f, .033f)); OrbitIdle += Delta; if (OrbitIdle > 1.6f && FMath::Abs(Speed) > 2) OrbitYaw = FMath::FInterpTo(OrbitYaw, 0, Delta, 2.2f);
	// the camera looks where the car goes: a little into the turn, along the slope, wider at speed
	const FVector N = Nose(); const float V = FMath::Abs(Speed), Yaw = FMath::RadiansToDegrees(FMath::Atan2(N.Y, N.X)); Slope = FMath::FInterpTo(Slope, FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp((float)N.Z, -1.f, 1.f))), Delta, 3); Fov = FMath::FInterpTo(Fov, 73 + 17 * FMath::Clamp((V - 6) / 36, 0.f, 1.f), Delta, 2.5f); Eye->SetFieldOfView(Fov);
	// sürətlənəndə kamera bir az geri qalır, əyləcdə yaxınlaşır; döngədə içəri tərəfə baxır
	{ const float Push = Delta > .001f ? FMath::Clamp((Speed - LastSpeed) / Delta, -12.f, 9.f) : 0; LastSpeed = Speed; Pull = FMath::FInterpTo(Pull, Push, Delta, 2.6f); Sway = FMath::FInterpTo(Sway, Turned * 5 * FMath::Clamp(V / 12, 0.f, 1.f), Delta, 2.2f); if (Cam < 2) { const auto& M = Baku::City().Cars[ModelIndex]; Arm->TargetArmLength = ((Cam ? 640 : 385) + M.Length * (Cam ? 90 : 60)) * (1 + .1f * FMath::Clamp(V / 40, 0.f, 1.f)) + Pull * 5; } }
	if (Cam < 2) { const float Follow = OrbitIdle < .3f ? 22 : FMath::Lerp(4.f, 8.5f, FMath::Clamp(V / 18, 0.f, 1.f)); CamYaw += FMath::FindDeltaAngleDegrees(CamYaw, (double)(Yaw + OrbitYaw + (OrbitIdle > 1.6f ? Sway : 0))) * (1 - FMath::Exp(-Follow * Delta)); const float Pitch = FMath::FInterpTo(Arm->GetComponentRotation().Pitch, OrbitPitch + Slope * .75f, Delta, OrbitIdle < .3f ? 22 : 5); Arm->SetWorldRotation(FRotator(Pitch, CamYaw, 0)); }
	else { CamYaw = Yaw + OrbitYaw; Arm->SetWorldRotation(FRotator(Slope + OrbitPitch + 10, CamYaw, 0)); }
	if (bRearView && IsPlayerControlled())
	{
		// Kapotdan arxaya baxanda salon kameranın qarşısını kəsməsin.
		if (Cam == 2) Arm->SetRelativeLocation(FVector(-Baku::City().Cars[ModelIndex].Length * 51, 0, 65));
		Arm->SetWorldRotation(FRotator(Cam == 2 ? -6.f : -9.f, Yaw + 180.f, 0));
	}
	else if (Cam == 2)
	{
		const auto& M = Baku::City().Cars[ModelIndex];
		Arm->SetRelativeLocation(FVector(M.Length * 22, 0, M.Height * 26));
	}
	if (Tail) Tail->SetScalarParameterValue(TEXT("Brake"), bBrakeLight ? 1 : 0);
	const float Night = ABakuTraffic::Night(); for (auto& L : Lamps) L->SetIntensity(Night > .3f && IsPlayerControlled() ? 900 * Night : 0);
}
void ABakuCar::OnYaw(float V) { if (V) { OrbitYaw = FMath::UnwindDegrees(OrbitYaw + V * 1.6f); OrbitIdle = 0; } }
void ABakuCar::OnPitch(float V) { if (V) { OrbitPitch = FMath::Clamp(OrbitPitch + V * 1.2f, -55.f, 14.f); OrbitIdle = 0; } }
bool ABakuCar::Abs() const { for (int32 I = 0; I < Move->Wheels.Num(); I++) if (Move->GetWheelState(I).bABSActivated) return FMath::Abs(Speed) > 2; return false; }
void ABakuCar::View() { Cam = (Cam + 1) % 3; const bool bHood = Cam == 2; const auto& M = Baku::City().Cars[ModelIndex]; Arm->TargetArmLength = bHood ? 0 : 330 + M.Length * 62; Arm->SocketOffset = bHood ? FVector::ZeroVector : FVector(0, 0, 62); Arm->SetRelativeLocation(bHood ? FVector(M.Length * 22, 0, M.Height * 26) : FVector(0, 0, 40)); Arm->bEnableCameraLag = !bHood; }
// R: maşını təkərlərinin üstünə, ən yaxın küçənin sağ zolağında boş yerə qoyur. Avtobus və ya maşın olan yer seçilmir.
void ABakuCar::Flip()
{
	const auto& C = Baku::City(); const FVector P = GetActorLocation(); FVector To = P + FVector(0, 0, 120); double Yaw = GetActorRotation().Yaw, Best = 1e18; const FIntPoint K(FMath::FloorToInt32(P.X / 6000), FMath::FloorToInt32(P.Y / 6000)); const float Mine = C.Cars[ModelIndex].Length * 50;
	TArray<TPair<FVector, float>> Near; for (const FVector& B : ABakuBuses::Where) if (FVector::DistSquared2D(B, P) < 4e8) Near.Emplace(B, 720.f); if (auto* T = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass()))) T->EachCar([&](const FVector& Q, float Half) { if (FVector::DistSquared2D(Q, P) < 4e8) Near.Emplace(Q, Half * 100 + 60); }); for (TActorIterator<ABakuCar> I(GetWorld()); I; ++I) if (*I != this) Near.Emplace(I->GetActorLocation(), 260.f);
	for (int32 X = -2; X <= 2; X++) for (int32 Y = -2; Y <= 2; Y++) if (const auto* L = C.EdgeGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *L)
	{
		const auto& E = C.Edges[I]; if (E.W < 5) continue; const FVector A = C.Nodes[E.A], B = C.Nodes[E.B]; const double Long = FVector::Dist2D(A, B); if (Long < 300) continue; const FVector D = (B - A).GetSafeNormal(), Foot = FMath::ClosestPointOnSegment(P, A, B); const double At = FVector::Dist2D(A, Foot);
		for (int32 S = -8; S <= 8; S++)
		{
			const double U = At + S * 650; if (U < 0 || U > Long) continue; const FVector Q = A + (B - A) * (U / Long) + FVector(-D.Y, D.X, 0) * (ABakuLanes::Bus(I) ? ABakuLanes::Offset(I, 0) * 100 : FMath::Min(E.W * 22.f, 300.f)); const double Cost = FVector::Dist(P, Q) + (FVector::DotProduct(D, Nose()) < 0 ? 400 : 0); if (Cost >= Best || Cost > 14000) continue;
			bool bFree = true; for (const auto& O : Near) if (FVector::DistSquared2D(O.Key, Q) < FMath::Square(O.Value + Mine)) { bFree = false; break; } if (bFree) { Best = Cost; To = Q + FVector(0, 0, Middle(ModelIndex) + 30); Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
		}
	}
	CamYaw = Yaw; OrbitYaw = 0; Pedal = Turned = Wheel = Shift = DirectionHold = 0;
	Speed = LastSpeed = WasSpeed = Pull = Sway = ImpactTime = 0;
	bLeaving = false; Gear = 1; SetActorLocationAndRotation(To, FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics); Box->SetPhysicsLinearVelocity(FVector::ZeroVector); Box->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector); LastV = FVector::ZeroVector;
}
// E on the move: the car brakes by itself and the driver gets out when it has nearly stopped; the pedals cancel it
bool ABakuCar::Horn = false;
void ABakuCar::Leave() { if (Driver && FMath::Abs(Speed) >= 1.5f) { bLeaving = !bLeaving; return; } bLeaving = bHand = bFootBrake = bRearView = false; Gas = Steer = Pedal = DirectionHold = 0; Horn = false; if (Driver) { auto* D = Driver.Get(); Driver = nullptr; D->GetOut(this); } }
void ABakuCar::MapKey() { if (auto* PC = Cast<APlayerController>(GetController())) if (auto* H = PC->GetHUD<ABakuHUD>()) H->Map2(); }
void ABakuCar::NightKey() { if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) S->Set((S->Part + 1) % 3); }
void ABakuCar::SetupPlayerInputComponent(UInputComponent* In)
{
	In->BindAction(TEXT("CarBrake"), IE_Pressed, this, &ABakuCar::BrakeOn);
	In->BindAction(TEXT("CarBrake"), IE_Released, this, &ABakuCar::BrakeOff);
	In->BindAction(TEXT("CarRear"), IE_Pressed, this, &ABakuCar::RearOn);
	In->BindAction(TEXT("CarRear"), IE_Released, this, &ABakuCar::RearOff);
	In->BindAxis(TEXT("CarPedal"), this, &ABakuCar::OnGas); In->BindAxis(TEXT("Right"), this, &ABakuCar::OnSteer); In->BindAxis(TEXT("Turn"), this, &ABakuCar::OnYaw); In->BindAxis(TEXT("Look"), this, &ABakuCar::OnPitch);
	In->BindAction(TEXT("Jump"), IE_Pressed, this, &ABakuCar::HandOn); In->BindAction(TEXT("Jump"), IE_Released, this, &ABakuCar::HandOff); In->BindAction(TEXT("Use"), IE_Pressed, this, &ABakuCar::Leave); In->BindAction(TEXT("Reset"), IE_Pressed, this, &ABakuCar::Flip); In->BindAction(TEXT("View"), IE_Pressed, this, &ABakuCar::View); In->BindAction(TEXT("Horn"), IE_Pressed, this, &ABakuCar::HornOn); In->BindAction(TEXT("Horn"), IE_Released, this, &ABakuCar::HornOff); In->BindAction(TEXT("Map"), IE_Pressed, this, &ABakuCar::MapKey); In->BindAction(TEXT("Night"), IE_Pressed, this, &ABakuCar::NightKey);
}
