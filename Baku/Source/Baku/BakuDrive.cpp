#include "BakuDrive.h"
#include "BakuCity.h"
#include "Components/PrimitiveComponent.h"

UBakuFrontWheel::UBakuFrontWheel(const FObjectInitializer& Init) : Super(Init)
{
	AxleType = EAxleType::Front; bAffectedBySteering = true; bAffectedByHandbrake = false; bAffectedByEngine = false; SweepShape = ESweepShape::Spherecast; SweepType = ESweepType::ComplexSweep;
}
UBakuRearWheel::UBakuRearWheel(const FObjectInitializer& Init) : Super(Init)
{
	AxleType = EAxleType::Rear; bAffectedBySteering = false; bAffectedByHandbrake = true; bAffectedByEngine = true; SweepShape = ESweepShape::Spherecast; SweepType = ESweepType::ComplexSweep;
}
/** Asqı. Chaos-un öz yayı yalnız skeletli maşına qoşulur, burada isə yay, amortizator, zərbə dayağı və stabilizator birbaşa hesablanır. Fizika axınında işləyir. */
class FBakuSimulation : public UChaosWheeledVehicleSimulation
{
	float Press[4] = { -1, -1, -1, -1 }, Quarter;
public:
	FBakuSimulation(float Kg) : Quarter(Kg / 4) {}
	virtual void ApplySuspensionForces(float Dt, TArray<FWheelTraceParams>&) override
	{
		const int32 Num = FMath::Min(4, PVehicle->Suspension.Num()); const FVector Up = VehicleState.VehicleUpAxis; float Now[4] = { 0, 0, 0, 0 }; bool bOn[4] = { false, false, false, false };
		for (int32 I = 0; I < Num; I++)
		{
			auto& W = PVehicle->Wheels[I]; auto& S = PVehicle->Suspension[I]; bOn[I] = W.InContact(); const float Long = S.Setup().MaxLength, R = W.GetEffectiveRadius();
			S.SetSuspensionLength(bOn[I] ? WheelState.TraceResult[I].Distance : S.GetTraceLength(R), R); Now[I] = bOn[I] ? FMath::Clamp(Long * (1 - S.GetNormalizedLength()), 0.f, Long) : 0;
			// iti kənarı şin udur: yay bir az gec sıxılır
			float& P = Press[I]; if (P < 0) P = Now[I]; P = Now[I] > P ? FMath::Min(Now[I], P + Dt * FMath::Max(70.f, (Now[I] - P) * 14)) : FMath::Max(Now[I], P - Dt * 330);
		}
		for (int32 I = 0; I < Num; I++)
		{
			auto& W = PVehicle->Wheels[I]; auto& S = PVehicle->Suspension[I]; if (!bOn[I]) { W.SetWheelLoadForce(0.f); continue; }
			const float K = S.Setup().SpringRate, Long = S.Setup().MaxLength, Rest = FMath::Max(1.f, S.Setup().RestingForce), Vz = FVector::DotProduct(WheelState.WorldWheelVelocity[I], Up), Damp = S.Setup().ReboundDamping * (Vz < 0 ? .75f : 1.15f);
			const float Bar = (Press[I] - Press[I ^ 1]) * K * PVehicle->GetAxles()[I / 2].Setup.RollbarScaling, Stop = FMath::Max(0.f, Press[I] - Long * .84f) * K * 5;
			const float Force = FMath::Clamp(Press[I] * K + Bar + Stop - Vz * Damp, 0.f, Rest * 4.5f); AddForceAtPosition(Up * Force, WheelState.WheelWorldLocation[I]); W.SetWheelLoadForce(Force); W.SetMassPerWheel(Quarter);
		}
	}
};
TUniquePtr<Chaos::FSimpleWheeledVehicle> UBakuDrive::CreatePhysicsVehicle() { VehicleSimulationPT = MakeUnique<FBakuSimulation>(Mass); return UChaosVehicleMovementComponent::CreatePhysicsVehicle(); }

