#include "BakuPeople.h"
#include "BakuStreetYield.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuRooms.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static const FJsonObject& Folk()
{
	static TSharedPtr<FJsonObject> O; if (!O) { FString S; if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/people.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), O) || !O) O = MakeShared<FJsonObject>(); } return *O;
}
void FBakuAnimProxy::Get(int32 I, FPoseContext& To) const
{
	const float Len = Clip[I]->GetPlayLength(), F = I ? FMath::Frac(Phase) : FMath::Frac(Rest / FMath::Max(.1f, Len)); FAnimationPoseData D(To); FAnimExtractContext X(double(F * Len), false); Clip[I]->GetAnimationPose(D, X);
	// the clips walk forward by themselves: the drift of the first moving bone is taken out, the game moves the figure
	if (!Drift[I].IsNearlyZero(.5)) { const FCompactPoseBoneIndex R(0); To.Pose[R].AddToTranslation(-Drift[I] * F); }
}
void FBakuAnimProxy::Update(float Delta) { FAnimInstanceProxy::Update(Delta); Rest += Delta; const float S = FMath::Max(Speed, .01f), W = FMath::Clamp((S - Pace[1] * 1.15f) / FMath::Max(.1f, Pace[2] - Pace[1] * 1.15f), 0.f, 1.f); if (!Clip[1] || !Clip[2]) return; const float Cycle = FMath::Lerp(Pace[1] * Clip[1]->GetPlayLength(), Pace[2] * Clip[2]->GetPlayLength(), W); Phase = FMath::Fmod(Phase + S / FMath::Max(.2f, Cycle) * Delta, 1.f); }
bool FBakuAnimProxy::Evaluate(FPoseContext& Out)
{
	if (!Clip[0] || !Clip[1] || !Clip[2]) { Out.ResetToRefPose(); return true; } const float Move = FMath::Clamp(Speed / (Pace[1] * .55f), 0.f, 1.f), Run = FMath::Clamp((Speed - Pace[1] * 1.15f) / FMath::Max(.1f, Pace[2] - Pace[1] * 1.15f), 0.f, 1.f);
	if (Move <= 0) { Get(0, Out); return true; } FPoseContext A(Out), B(Out), M(Out); Get(1, A); if (Run > 0) { Get(2, B); FAnimationPoseData PA(A), PB(B), PM(M); FAnimationRuntime::BlendTwoPosesTogether(PA, PB, 1 - Run, PM); } else M = A;
	if (Move >= 1) { Out = M; return true; } FPoseContext I(Out); Get(0, I); FAnimationPoseData PoI(I), PM(M), PO(Out); FAnimationRuntime::BlendTwoPosesTogether(PoI, PM, 1 - Move, PO); return true;
}
void UBakuAnim::Dress(bool bFemale)
{
	const FString S = bFemale ? TEXT("f") : TEXT("m"); const TCHAR* N[] = { TEXT("_idle_neutral_01"), TEXT("_walk_neutral_01"), TEXT("_run_neutral_01") }; const TSharedPtr<FJsonObject>* M; Clips.Reset(); if (!Folk().TryGetObjectField(TEXT("moves"), M)) return;
	for (int32 I = 0; I < 3; I++) { const TSharedPtr<FJsonObject>* C; UAnimSequence* A = nullptr; if ((*M)->TryGetObjectField(S + N[I], C)) { A = LoadObject<UAnimSequence>(nullptr, *(*C)->GetStringField(TEXT("path"))); const float T = (*C)->GetNumberField(TEXT("travel")), L = (*C)->GetNumberField(TEXT("length")); if (I && T > 20) { Pace[I] = T / 100 / L; Drift[I] = FVector((*C)->GetNumberField(TEXT("dx")), (*C)->GetNumberField(TEXT("dy")), 0); } } Clips.Add(A); }
	for (int32 I = 0; I < 3; I++) if (!Clips.IsValidIndex(I) || !Clips[I]) UE_LOG(LogTemp, Warning, TEXT("BAKU move missing %s%s"), *S, N[I]);
	Start = FMath::FRand() * 9;
}
void UBakuAnim::NativeUpdateAnimation(float Delta) { Super::NativeUpdateAnimation(Delta); auto& P = GetProxyOnGameThread<FBakuAnimProxy>(); for (int32 I = 0; I < 3; I++) { P.Clip[I] = Clips.IsValidIndex(I) ? Clips[I].Get() : nullptr; P.Pace[I] = Pace[I]; P.Drift[I] = Drift[I]; } P.Speed = Speed; if (Start > 0) { P.Rest = Start; P.Phase = FMath::Frac(Start); Start = 0; } }

