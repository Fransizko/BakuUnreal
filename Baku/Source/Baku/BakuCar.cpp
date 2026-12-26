#include "BakuCar.h"
#include "BakuCity.h"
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
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body")); Body->SetupAttachment(Box); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Inside = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Inside")); Inside->SetupAttachment(Body); Inside->SetCollisionEnabled(ECollisionEnabled::NoCollision); Inside->SetCastShadow(false);
	for (int32 I = 0; I < 4; I++) { auto* W = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), I)); W->SetupAttachment(Box); W->SetCollisionEnabled(ECollisionEnabled::NoCollision); Wheels.Add(W); }
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm")); Arm->SetupAttachment(Box); Arm->SetUsingAbsoluteRotation(true); Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 16; Arm->bUseCameraLagSubstepping = true; Arm->CameraLagMaxDistance = 130; Arm->TargetArmLength = 580; Arm->ProbeSize = 16; Arm->SocketOffset = FVector(0, 0, 70);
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
	Box->SetBoxExtent(FVector(M.Width * 48.5f, M.Length * 49, (High - Low) * 50)); Body->SetRelativeLocation(FVector(0, 0, -Mid * 100)); Body->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Car_") + M.Id)); auto* W = ABakuTraffic::Mesh(TEXT("Wheel_") + M.Id);
	if (M.Room) Inside->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Room_") + M.Id)); Tail = Dress(Body, Color, M.Room, FMath::Frac(FMath::Abs(GetActorLocation().X * .137f + GetActorLocation().Y * .071f)));
	// front left, front right, rear left, rear right; the outer side of the wheel mesh looks to game +x, which is Unreal -X
	for (int32 I = 0; I < 4; I++) { const bool bLeft = I % 2 == 0; Wheels[I]->SetStaticMesh(W); Anchor[I] = FVector((bLeft ? 1 : -1) * M.Track * 100, (I < 2 ? M.AxleF : M.AxleR) * 100, (M.Radius - Mid + .16f) * 100); }
	// weight from the size, engine from the kind of car (kilowatts per tonne)
	Mass = M.Mass; const float PerTonne = M.Power; Power = Mass * PerTonne; Base = M.AxleF - M.AxleR; HalfTrack = M.Track; Drag = .19f * M.Width * M.Height;
	Smooth = NewObject<UPhysicalMaterial>(this); Smooth->Friction = .12f; Smooth->Restitution = .08f; Smooth->bOverrideFrictionCombineMode = true; Smooth->FrictionCombineMode = EFrictionCombineMode::Min; Box->SetPhysMaterialOverride(Smooth);
	Box->SetMassOverrideInKg(NAME_None, Mass, true); Box->SetCenterOfMass(FVector(0, 0, (M.Radius * 1.45f - Mid) * 100)); Box->BodyInstance.SetMaxDepenetrationVelocity(120); Box->SetPhysicsMaxAngularVelocityInDegrees(420); Box->OnComponentHit.AddUniqueDynamic(this, &ABakuCar::OnHit); for (float& Q : Press) Q = .14f; Box->SetLinearDamping(0); Box->SetAngularDamping(.35f);
	for (int32 I = 0; I < 2; I++) { Lamps[I]->SetRelativeLocation(FVector((I ? -1 : 1) * M.Width * 34, M.Length * 50 + 4, (.62f - Mid) * 100)); Lamps[I]->SetRelativeRotation(FRotator(-4, 90, 0)); }
	Arm->TargetArmLength = 330 + M.Length * 62; Arm->SetRelativeLocation(FVector(0, 0, 40)); OrbitPitch = -12; CamYaw = GetActorRotation().Yaw + 90; Arm->SetWorldRotation(FRotator(-12, GetActorRotation().Yaw + 90, 0));
}
void ABakuCar::OnHit(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, FVector Push, const FHitResult& H)
{
	const float Dv = Push.Size() / FMath::Max(Mass, 1.f) / 100; const FVector O = Other ? Other->GetVelocity() : FVector::ZeroVector; SinceHit = 0; HitSpeed = FMath::Max3(HitSpeed, (float)LastV.Size2D(), (float)O.Size2D()); if (Dv > 1.2f) { Worst = FMath::Max(Worst, Dv); if (IsPlayerControlled() || bTest) { Knocks++; if (bTest) { const FVector Q = GetActorLocation(); UE_LOG(LogTemp, Display, TEXT("BAKU hit %s / %s at %.1f, %.1f, %.1f m/s"), *GetNameSafe(Other), *GetNameSafe(OtherComp), -Q.X / 100, Q.Y / 100, Dv); } Bump = FMath::Max(Bump, FMath::Clamp(Dv / 9, .12f, 1.f)); } }
}
// A crash may push, turn and stop a car, but it never throws it up or makes it faster than the two cars were.
void ABakuCar::Calm(float Dt)
{
	SinceHit += Dt; FVector V = Box->GetPhysicsLinearVelocity(); const FVector Old = V;
	if (SinceHit < .3f) { V.Z = FMath::Min(V.Z, LastV.Z + 90 + 981 * Dt * 3); const double S = V.Size2D(), Most = HitSpeed + 150; if (S > Most) { V.X *= Most / S; V.Y *= Most / S; } FVector W = Box->GetPhysicsAngularVelocityInRadians(); const FVector Up = GetActorUpVector(); const double Turn = FMath::Clamp(FVector::DotProduct(W, Up), -5., 5.); FVector Tip = W - Up * FVector::DotProduct(W, Up); if (Tip.Size() > 1.6) Tip = Tip.GetSafeNormal() * 1.6; const FVector N = Up * Turn + Tip; if (!N.Equals(W, .01)) Box->SetPhysicsAngularVelocityInRadians(N); } else HitSpeed = 0;
	V.Z = FMath::Min(V.Z, 260 + .5 * V.Size2D()); if (!V.Equals(Old, .5)) Box->SetPhysicsLinearVelocity(V); LastV = V; Still = V.SizeSquared() < 400 ? Still + Dt : 0;
}
void ABakuCar::Gearbox(float Dt)
{
	// speed in km/h at which the next gear comes, stretched for strong cars
	static const float Up[] = { 0, 34, 62, 95, 132, 400 }; const float K = FMath::Clamp(FMath::Pow(Power / Mass / 70, .4f), .75f, 1.6f), V = FMath::Abs(Speed) * 3.6f / K; Shift = FMath::Max(0.f, Shift - Dt);
	if (Speed < -.6f) Gear = 0; else if (Gear == 0) Gear = 1; else if (Gear < 5 && V > Up[Gear] * (Pedal > .6f ? 1.f : .8f)) { Gear++; Shift = .22f; } else if (Gear > 1 && V < Up[Gear - 1] * .62f) { Gear--; Shift = .12f; }
	const float Low = Gear > 1 ? Up[Gear - 1] * .5f : 0, High = Gear ? Up[Gear] : 40, Free = FMath::Abs(Speed) < 2 ? 2600 * FMath::Abs(Pedal) : 0; const float Want = FMath::Max(850 + Free, 1000 + 4700 * FMath::Clamp((V - Low) / FMath::Max(1.f, FMath::Min(High, 190.f) - Low), 0.f, 1.f)); Rpm = FMath::FInterpTo(Rpm, Want, Dt, Shift > 0 ? 14 : 7);
}
void ABakuCar::Force(float Dt)
{
	// metres, newtons, seconds. Every force is worked out so that it cannot overshoot within one frame: the car behaves the same at 30 and at 140 frames.
	const FVector Up = GetActorUpVector(), Ahead = Nose(), Vel = Box->GetPhysicsLinearVelocity() / 100, Spinning = Box->GetPhysicsAngularVelocityInRadians(); Speed = FVector::DotProduct(Vel, Ahead); const float V = FMath::Abs(Speed);
	const bool bDriven = bTest || IsPlayerControlled(); if (bLeaving && (!bDriven || Gas * Speed > .1f)) bLeaving = false; const float G = bTest ? TestGas : bLeaving ? (Speed > 0 ? -1 : 1) : bDriven ? Gas : 0, S = bTest ? TestSteer : bDriven ? Steer : 0; Hand = FMath::FInterpTo(Hand, bDriven && !bTest && bHand ? 1.f : 0.f, Dt, 12);
	Pedal = FMath::FInterpConstantTo(Pedal, G, Dt, FMath::Abs(G) > FMath::Abs(Pedal) ? (G * Speed < 0 ? 3.6f : 2.4f) : 6); Gearbox(Dt);
	// steering: the wheel is turned, not thrown; at speed only as far as the tyres can follow
	Turned = FMath::FInterpConstantTo(Turned, S, Dt, FMath::Abs(S) < .05f || S * Turned < 0 ? FMath::Lerp(5.5f, 4.f, FMath::Clamp(V / 35, 0.f, 1.f)) : FMath::Lerp(2.9f, 1.35f, FMath::Clamp(V / 35, 0.f, 1.f)));
	const float Limit = FMath::Min(36.f, FMath::RadiansToDegrees(FMath::Atan(Base * 8.2f / FMath::Max(V * V, 1.f))) + 3.6f); Wheel = Turned * (.55f + .45f * FMath::Abs(Turned)) * Limit;
	const bool bRest = V < .8f && FMath::Abs(G) < .02f, bBrake = G * Speed < -.4f && V > .5f; const float Quarter = Mass / 4, Spring = Quarter * 56, Damper = Quarter * 5.6f, Travel = .3f;
	FCollisionQueryParams Ask(NAME_None, true, this); int32 Touch = 0; const FTransform T = GetActorTransform(); FHitResult H[4]; bool bOn[4]; float Now[4]; const float R = Radius * .62f;
	for (int32 I = 0; I < 4; I++)
	{
		// a round tyre rolls over small edges: a ball is lowered, not a needle
		const FVector At = T.TransformPosition(Anchor[I]); bOn[I] = GetWorld()->SweepSingleByChannel(H[I], At, At - Up * (Travel + Radius - R) * 100, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(R * 100), Ask); float Down = H[I].Distance / 100 - (Radius - R); FVector Nm = H[I].ImpactNormal;
		if (bOn[I] && H[I].bStartPenetrating) { bOn[I] = GetWorld()->LineTraceSingleByChannel(H[I], At, At - Up * (Travel + Radius) * 100, ECC_Visibility, Ask); Down = H[I].Distance / 100 - Radius; }
		Now[I] = bOn[I] ? FMath::Clamp(Travel - Down, 0.f, Travel + .06f) : 0; if (bOn[I]) Touch++;
		// the tyre itself swallows a sharp edge: the spring follows a little later
		Press[I] = Now[I] > Press[I] ? FMath::Min(Now[I], Press[I] + Dt * FMath::Max(.7f, (Now[I] - Press[I]) * 13)) : FMath::Max(Now[I], Press[I] - Dt * 3.2f);
	}
	float Slide = 0;
	for (int32 I = 0; I < 4; I++)
	{
		const bool bFront = I < 2, bLeft = I % 2 == 0; const FVector At = T.TransformPosition(Anchor[I]);
		if (bOn[I])
		{
			const FVector Nm = FVector::DotProduct(H[I].ImpactNormal, Up) > .7f ? FVector(H[I].ImpactNormal) : Up, PV = Box->GetPhysicsLinearVelocityAtPoint(H[I].ImpactPoint) / 100; const float Bar = (Press[I] - Press[I ^ 1]) * Spring * .13f, Stop = FMath::Max(0.f, Press[I] - Travel * .86f) * Spring * 5;
			const float Load = FMath::Clamp(Press[I] * Spring + Bar + Stop - (float)FVector::DotProduct(PV, Up) * Damper, 0.f, Quarter * 9.81f * 4); Box->AddForceAtLocation(Up * Load * 100, At);
			const FQuat Turn(Up, FMath::DegreesToRadians(bFront ? Wheel : 0)); const FVector F = FVector::VectorPlaneProject(Turn.RotateVector(Ahead), Nm).GetSafeNormal(), Side = FVector::CrossProduct(Nm, F); const float Roll = FVector::DotProduct(PV, F), Lat = FVector::DotProduct(PV, Side);
			// tyre: grip grows with the slip angle, is best near 8 degrees and falls a little after it. The rear holds slightly better, so the car never swaps ends by itself
			const float Mu = (bFront ? .90f : .97f), Best = Mu * Load, Angle = FMath::Atan2(FMath::Abs(Lat), FMath::Max(FMath::Abs(Roll), 2.5f)), Curve = FMath::Sin(1.5f * FMath::Atan(8.5f * Angle)), Hold = FMath::Abs(Lat) * Quarter * .55f / Dt; const float Loose = bFront ? 1 : 1 - .62f * Hand; float Sidew = -FMath::Sign(Lat) * FMath::Min(Best * Curve * Loose, Hold);
			float Along; if (bLoose && !bDriven) Along = FMath::Clamp(-Roll * Quarter * .6f / Dt, -Best * .42f, Best * .42f); else if (bRest) Along = FMath::Clamp(-Roll * Quarter * .6f / Dt, -Best, Best); else if (bBrake) Along = -FMath::Sign(Roll) * FMath::Min(FMath::Abs(Pedal) * Mass * (bFront ? 3.35f : 1.85f), FMath::Abs(Roll) * Quarter * .8f / Dt); else { static const float Reach[] = { 6, 11.5f, 17.5f, 24.5f, 33, 44 }; const float Str = FMath::Clamp(FMath::Pow(Power / Mass / 70, .4f), .75f, 1.6f), Rev = FMath::Clamp((Rpm - 900) / 4300, 0.f, 1.f), Tq = .74f + .26f * FMath::Sin(Rev * UE_PI * .8f), Pull = FMath::Min(Power * .86f / FMath::Max(V, 4.f), Power * .92f / (Reach[FMath::Clamp(Gear, 0, 5)] * Str * .72f) * Tq) * (Shift > 0 ? .08f : 1) * (Speed < 0 || Pedal < 0 ? .75f * FMath::Clamp(1 - V / 10, 0.f, 1.f) : 1); Along = Pedal * Pull * (bFront ? .22f : .28f) - Roll * Mass * (FMath::Abs(Pedal) < .05f ? .006f : .002f); if (FMath::Abs(Pedal) < .05f && V > 2) Along -= FMath::Sign(Roll) * Mass * (bFront ? .11f : .15f) * (Gear < 2 ? 1.7f : Gear == 2 ? 1.25f : 1.f - .12f * (Gear - 3)); }
			if (!bFront && Hand > .1f) Along = -FMath::Sign(Roll) * FMath::Min(Best * .8f * Hand, FMath::Abs(Roll) * Quarter * .6f / Dt);
			const float Room = FMath::Sqrt(FMath::Max(0.f, Best * Best * 1.02f - Along * Along * .55f)); Along = FMath::Clamp(Along, -Best, Best); Sidew = FMath::Clamp(Sidew, -Room, Room);
			// pushed a little above the ground: the body leans, but does not roll over
			Box->AddForceAtLocation((Side * Sidew + F * Along) * 100, FVector(H[I].ImpactPoint) + Up * 100 * (Radius * .04f)); Slide = FMath::Max(Slide, FMath::Clamp((Angle - .17f) * 4, 0.f, 1.f) * FMath::Clamp(V / 6, 0.f, 1.f)); if (!bFront && Hand > .5f && V > 3) Slide = 1;
		}
		const float Drop = Travel - Press[I]; Wheels[I]->SetRelativeLocation(Anchor[I] - FVector(0, 0, Drop * 100)); Wheels[I]->SetRelativeRotation((FQuat(FVector::UpVector, FMath::DegreesToRadians(bFront ? Wheel : 0)) * FQuat(FVector::ForwardVector, -Spin) * FQuat(FVector::UpVector, bLeft ? UE_PI : 0)).Rotator());
	}
	Sliding = FMath::FInterpTo(Sliding, Slide, Dt, 8); Spin = FMath::Fmod(Spin + (Hand > .5f ? Speed * .1f : Speed) / Radius * Dt, UE_TWO_PI); Box->AddForce(-Vel * Vel.Size() * Drag * 100);
	const float Inertia = Mass * (Base * Base * 2.6f + HalfTrack * HalfTrack * 5) / 12;
	if (Touch >= 2)
	{
		// a quiet helper keeps the turn where the wheel points; the handbrake lets it go
		const float Aim = Speed * FMath::Tan(FMath::DegreesToRadians(Wheel)) / (Base * (1 + V * V / 700)), Most = 10.f / FMath::Max(V, 2.f), Is = FVector::DotProduct(Spinning, Up); if (V > 1) Box->AddTorqueInRadians(Up * (FMath::Clamp(Aim, -Most, Most) - Is) * Inertia * 1.5f * (1 - .85f * Hand) * 10000); Box->AddForce(-Up * V * V * Mass * .0009f * 100);
	}
	else if (Touch == 0) { const FVector Lean = FVector::CrossProduct(Up, FVector::UpVector); Box->AddTorqueInRadians((Lean * 2.2f - (Spinning - Up * FVector::DotProduct(Spinning, Up)) * 1.6f) * Inertia * 10000); }
	if (bLeaving && V < 1.5f) { Leave(); return; } Over = Up.Z < .35f && Vel.Size() < 1.5f ? Over + Dt : 0; if (Over > 2) { Over = 0; Flip(); }
}
void ABakuCar::Tick(float Delta)
{
	Super::Tick(Delta); if (auto* G = ABakuWorld::Get(this); G && GetActorLocation().Z < 80000) { const bool bOk = G->Solid(GetActorLocation()); if (!bOk && !bHeld) { bHeld = true; HeldSpeed = Box->GetPhysicsLinearVelocity(); Box->SetSimulatePhysics(false); } else if (bOk && bHeld) { bHeld = false; Box->SetSimulatePhysics(true); Box->SetPhysicsLinearVelocity(HeldSpeed); } if (bHeld) return; } if (IsPlayerControlled()) bLoose = false; Calm(FMath::Clamp(Delta, .004f, .05f)); Force(FMath::Clamp(Delta, .004f, .033f)); OrbitIdle += Delta; if (OrbitIdle > 1.6f && FMath::Abs(Speed) > 2) OrbitYaw = FMath::FInterpTo(OrbitYaw, 0, Delta, 2.2f);
	// the camera looks where the car goes: a little into the turn, along the slope, wider at speed
	const FVector N = Nose(); const float V = FMath::Abs(Speed), Yaw = FMath::RadiansToDegrees(FMath::Atan2(N.Y, N.X)); Slope = FMath::FInterpTo(Slope, FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp((float)N.Z, -1.f, 1.f))), Delta, 3); Fov = FMath::FInterpTo(Fov, 77 + 15 * FMath::Clamp((V - 8) / 34, 0.f, 1.f), Delta, 3); Eye->SetFieldOfView(Fov);
	if (!bHood) { const float Follow = OrbitIdle < .3f ? 22 : FMath::Lerp(3.2f, 7.5f, FMath::Clamp(V / 22, 0.f, 1.f)); CamYaw += FMath::FindDeltaAngleDegrees(CamYaw, (double)(Yaw + OrbitYaw)) * (1 - FMath::Exp(-Follow * Delta)); const float Pitch = FMath::FInterpTo(Arm->GetComponentRotation().Pitch, OrbitPitch + Slope * .75f, Delta, OrbitIdle < .3f ? 22 : 5); Arm->SetWorldRotation(FRotator(Pitch, CamYaw, 0)); }
	else { CamYaw = Yaw + OrbitYaw; Arm->SetWorldRotation(FRotator(Slope + OrbitPitch + 10, CamYaw, 0)); }
	if (Tail) Tail->SetScalarParameterValue(TEXT("Brake"), IsPlayerControlled() && (Gas * Speed < -.4f || bHand) ? 1 : 0);
	const float Night = ABakuTraffic::Night(); for (auto& L : Lamps) L->SetIntensity(Night > .3f && IsPlayerControlled() ? 900 * Night : 0);
}
void ABakuCar::OnYaw(float V) { if (V) { OrbitYaw = FMath::UnwindDegrees(OrbitYaw + V * 1.6f); OrbitIdle = 0; } }
void ABakuCar::OnPitch(float V) { if (V) { OrbitPitch = FMath::Clamp(OrbitPitch + V * 1.2f, -55.f, 14.f); OrbitIdle = 0; } }
void ABakuCar::View() { bHood = !bHood; const auto& M = Baku::City().Cars[ModelIndex]; Arm->TargetArmLength = bHood ? 0 : 330 + M.Length * 62; Arm->SocketOffset = bHood ? FVector::ZeroVector : FVector(0, 0, 70); Arm->SetRelativeLocation(bHood ? FVector(0, M.Length * 22, M.Height * 26) : FVector(0, 0, 40)); Arm->bEnableCameraLag = !bHood; }
// R: back on its wheels in the right lane of the nearest street, looking the way it was going
void ABakuCar::Flip()
{
	FVector To = GetActorLocation() + FVector(0, 0, 120); double Yaw = GetActorRotation().Yaw; const auto& C = Baku::City(); const FVector P = GetActorLocation(); int32 Best = -1; double BD = 12000; const FIntPoint K(FMath::FloorToInt32(P.X / 6000), FMath::FloorToInt32(P.Y / 6000));
	for (int32 X = -2; X <= 2; X++) for (int32 Y = -2; Y <= 2; Y++) if (const auto* L = C.EdgeGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *L) { const auto& E = C.Edges[I]; const FVector A = C.Nodes[E.A], B = C.Nodes[E.B]; const double D = FVector::Dist(P, FMath::ClosestPointOnSegment(P, A, B)); if (E.W >= 5 && D < BD) { BD = D; Best = I; } }
	if (Best >= 0) { const auto& E = C.Edges[Best]; FVector D = (C.Nodes[E.B] - C.Nodes[E.A]).GetSafeNormal(); const FVector At = FMath::ClosestPointOnSegment(P, C.Nodes[E.A], C.Nodes[E.B]); if (FVector::DotProduct(D, Nose()) < 0 && C.Out[E.B].ContainsByPredicate([&](int32 I) { return C.Edges[I].B == E.A; })) D = -D; To = At + FVector(-D.Y, D.X, 0) * FMath::Min(E.W * 22.f, 300.f) + FVector(0, 0, Middle(ModelIndex) + 35); Yaw = Baku::Facing(D).Yaw; CamYaw = Yaw + 90; OrbitYaw = 0; }
	SetActorLocationAndRotation(To, FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics); Box->SetPhysicsLinearVelocity(FVector::ZeroVector); Box->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector); LastV = FVector::ZeroVector;
}
// E on the move: the car brakes by itself and the driver gets out when it has nearly stopped; the pedals cancel it
bool ABakuCar::Horn = false;
void ABakuCar::Leave() { if (Driver && FMath::Abs(Speed) >= 1.5f) { bLeaving = !bLeaving; return; } bLeaving = false; Horn = false; if (Driver) { auto* D = Driver.Get(); Driver = nullptr; D->GetOut(this); } }
void ABakuCar::MapKey() { if (auto* PC = Cast<APlayerController>(GetController())) if (auto* H = PC->GetHUD<ABakuHUD>()) H->Map2(); }
void ABakuCar::NightKey() { if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) S->Set((S->Part + 1) % 3); }
void ABakuCar::SetupPlayerInputComponent(UInputComponent* In)
{
	In->BindAxis(TEXT("Forward"), this, &ABakuCar::OnGas); In->BindAxis(TEXT("Right"), this, &ABakuCar::OnSteer); In->BindAxis(TEXT("Turn"), this, &ABakuCar::OnYaw); In->BindAxis(TEXT("Look"), this, &ABakuCar::OnPitch);
	In->BindAction(TEXT("Jump"), IE_Pressed, this, &ABakuCar::HandOn); In->BindAction(TEXT("Jump"), IE_Released, this, &ABakuCar::HandOff); In->BindAction(TEXT("Use"), IE_Pressed, this, &ABakuCar::Leave); In->BindAction(TEXT("Reset"), IE_Pressed, this, &ABakuCar::Flip); In->BindAction(TEXT("View"), IE_Pressed, this, &ABakuCar::View); In->BindAction(TEXT("Horn"), IE_Pressed, this, &ABakuCar::HornOn); In->BindAction(TEXT("Horn"), IE_Released, this, &ABakuCar::HornOff); In->BindAction(TEXT("Map"), IE_Pressed, this, &ABakuCar::MapKey); In->BindAction(TEXT("Night"), IE_Pressed, this, &ABakuCar::NightKey);
}