UBakuDrive::UBakuDrive(const FObjectInitializer& Init) : Super(Init)
{
	// Qutu yaranan kimi yox, yalnız Build çağırılanda işə düşür: ölçülər ondan əvvəl məlum deyil.
	bAutoRegister = false; bRequiresControllerForInputs = false; bReverseAsBrake = false; bThrottleAsBrake = false; bLegacyWheelFrictionPosition = false;
	SetWheelTraceAllChannels(ECR_Ignore); SetWheelTraceResponseToChannel(ECC_WorldStatic, ECR_Block);
	for (FVehicleInputRateConfig* R : { &ThrottleInputRate, &BrakeInputRate, &SteeringInputRate, &HandbrakeInputRate }) { R->RiseRate = 60; R->FallRate = 60; R->InputCurveFunction = EInputFunctionType::LinearFunction; }
}

/** Əsl maşınlarda çəkən ox. Siyahıda olmayanlar ön çəkişlidir. */
static EVehicleDifferential AxleOf(const FString& Id)
{
	static const TSet<FString> Rear = { TEXT("2101"), TEXT("2106b"), TEXT("2107"), TEXT("volga"), TEXT("gazelle"), TEXT("w124b"), TEXT("w140"), TEXT("w202"), TEXT("w205"), TEXT("w204b"), TEXT("w210"), TEXT("w211"), TEXT("w212"), TEXT("w213"), TEXT("w221"), TEXT("w222b"), TEXT("sprinter"), TEXT("vito"), TEXT("e34"), TEXT("e39"), TEXT("e46"), TEXT("e90"), TEXT("f10"), TEXT("g30"), TEXT("bydseal"), TEXT("tesla3"), TEXT("blackcab"), TEXT("manbus"), TEXT("kamaz"), TEXT("firetruck"), TEXT("ambulance") };
	static const TSet<FString> All = { TEXT("niva"), TEXT("gle"), TEXT("gclass"), TEXT("x5e53"), TEXT("x5e70"), TEXT("lc200"), TEXT("range"), TEXT("cayenne"), TEXT("modely"), TEXT("zeekr") };
	return Rear.Contains(Id) ? EVehicleDifferential::RearWheelDrive : All.Contains(Id) ? EVehicleDifferential::AllWheelDrive : EVehicleDifferential::FrontWheelDrive;
}
/** Köhnə maşınlarda ABS və dartı nəzarəti olmayıb. */
bool UBakuDrive::Plain(const FString& Id) { static const TSet<FString> L = { TEXT("2101"), TEXT("2106b"), TEXT("2107"), TEXT("2109"), TEXT("2110"), TEXT("niva"), TEXT("volga"), TEXT("gazelle"), TEXT("nexia"), TEXT("matiz") }; return L.Contains(Id); }

/** Oyundakı güc, kVt/ton. Əsl göstəricidən canlıdır: adi maşın 100-ə 7-9 saniyəyə çatır, güclü maşınlar yenə ondan xeyli irəlidədir. */
static float Might(const Baku::FCarModel& M) { return M.Mass > 6000 ? M.Power * 1.5f : FMath::Min(46 + M.Power * .92f, 260.f); }