ABakuPeople::ABakuPeople() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
int32 ABakuPeople::Models() { const TArray<TSharedPtr<FJsonValue>>* L; return Folk().TryGetArrayField(TEXT("people"), L) ? L->Num() : 0; }
bool ABakuPeople::Dress(USkeletalMeshComponent* C, int32 Index)
{
	const TArray<TSharedPtr<FJsonValue>>* L; if (!Folk().TryGetArrayField(TEXT("people"), L) || !L->Num()) return false; const auto O = (*L)[Index % L->Num()]->AsObject(); auto* M = LoadObject<USkeletalMesh>(nullptr, *O->GetStringField(TEXT("path"))); if (!M) return false;
	C->SetSkeletalMesh(M); C->SetAnimInstanceClass(UBakuAnim::StaticClass()); if (auto* A = Cast<UBakuAnim>(C->GetAnimInstance())) A->Dress(O->GetBoolField(TEXT("female"))); return true;
}
FVector ABakuPeople::Focus() const { FVector Door; if (ABakuRooms::Inside(this, Door)) return Door; const APlayerController* C = UGameplayStatics::GetPlayerController(this, 0); if (!C) return FVector::ZeroVector; if (C->GetPawn() && !C->GetViewTarget()->IsA(ACameraActor::StaticClass())) return C->GetPawn()->GetActorLocation(); return C->PlayerCameraManager->GetCameraLocation(); }
void ABakuPeople::BeginPlay()
{
	Super::BeginPlay(); if (!Models()) { UE_LOG(LogTemp, Warning, TEXT("BAKU no people models")); SetActorTickEnabled(false); return; }
	for (int32 I = 0; I < Count; I++) { auto* C = NewObject<USkeletalMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; C->bEnableUpdateRateOptimizations = true; C->SetCullDistance(14000); C->RegisterComponent(); Dress(C, I); C->SetWorldScale3D(FVector(FMath::FRandRange(.95f, 1.04f))); Bodies.Add(C); FPerson P; P.Pace = FMath::FRandRange(1.05f, 1.55f); P.Side = (I % 5 - 2) * .33f + FMath::FRandRange(-.08f, .08f); List.Add(P); Spawn(I, 6); }
	UE_LOG(LogTemp, Display, TEXT("BAKU people: %d figures, %d models"), List.Num(), Models());
}
bool ABakuPeople::Spawn(int32 I, float Min)
{
	const auto& C = Baku::City(); FPerson& P = List[I]; const FVector F = Focus();
    if (P.Companion>=0) P.Side=-.33f;
    P.Companion = -1;
    // Eyni yol üzrə yanaşı gəzən piyadalar maneələrdən ayrı keçirlər.
    if (I % 5 == 1 && Baku::StreetZone(F))
    {
        const FPerson& Lead = List[I-1];
        const double D2 = FVector::DistSquared2D(Lead.Pos,F);
        if (Lead.From >= 0 && D2 > FMath::Square(Min*100.) && D2 < 11000.*11000. && Lead.Dodge <= 0)
        {
            const FVector Forward = (C.Paths[Lead.To]-C.Paths[Lead.From]).GetSafeNormal2D();
            const FVector At = Lead.Pos + FVector(-Forward.Y,Forward.X,0)*83. - Forward*22.;
            bool Clear = !Forward.IsNearlyZero();
            for(int J=0; J<List.Num(); ++J)
                if (J!=I && J!=I-1 && FVector::DistSquared(At,List[J].Pos)<8100.) Clear=false;
            if(Clear)
            {
                P.From=Lead.From; P.To=Lead.To; P.Speed=Lead.Speed; P.Yaw=Lead.Yaw; P.Wait=Lead.Wait; P.Dodge=0;
                P.Companion=I-1;
                P.Side=Lead.Side+.83f;
                P.Pos=At;
                return true;
            }
        }
    }
    int32 N = -1; for (int32 K = 0; K < 8; K++) { N = C.PathNear(F, Min * 100, 11000); if (N < 0) continue; bool bFree = true; for (int32 J = 0; J < List.Num(); J++) if (J != I && FVector::DistSquared(List[J].Pos, C.Paths[N]) < 3e4) { bFree = false; break; } if (bFree) break; N = -1; }
	if (N < 0) { P.Pos = FVector(0, 0, -5e5); P.From = -1; Bodies[I]->SetWorldLocation(P.Pos); return false; } P.From = N; P.To = C.Links[N][FMath::RandHelper(C.Links[N].Num())]; P.Pos = C.Paths[N]; P.Speed = P.Pace; P.Wait = FMath::FRand() < .12f ? FMath::FRandRange(3.f, 14.f) : 0; P.Dodge = 0; const FVector D = C.Paths[P.To] - P.Pos; P.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); return true;
}
float ABakuPeople::RoadLimit(const FVector& At, const FVector& Forward, float Speed, float Length, float Width) const
{
    float Limit = 999.f;
    const FVector Axis = Forward.GetSafeNormal2D();
    const FVector Right(-Axis.Y, Axis.X, 0);
    for (const FPerson& P : List)
    {
        if (P.From < 0 || FVector::DistSquared2D(P.Pos, At) > 36000000.) continue;
        const FVector Offset = (P.Pos - At) * .01;
        const double Along = FVector::DotProduct(Offset, Axis);
        const double Side = FVector::DotProduct(Offset, Right);
        if (Along < 0 || FMath::Abs(Side) > 10.) continue;
        const double V = FVector::DotProduct(FRotator(0, P.Yaw, 0).Vector(), Right) * P.Speed;
        Limit = FMath::Min(Limit, BakuStreet::YieldLimit(Along, Side, Offset.Z, V, Speed, Length * .5, Width * .5));
        if (Limit <= 0) break;
    }
    return Limit;
}
void ABakuPeople::Tick(float Delta)
{
	Super::Tick(Delta); const auto& C = Baku::City(); const float Dt = FMath::Min(Delta, .05f); const FVector Me = Focus(); const APawn* PP = UGameplayStatics::GetPlayerPawn(this, 0); const ABakuCar* Car = Cast<ABakuCar>(PP);
	for (int32 I = 0; I < List.Num(); I++)
	{
		FPerson& P = List[I]; if (P.From < 0 || FVector::DistSquared2D(P.Pos, Me) > FMath::Square(13000.)) { if (!Spawn(I, 45)) continue; }
		float Want = P.Pace;
        if (P.Companion >= 0)
        {
            const FPerson& Lead = List[P.Companion];
            const double Gap = FVector::Distance(P.Pos,Lead.Pos);
            if (Lead.From<0 || Gap>270 || P.Dodge>0 || Lead.Dodge>0 || (Lead.From!=P.From && Lead.From!=P.To))
                { P.Companion=-1; P.Side=-.33f; }
            else
            {
                P.Wait=Lead.Wait;
                Want=FMath::Clamp(Lead.Pace+float(Gap-86.)*.003f, .95f, 1.8f);
            }
        }
        const FVector A = C.Paths[P.From], B = C.Paths[P.To]; FVector Dir = B - A; Dir.Z = 0; const FVector DN = Dir.GetSafeNormal(), Right(-DN.Y, DN.X, 0); FVector To = B + Right * P.Side * 100 - P.Pos; To.Z = 0;
		if (P.Wait > 0) { P.Wait -= Dt; Want = 0; } else if (To.Size() < 45 || (FVector::DotProduct(To, Dir) < 0 && To.Size() < 300)) { const auto& L = C.Links[P.To]; int32 N = P.From; if (L.Num() > 1) for (int32 K = 0; K < 6 && N == P.From; K++) N = L[FMath::RandHelper(L.Num())]; if (P.Companion>=0)
            {
                const FPerson& Lead = List[P.Companion];
                if (Lead.From==P.To) N=Lead.To;
                else { Want=0; N=-1; }
            }
            if (N>=0) { P.From = P.To; P.To = N; } if (FMath::FRand() < .012f) P.Wait = FMath::FRandRange(3.f, 12.f); }
		if (Car && FMath::Abs(Car->GetActorLocation().Z - P.Pos.Z) < 220.) { FVector R = (P.Pos - Car->GetActorLocation()) / 100, V = Car->GetVelocity() / 100; R.Z = V.Z = 0; const FVector VN = V.GetSafeNormal(); const float Al = FVector::DotProduct(R, VN); if (V.Size() > 3 && Al > -2 && Al < 4 + V.Size() * .9f && (R - VN * Al).Size() < 2.2f) { const FVector S(-VN.Y, VN.X, 0); P.Away = FVector::DotProduct(R, S) > 0 ? S : -S; P.Dodge = .8f; } }
		auto Push = [&](const FVector& Q, float Reach) { FVector S = (P.Pos - Q) / 100; if (FMath::Abs(S.Z) > 1.8) return; S.Z = 0; const float M = S.SizeSquared(); if (M < Reach * Reach && M > 1e-5f) P.Pos += S.GetSafeNormal() * (Reach - FMath::Sqrt(M)) * 250 * Dt; }; for (int32 J = 0; J < List.Num(); J++) if (J != I) Push(List[J].Pos, .65f); if (PP && !Car) Push(PP->GetActorLocation(), .8f);
		FVector H = To.IsNearlyZero(1.) ? FRotator(0, P.Yaw, 0).Vector() : To.GetSafeNormal(); if (P.Dodge > 0) { P.Dodge -= Dt; H = P.Away; Want = 4.6f; P.Wait = 0; } P.Speed = FMath::FInterpConstantTo(P.Speed, Want, Dt, P.Dodge > 0 ? 20 : 3);
		if (P.Speed > .05f) P.Yaw += FMath::FindDeltaAngleDegrees(P.Yaw, FMath::RadiansToDegrees(FMath::Atan2(H.Y, H.X))) * (1 - FMath::Exp(-7 * Dt)); P.Pos += H * P.Speed * Dt * 100; const double L = Dir.Size(), F = L > 10 ? FMath::Clamp(FVector::DotProduct(P.Pos - A, DN) / L, 0., 1.) : 0; P.Pos.Z = FMath::Lerp(P.Pos.Z, FMath::Lerp(A.Z, B.Z, F), 1 - FMath::Exp(-9 * Dt));
		Bodies[I]->SetWorldLocationAndRotation(P.Pos, FRotator(0, P.Yaw - 90, 0)); if (auto* An = Cast<UBakuAnim>(Bodies[I]->GetAnimInstance())) An->Speed = P.Speed;
	}
}
