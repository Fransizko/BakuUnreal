#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuDrive.h"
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
	Move = CreateDefaultSubobject<UBakuDrive>(TEXT("Drive")); Move->SetUpdatedComponent(Box);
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
	Box->SetBoxExtent(FVector(M.Length * 49, M.Width * 48.5f, (High - Low) * 50)); Body->SetRelativeLocationAndRotation(FVector(0, 0, -Mid * 100), FRotator(0, -90, 0)); Body->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Car_") + M.Id)); auto* W = ABakuTraffic::Mesh(TEXT("Wheel_") + M.Id);
	if (M.Room) Inside->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Room_") + M.Id)); Tail = Dress(Body, Color, M.Room, FMath::Frac(FMath::Abs(GetActorLocation().X * .137f + GetActorLocation().Y * .071f)));
	// ön sol, ön sağ, arxa sol, arxa sağ; sakit duranda təkərin mərkəzi
	for (int32 I = 0; I < 4; I++) { const bool bLeft = I % 2 == 0; Wheels[I]->SetStaticMesh(W); Anchor[I] = FVector((I < 2 ? M.AxleF : M.AxleR) * 100, (bLeft ? -1 : 1) * M.Track * 100, (M.Radius - Mid) * 100); }
	// weight from the size, engine from the kind of car (kilowatts per tonne)
	bOld = UBakuDrive::Plain(M.Id); Mass = M.Mass; const float PerTonne = M.Power; Power = Mass * PerTonne; Base = M.AxleF - M.AxleR; HalfTrack = M.Track; Drag = .19f * M.Width * M.Height;
	Smooth = NewObject<UPhysicalMaterial>(this); Smooth->Friction = .12f; Smooth->Restitution = .08f; Smooth->bOverrideFrictionCombineMode = true; Smooth->FrictionCombineMode = EFrictionCombineMode::Min; Box->SetPhysMaterialOverride(Smooth);
	Box->SetMassOverrideInKg(NAME_None, Mass, true); Box->BodyInstance.SetMaxDepenetrationVelocity(120); Box->SetPhysicsMaxAngularVelocityInDegrees(420); Box->OnComponentHit.AddUniqueDynamic(this, &ABakuCar::OnHit); Box->SetLinearDamping(0); Box->SetAngularDamping(.12f);
	// ağırlıq mərkəzi oxların arasındadır: yükün 54 %-i öndə, hündürlüyü təkərin yarıdan bir az yuxarısı
	Move->Build(Model, Anchor, FVector((M.AxleR + (M.AxleF - M.AxleR) * .54f) * 100, 0, (M.Radius * 1.45f - Mid) * 100));
	for (int32 I = 0; I < 2; I++) { Lamps[I]->SetRelativeLocation(FVector(M.Length * 50 + 4, (I ? 1 : -1) * M.Width * 34, (.62f - Mid) * 100)); Lamps[I]->SetRelativeRotation(FRotator(-4, 0, 0)); }
	Arm->TargetArmLength = 330 + M.Length * 62; Arm->SetRelativeLocation(FVector(0, 0, 40)); OrbitPitch = -12; CamYaw = GetActorRotation().Yaw; Arm->SetWorldRotation(FRotator(-12, GetActorRotation().Yaw, 0));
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
	// tam qazda mühərrikin gücü bitəndə, sakit sürəndə isə xeyli tez növbəti ötürücüyə keçir; qaza basanda bir pillə enir
	const float V = FMath::Abs(Speed) * 3.6f, Hard = FMath::Clamp((Pedal - .25f) / .6f, 0.f, 1.f); Shift = FMath::Max(0.f, Shift - Dt);
	if (Gear > 0 && Shift <= 0)
	{
		if (Gear < UBakuDrive::Gears && V > Move->ShiftAt(Gear) * FMath::Lerp(.5f, .985f, Hard)) { Gear++; Shift = .5f; }
		else if (Gear > 1 && V < Move->ShiftAt(Gear - 1) * FMath::Lerp(.36f, .72f, Hard)) { Gear--; Shift = .35f; }
	}
	Rpm = FMath::Clamp(FMath::Max(Move->GetEngineRotationSpeed(), 850.f), 850.f, 6600.f);
}
FString ABakuCar::Tyres() const { FString S = TEXT("   tyres (steer/slip/load):"); for (int32 I = 0; I < Move->Wheels.Num(); I++) S += FString::Printf(TEXT("  %.1f/%.1f/%.0f"), Move->Wheels[I]->GetSteerAngle(), FMath::RadiansToDegrees(Move->GetWheelState(I).SlipAngle), Move->GetWheelState(I).SpringForce / 100); return S + FString::Printf(TEXT("  asked %.1f"), Wheel); }
// Pedallar və sükan. Qüvvələrin hamısını Chaos hesablayır.
void ABakuCar::Force(float Dt)
{
	const FVector Up = GetActorUpVector(), Vel = Box->GetPhysicsLinearVelocity() / 100, Spinning = Box->GetPhysicsAngularVelocityInRadians(); Speed = FVector::DotProduct(Vel, Nose()); const float V = FMath::Abs(Speed);
	const bool bDriven = bTest || IsPlayerControlled(); if (bLeaving && (!bDriven || Gas * Speed > .1f)) bLeaving = false; const float G = bTest ? TestGas : bLeaving ? (Speed > 0 ? -1 : 1) : bDriven ? Gas : 0, S = bTest ? TestSteer : bDriven ? Steer : 0; Hand = bDriven && (bTest ? TestHand : bHand) ? 1 : 0;
	Pedal = FMath::FInterpConstantTo(Pedal, G, Dt, FMath::Abs(G) > FMath::Abs(Pedal) ? (G * Speed < 0 ? 4.5f : 3.2f) : 8);
	// sükan çevrilir, atılmır; sürətdə təkərin tuta biləcəyi bucaqdan bir az artığına qədər. Sürüşəndə əks tərəfə çevirmək üçün hədd açılır.
	Turned = FMath::FInterpConstantTo(Turned, S, Dt, FMath::Abs(S) < .05f || S * Turned < 0 ? FMath::Lerp(5.5f, 4.f, FMath::Clamp(V / 35, 0.f, 1.f)) : FMath::Lerp(2.9f, 1.5f, FMath::Clamp(V / 35, 0.f, 1.f)));
	const FVector Side = GetActorRightVector(); const float Drift = V > 3 ? FMath::RadiansToDegrees(FMath::Atan2((float)FVector::DotProduct(Vel, Side), FMath::Max(V, 1.f))) : 0; float Limit = FMath::Min(UBakuDrive::Lock, FMath::RadiansToDegrees(FMath::Atan(Base * 9.f / FMath::Max(V * V, 1.f))) + 3.8f); if (Turned * Drift > 0) Limit = FMath::Min(UBakuDrive::Lock, Limit + FMath::Abs(Drift)); Wheel = Turned * (.55f + .45f * FMath::Abs(Turned)) * Limit;
	// irəli və geri: əks pedal əvvəl əyləcdir, maşın dayanandan sonra istiqaməti dəyişir
	float Go = 0, Halt = 0; if (bLoose && !bDriven) Halt = .42f; else if (FMath::Abs(Pedal) > .02f) { if (Pedal > 0) { if (Speed < -.6f) Halt = Pedal; else { Go = Pedal; if (Gear < 1) Gear = 1; } } else { if (Speed > .6f) Halt = -Pedal; else { Gear = 0; Go = -Pedal * FMath::Clamp(1.2f - V / 11, 0.f, 1.f); } } } else if (V < .8f || !bDriven) Halt = 1;
	Gearbox(Dt); Move->Drive(Go, Halt, Wheel, Hand > .5f, Gear ? Gear : -1);
	const int32 Touch = Move->Touching(); Sliding = FMath::FInterpTo(Sliding, Move->Sliding(), Dt, 9);
	for (int32 I = 0; I < 4 && I < Move->Wheels.Num(); I++) if (const auto* W = Move->Wheels[I].Get())
	{
		// təkərin şəkli: asqının gedişi, sükan bucağı və fırlanması Chaos-dan gəlir
		const bool bLeft = I % 2 == 0; Drop[I] = FMath::FInterpTo(Drop[I], FMath::Clamp(W->GetSuspensionOffset(), -13.f, 11.f), Dt, 22); Wheels[I]->SetRelativeLocation(Anchor[I] + FVector(0, 0, Drop[I])); Turning[I] = FMath::Fmod(Turning[I] + FMath::DegreesToRadians(W->GetRotationAngularVelocity()) * Dt, UE_TWO_PI);
		Wheels[I]->SetRelativeRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(I < 2 ? Wheel : 0) - UE_HALF_PI) * FQuat(FVector::ForwardVector, -Turning[I]) * FQuat(FVector::UpVector, bLeft ? UE_PI : 0));
	}
	// dayanıqlıq nəzarəti: arxa sürüşəndə, yəni maşın sükanın göstərdiyindən çox fırlananda onu sakitləşdirir. Köhnə maşınlarda zəifdir, əl əyləcində söndürülür.
	if (Touch >= 3 && V > 4) { const float Is = FVector::DotProduct(Spinning, Up), Most = 9.2f / V, Aim = FMath::Clamp(Speed * FMath::Tan(FMath::DegreesToRadians(Wheel)) / (Base * (1 + V * V / 900)), -Most, Most), Over2 = FMath::Abs(Is - Aim) - .1f; if (Over2 > 0 && (Is * Aim <= 0 || FMath::Abs(Is) > FMath::Abs(Aim)) && Hand < .5f) Box->AddTorqueInRadians(Up * FMath::Sign(Aim - Is) * Over2 * Mass * (Base * Base * 2.6f + HalfTrack * HalfTrack * 5) / 12 * (bOld ? 3.f : 7.f) * 10000); }
	// havada burnunu yerə paralel saxlayır
	if (Touch == 0 && V > 2) { const float Inertia = Mass * (Base * Base * 2.6f + HalfTrack * HalfTrack * 5) / 12; const FVector Lean = FVector::CrossProduct(Up, FVector::UpVector); Box->AddTorqueInRadians((Lean * 2.2f - (Spinning - Up * FVector::DotProduct(Spinning, Up)) * 1.6f) * Inertia * 10000); }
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
void ABakuCar::View() { bHood = !bHood; const auto& M = Baku::City().Cars[ModelIndex]; Arm->TargetArmLength = bHood ? 0 : 330 + M.Length * 62; Arm->SocketOffset = bHood ? FVector::ZeroVector : FVector(0, 0, 70); Arm->SetRelativeLocation(bHood ? FVector(M.Length * 22, 0, M.Height * 26) : FVector(0, 0, 40)); Arm->bEnableCameraLag = !bHood; }
// R: back on its wheels in the right lane of the nearest street, looking the way it was going
void ABakuCar::Flip()
{
	FVector To = GetActorLocation() + FVector(0, 0, 120); double Yaw = GetActorRotation().Yaw; const auto& C = Baku::City(); const FVector P = GetActorLocation(); int32 Best = -1; double BD = 12000; const FIntPoint K(FMath::FloorToInt32(P.X / 6000), FMath::FloorToInt32(P.Y / 6000));
	for (int32 X = -2; X <= 2; X++) for (int32 Y = -2; Y <= 2; Y++) if (const auto* L = C.EdgeGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *L) { const auto& E = C.Edges[I]; const FVector A = C.Nodes[E.A], B = C.Nodes[E.B]; const double D = FVector::Dist(P, FMath::ClosestPointOnSegment(P, A, B)); if (E.W >= 5 && D < BD) { BD = D; Best = I; } }
	if (Best >= 0) { const auto& E = C.Edges[Best]; FVector D = (C.Nodes[E.B] - C.Nodes[E.A]).GetSafeNormal(); const FVector At = FMath::ClosestPointOnSegment(P, C.Nodes[E.A], C.Nodes[E.B]); if (FVector::DotProduct(D, Nose()) < 0 && C.Out[E.B].ContainsByPredicate([&](int32 I) { return C.Edges[I].B == E.A; })) D = -D; To = At + FVector(-D.Y, D.X, 0) * FMath::Min(E.W * 22.f, 300.f) + FVector(0, 0, Middle(ModelIndex) + 35); Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); CamYaw = Yaw; OrbitYaw = 0; }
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