void UBakuDrive::Build(int32 InModel, const FVector (&At)[4], const FVector& Middle)
{
	const auto& M = Baku::City().Cars[InModel]; Model = InModel; const float Kg = M.Mass, Strong = Might(M), Watts = Kg * Strong, G = 9.81f; const bool bPlain = Plain(M.Id);
	// kütlə və hava müqaviməti
	Mass = Kg; bEnableCenterOfMassOverride = true; CenterOfMassOverride = Middle; ChassisWidth = M.Width * 100; ChassisHeight = M.Height * 88; DragCoefficient = M.Height > 1.65f ? .38f : .31f; DownforceCoefficient = .08f; InertiaTensorScale = FVector(1.15f, 1.05f, 1); SleepThreshold = 0; /* Chaos yatmış skeletsiz maşını oyada bilmir */
	// yükün oxlara bölünməsi: ağırlıq mərkəzinin oxlara məsafəsindən
	const double Long = FMath::Max(1., At[0].X - At[2].X); const float FrontShare = FMath::Clamp(float((Middle.X - At[2].X) / Long), .3f, .7f);
	WheelSetups.SetNum(4);
	for (int32 I = 0; I < 4; I++) { WheelSetups[I].WheelClass = I < 2 ? UBakuFrontWheel::StaticClass() : UBakuRearWheel::StaticClass(); WheelSetups[I].BoneName = *FString::Printf(TEXT("W%d"), I); WheelSetups[I].AdditionalOffset = At[I]; }
	for (int32 Axle = 0; Axle < 2; Axle++)
	{
		const bool bFront = Axle == 0; auto* W = GetMutableDefault<UChaosVehicleWheel>(bFront ? UBakuFrontWheel::StaticClass() : UBakuRearWheel::StaticClass()); const float Load = Kg * G * (bFront ? FrontShare : 1 - FrontShare) / 2;
		W->Offset = FVector::ZeroVector; W->WheelRadius = M.Radius * 100; W->WheelWidth = FMath::Clamp(M.Radius * 62, 16.f, 30.f); W->WheelMass = 14 + Kg * .006f; W->MaxSteerAngle = bFront ? Lock : 0;
		// asqı: sakit duranda yay 11 sm sıxılır (təxminən 1,5 Hs); yük maşınlarında daha sərtdir
		const float Sag = Kg > 6000 ? 8 : 10; W->SuspensionMaxDrop = Sag; W->SuspensionMaxRaise = 9; W->SpringRate = Load / Sag; W->SpringPreload = 0; W->SuspensionDampingRatio = .62f; W->WheelLoadRatio = .8f; W->RollbarScaling = bFront ? .75f : .55f; W->SuspensionSmoothing = 0;
		// tutuş: arxa bir az artıqdır ki, maşın öz-özünə fırlanmasın. Yolun materialı 0,7 verir.
		const float Mu = (bFront ? 1.5f : 1.62f) * (Kg > 6000 ? .62f : bPlain ? .9f : 1.f); W->FrictionForceMultiplier = Mu / .7f; W->SideSlipModifier = .95f; W->SlipThreshold = 60; W->SkidThreshold = 60;
		auto* Slip = W->LateralSlipGraph.GetRichCurve(); Slip->Reset(); const float Side = Load * Mu / 100; for (const FVector2f& K : { FVector2f(0, 0), FVector2f(1.5f, .36f), FVector2f(3, .64f), FVector2f(4.5f, .83f), FVector2f(6, .94f), FVector2f(8, 1.f), FVector2f(12, .97f), FVector2f(20, .9f), FVector2f(30, .85f) }) Slip->AddKey(K.X, K.Y * Side * 1.12f);
		// əyləc: ABS-li maşın tam basanda tutuşun həddinə çatır, köhnəsi ondan bir az əvvəl qalır
		const float Stop = Kg * (Kg > 6000 ? 10.f : bPlain ? 12.5f : 20.f) * (bFront ? .64f : .36f) / 2 * M.Radius; W->MaxBrakeTorque = Stop; W->MaxHandBrakeTorque = bFront ? 0 : Load * 3.2f * M.Radius; W->bABSEnabled = !bPlain; W->bTractionControlEnabled = !bPlain; W->MaxWheelspinRotation = 30;
	}
	// mühərrik: güc modeldən, moment onun döngüsündən hesablanır
	const float K = FMath::Clamp(FMath::Pow(Strong / 105, .4f), .7f, 1.6f), Peak = 5800, Red = 6500; EngineSetup.MaxRPM = Red; EngineSetup.EngineIdleRPM = 850; EngineSetup.EngineBrakeEffect = .1f; EngineSetup.EngineRevUpMOI = 1.2f; EngineSetup.EngineRevDownRate = 2600; EngineSetup.MaxTorque = Watts / (.88f * Peak * UE_TWO_PI / 60);
	auto* T = EngineSetup.TorqueCurve.GetRichCurve(); T->Reset(); for (const FVector2f& P : { FVector2f(0, .62f), FVector2f(1000, .7f), FVector2f(2000, .86f), FVector2f(3500, 1.f), FVector2f(4600, .98f), FVector2f(5800, .88f), FVector2f(6500, .72f) }) T->AddKey(P.X, P.Y);
	static const float Top[] = { 0, 44, 80, 120, 160, 208 }; auto& X = TransmissionSetup; X.bUseAutomaticGears = false; X.bUseAutoReverse = false; X.FinalRatio = 4; X.GearChangeTime = M.Power > 110 ? .1f : .16f; X.TransmissionEfficiency = .9f; X.ChangeUpRPM = Peak; X.ChangeDownRPM = 1800; X.ForwardGearRatios.Reset(); X.ReverseGearRatios.Reset();
	auto Ratio = [&](float Kmh) { return Peak * UE_TWO_PI / 60 * M.Radius / (Kmh / 3.6f) / 4; }; for (int32 I = 1; I <= Gears; I++) { Shift[I] = Top[I] * K; X.ForwardGearRatios.Add(Ratio(Shift[I])); } X.ReverseGearRatios.Add(Ratio(42 * K));
	DifferentialSetup.DifferentialType = AxleOf(M.Id); DifferentialSetup.FrontRearSplit = .5f;
	// sükanın bucağını sürücü verir (Drive), Chaos onu daha dəyişmir
	SteeringSetup.SteeringType = ESteeringType::AngleRatio; SteeringSetup.AngleRatio = .9f; auto* S = SteeringSetup.SteeringCurve.GetRichCurve(); S->Reset(); S->AddKey(0, 1); S->AddKey(200, 1);
	if (IsRegistered()) RecreatePhysicsState(); else RegisterComponent();
}

// Chaos təkərin və asqının ayarını sinfin ortaq nüsxəsindən ünvanla oxuyur. Belə qalsa, son yaradılan maşının ayarı hamıya keçərdi. Ona görə hər modelin öz nüsxəsi var.
void UBakuDrive::SetupVehicle(TUniquePtr<Chaos::FSimpleWheeledVehicle>& PVehicle)
{
	Super::SetupVehicle(PVehicle);
	struct FOwn { Chaos::FSimpleWheelConfig Wheel[4]; Chaos::FSimpleSuspensionConfig Spring[4]; }; static TMap<int32, TSharedPtr<FOwn>> Kept;
	auto& O = Kept.FindOrAdd(Model); const bool bNew = !O.IsValid(); if (bNew) O = MakeShared<FOwn>();
	for (int32 I = 0; I < PVehicle->Wheels.Num() && I < 4; I++) { if (bNew) { O->Wheel[I] = PVehicle->Wheels[I].Setup(); O->Spring[I] = PVehicle->Suspension[I].Setup(); } PVehicle->Wheels[I].SetupPtr = &O->Wheel[I]; PVehicle->Suspension[I].SetupPtr = &O->Spring[I]; }
}
void UBakuDrive::Drive(float Gas, float Brake, float Angle, bool bHand, int32 InGear)
{
	if (UpdatedPrimitive && (Gas > .01f || FMath::Abs(Angle) > 1) && !UpdatedPrimitive->RigidBodyIsAwake()) UpdatedPrimitive->WakeRigidBody();
	SetThrottleInput(FMath::Clamp(Gas, 0.f, 1.f)); SetBrakeInput(FMath::Clamp(Brake, 0.f, 1.f)); SetSteeringInput(FMath::Clamp(Angle / Lock, -1.f, 1.f)); SetHandbrakeInput(bHand);
	// əl əyləci arxa təkərləri doğrudan bağlasın: ABS həmin anda onlara qarışmır
	if (bHand != bPulled && Model >= 0) { bPulled = bHand; if (!Plain(Baku::City().Cars[Model].Id)) for (int32 I = 2; I < Wheels.Num(); I++) SetABSEnabled(I, !bHand); }
	 if (GetTargetGear() != InGear) SetTargetGear(InGear, InGear < 0 || GetTargetGear() < 0);
}
int32 UBakuDrive::Touching() const { int32 N = 0; for (int32 I = 0; I < Wheels.Num(); I++) if (GetWheelState(I).bInContact) N++; return N; }
float UBakuDrive::Sliding() const
{
	float Most = 0; for (int32 I = 0; I < Wheels.Num(); I++) if (GetWheelState(I).bInContact && Wheels[I]) { const float V = FMath::Abs(VehicleState.ForwardSpeed) / 100 + FMath::Abs((float)VehicleState.VehicleLocalVelocity.Y) / 100; const float A = FMath::Abs(FMath::RadiansToDegrees(GetWheelState(I).SlipAngle)), Spin = FMath::Abs(FMath::DegreesToRadians(Wheels[I]->GetRotationAngularVelocity()) * Wheels[I]->GetWheelRadius() / 100 - VehicleState.ForwardSpeed / 100); Most = FMath::Max3(Most, FMath::Clamp((A - 9) / 14, 0.f, 1.f) * FMath::Clamp(V / 6, 0.f, 1.f), FMath::Clamp((Spin - 2) / 6, 0.f, 1.f)); } return Most;
}
