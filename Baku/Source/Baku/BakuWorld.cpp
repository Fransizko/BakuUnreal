#include "BakuWorld.h"
#include "Engine/Engine.h"
#include "BakuCity.h"
#include "BakuRooms.h"
#include "BakuTraffic.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include "Materials/MaterialInterface.h"
#include "BayilDetail.inl"
#include "CenterDetail.inl"
#include "StreetDetail.inl"
using namespace Baku;
// metres: full blocks come at the first number and go at the second; the same for the light ones
static const double NearIn = 560, NearOut = 760, FarIn = 8200, FarOut = 9000;
static FSoftObjectPath Piece(int32 Region, const TCHAR* Kind, int32 X, int32 Y) { const FString N = FString::Printf(TEXT("%s_%d_%d"), Kind, X, Y).Replace(TEXT("-"), TEXT("m")); return FSoftObjectPath(FString::Printf(TEXT("/Game/World/%s/%s.%s"), *City().Regions[Region], *N, *N)); }
static float Seen(const FString& K) { static const TSet<FString> Trees = { TEXT("broadleaf"), TEXT("pine"), TEXT("palm"), TEXT("cypress"), TEXT("eldar"), TEXT("olive") }, Tall = { TEXT("lamp"), TEXT("signal"), TEXT("shelter"), TEXT("flagpole"), TEXT("chandelier") }; return Trees.Contains(K) ? 900 : K.StartsWith(TEXT("L_")) ? 260 : K.StartsWith(TEXT("tank")) ? 600 : Tall.Contains(K) ? 400 : 160; }

ABakuWorld::ABakuWorld() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Static); }
ABakuWorld* ABakuWorld::Get(const UObject* O)
{
	static TWeakObjectPtr<ABakuWorld> W; UWorld* G = O ? O->GetWorld() : nullptr; if (!G || FParse::Param(FCommandLine::Get(), TEXT("BakuEmpty"))) return nullptr; if (!W.IsValid() || W->GetWorld() != G) { TActorIterator<ABakuWorld> I(G); W = I ? *I : G->SpawnActor<ABakuWorld>(); } return W.Get();
}
FVector ABakuWorld::Focus() const
{
	FVector Door; if (ABakuRooms::Inside(this, Door)) return Door; const auto* PC = UGameplayStatics::GetPlayerController(this, 0); if (!PC) return FVector::ZeroVector; const APawn* P = PC->GetPawn(); return P && PC->GetViewTarget() && !PC->GetViewTarget()->IsA(ACameraActor::StaticClass()) ? P->GetActorLocation() : PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
}
double ABakuWorld::Away(int32 B, const FVector& At) const { const FVector G = ToGame(At); const FIntPoint K = City().Blocks[B].Key; const double X = FMath::Max3(K.X * BlockSize - G.X, G.X - (K.X + 1) * BlockSize, 0.), Z = FMath::Max3(K.Y * BlockSize - G.Z, G.Z - (K.Y + 1) * BlockSize, 0.); return FMath::Sqrt(X * X + Z * Z); }
UStaticMeshComponent* ABakuWorld::Put(UStaticMesh* M, const FVector& At, bool bSolid)
{
	auto* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Static); C->SetStaticMesh(M); C->SetWorldLocation(At); if (bSolid) C->SetCollisionProfileName(TEXT("BlockAll")); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(RootComponent); return C;
}
void ABakuWorld::Ask(int32 I, FState& S, bool bFar)
{
	const FBlock& B = City().Blocks[I]; TArray<FSoftObjectPath> L; if (bFar) for (int32 R : B.Far) L.Add(Piece(R, TEXT("Block"), B.Key.X, B.Key.Y)); else { for (auto& T : B.Tiles) L.Add(Piece(T.Z, TEXT("City"), T.X, T.Y)); }
	(bFar ? S.Far : S.Near) = 1; if (L.Num()) (bFar ? S.FarHandle : S.NearHandle) = UAssetManager::GetStreamableManager().RequestAsyncLoad(L, FStreamableDelegate(), bFar ? 0 : 100);
}
void ABakuWorld::PutFar(int32 I, FState& S)
{
	const FBlock& B = City().Blocks[I]; for (int32 R : B.Far) if (auto* M = Cast<UStaticMesh>(Piece(R, TEXT("Block"), B.Key.X, B.Key.Y).ResolveObject())) { auto* C = Put(M, ToWorld(B.Key.X * BlockSize, 0, B.Key.Y * BlockSize), false); C->SetVisibility(S.Near < 3); C->SetCastShadow(false); C->RegisterComponent(); S.FarParts.Add(C); } S.Far = 2; FarCount++;
}
// one piece at a time: ground and houses, then small things, then trees and lamps, then parked cars. True when the block is complete.
bool ABakuWorld::NearStep(int32 I, FState& S)
{
	const FBlock& B = City().Blocks[I]; int32 K = S.Step++;
	if (K < B.Tiles.Num()) { const auto& T = B.Tiles[K]; if (auto* M = Cast<UStaticMesh>(Piece(T.Z, TEXT("City"), T.X, T.Y).ResolveObject())) { auto* C = Put(M, ToWorld(T.X * 240., 0, T.Y * 240.), true); C->RegisterComponent(); S.NearParts.Add(C); } else UE_LOG(LogTemp, Warning, TEXT("BAKU piece missing %s"), *Piece(T.Z, TEXT("City"), T.X, T.Y).ToString()); return false; }
	if (K == B.Tiles.Num()) { S.Near = 3; S.Placed = GFrameCounter; for (auto& C : S.FarParts) if (C.IsValid()) C->SetVisibility(false); return false; } K -= B.Tiles.Num() + 1;
	if (K < B.Things.Num())
	{
		const FThing& T = B.Things[K]; const FString& N = City().Kinds[T.Kind]; if (auto* M = ABakuTraffic::Mesh(TEXT("Prop_") + N, TEXT("Props"))) { auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Static); C->SetupAttachment(RootComponent); C->SetStaticMesh(M); const float D = Seen(N) * 100; C->SetCullDistances(D * .85f, D); const bool bSolid = !N.StartsWith(TEXT("L_")) && N != TEXT("jet"); C->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); TArray<FTransform> L; L.Reserve(T.At.Num()); for (int32 J = 0; J < T.At.Num(); J++) L.Add(FTransform(FRotator(0, FMath::RadiansToDegrees(T.SizeYaw[J].Y), 0), ToWorld(T.At[J].X, T.At[J].Y, T.At[J].Z), FVector(T.SizeYaw[J].X)));
        if (N==TEXT("lamp")) CenterDetail::Lanterns(this,L,S.Things);
        CenterDetail::Furniture(this,N,L,S.Things);
        if (!L.IsEmpty()) { C->AddInstances(L, false, true); C->RegisterComponent(); S.Things.Add(C); } } return false;
	}
	// new ground answers questions about its height only some frames later
	if (GFrameCounter < S.Placed + 5) { S.Step--; return true; }
	if (auto* T = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass()))) T->ParkBlock(I); S.Near = 4; NearCount++; return true;
}
void ABakuWorld::DropNear(int32 I, FState& S)
{
	if (S.Near == 4) { NearCount--; if (auto* T = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass()))) T->ClearBlock(I); } for (auto* L : { &S.NearParts, &S.Things }) { for (auto& C : *L) if (C.IsValid()) C->DestroyComponent(); L->Reset(); } if (S.NearHandle) { S.NearHandle->CancelHandle(); S.NearHandle.Reset(); } DropTrim(S); S.Near = 0; S.Step = 0; for (auto& C : S.FarParts) if (C.IsValid()) C->SetVisibility(true);
}
void ABakuWorld::DropTrim(FState& S) { for (auto& C : S.TrimParts) if (C.IsValid()) C->DestroyComponent(); S.TrimParts.Reset(); if (S.TrimHandle) { S.TrimHandle->CancelHandle(); S.TrimHandle.Reset(); } S.Trim = 0; }
void ABakuWorld::DoTrim(int32 I, FState& S, double D)
{
	const FBlock& B = City().Blocks[I]; if (S.Trim && D > 430) { DropTrim(S); return; } if (!S.Trim && S.Near >= 3 && D < 340 && B.Fine.Num()) { TArray<FSoftObjectPath> L; for (auto& T : B.Fine) L.Add(Piece(T.Z, TEXT("Fine"), T.X, T.Y)); S.TrimHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(L, FStreamableDelegate(), 60); S.Trim = 1; }
	if (S.Trim == 1 && (!S.TrimHandle || S.TrimHandle->HasLoadCompleted())) { for (auto& T : B.Fine) if (auto* M = Cast<UStaticMesh>(Piece(T.Z, TEXT("Fine"), T.X, T.Y).ResolveObject())) { auto* C = Put(M, ToWorld(T.X * 240., 0, T.Y * 240.), true); C->LDMaxDrawDistance = 32000; C->RegisterComponent(); S.TrimParts.Add(C); } BayilDetail::Place(this, B.Key, S.TrimParts); CenterDetail::Place(this, B.Key, S.TrimParts); S.Trim = 2; }
}
void ABakuWorld::DropFar(FState& S) { if (S.Far == 2) FarCount--; for (auto& C : S.FarParts) if (C.IsValid()) C->DestroyComponent(); S.FarParts.Reset(); if (S.FarHandle) { S.FarHandle->CancelHandle(); S.FarHandle.Reset(); } S.Far = 0; }
void ABakuWorld::Want(const FVector& At)
{
	const auto& C = City(); TArray<TPair<double, int32>> L; for (int32 I = 0; I < C.Blocks.Num(); I++) { const double D = Away(I, At); FState* S = States.Find(I); if (D > FarOut) { if (S) { DropNear(I, *S); DropFar(*S); States.Remove(I); } continue; } if (S && S->Near && D > NearOut) DropNear(I, *S); if ((D < NearIn && (!S || !S->Near)) || (D < FarIn && (!S || !S->Far))) L.Add({ D, I }); }
	L.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; }); int32 Busy = 0; for (auto& P : States) Busy += (P.Value.Near == 1) * 4 + (P.Value.Far == 1); for (auto& Q : L) { FState& S = States.FindOrAdd(Q.Value); if (Q.Key < NearIn && !S.Near) { Ask(Q.Value, S, false); Busy += 4; } if (!S.Far && Busy < 60) { Ask(Q.Value, S, true); Busy++; } }
}
void ABakuWorld::Work(double Seconds)
{
	const double End = FPlatformTime::Seconds() + Seconds; const FVector At = Focus(); auto Done = [](const TSharedPtr<FStreamableHandle>& H) { return !H || H->HasLoadCompleted(); };
	TArray<TPair<double, int32>> L; for (auto& P : States) if ((P.Value.Near > 0 && P.Value.Near < 4 && Done(P.Value.NearHandle)) || (P.Value.Far == 1 && Done(P.Value.FarHandle))) L.Add({ Away(P.Key, At), P.Key }); L.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
	// uzaq parçalar yaxından uzağa görünür: qabaqdakı təpə hazır olmamış arxadakı qüllə göydə asılı qalmasın
	double Edge = 1e18; for (auto& P : States) if (P.Value.Far == 1 && !Done(P.Value.FarHandle)) Edge = FMath::Min(Edge, Away(P.Key, At)); Edge += BlockSize;
	// first something to stand on everywhere near, then the rest
	for (auto& Q : L) { FState& S = States[Q.Value]; if (S.Near > 0 && S.Near < 3 && Done(S.NearHandle)) while (S.Near < 3) { NearStep(Q.Value, S); if (FPlatformTime::Seconds() > End) return; } if (S.Far == 1 && Q.Key <= Edge && Done(S.FarHandle)) { PutFar(Q.Value, S); if (FPlatformTime::Seconds() > End) return; } }
	for (auto& Q : L) { FState& S = States[Q.Value]; if (S.Near == 3) while (!NearStep(Q.Value, S)) if (FPlatformTime::Seconds() > End) return; }
}
void ABakuWorld::Rush(const FVector& At)
{
	const double T0 = FPlatformTime::Seconds();
	// after a far jump the old neighbourhood leaves the graphics card first: both together do not fit into 6 GB
	{ int32 Left = 0; TArray<int32> Out; for (auto& P : States) { const double D = Away(P.Key, At); if (P.Value.Near && D > NearOut) { DropNear(P.Key, P.Value); Left++; } if (D > FarOut) { DropFar(P.Value); Out.Add(P.Key); } } for (int32 I : Out) States.Remove(I); if (Left > 3 && GEngine) GEngine->ForceGarbageCollection(true); }
	Want(At); for (auto& P : States) if (P.Value.Near == 1 && P.Value.NearHandle && Away(P.Key, At) < 420) P.Value.NearHandle->WaitUntilComplete(); for (auto& P : States) if (P.Value.Near && P.Value.Near < 4 && Away(P.Key, At) < 420) while (!NearStep(P.Key, P.Value)) {} UE_LOG(LogTemp, Display, TEXT("BAKU surroundings ready in %.2f s, %d full blocks"), FPlatformTime::Seconds() - T0, NearCount);
}
bool ABakuWorld::Solid(const FVector& At) const { const int32* I = City().BlockAt.Find(BlockOf(At)); if (!I) return true; const FState* S = States.Find(*I); return S && S->Near >= 3 && GFrameCounter >= S->Placed + 5; }
bool ABakuWorld::Settled(const FVector& At) const { for (int32 I = 0; I < City().Blocks.Num(); I++) { const double D = Away(I, At); if (D > 3000) continue; const FState* S = States.Find(I); if (!S || S->Far < 2 || (D < NearIn && S->Near < 4)) return false; } return true; }
bool ABakuWorld::Ground(const FVector& At, FVector& Out) const
{
	FCollisionQueryParams Q(NAME_None, true); for (auto& P : States) for (auto& C : P.Value.Things) if (C.IsValid()) Q.AddIgnoredComponent(C.Get()); FHitResult H; if (!GetWorld()->LineTraceSingleByChannel(H, FVector(At.X, At.Y, 60000), FVector(At.X, At.Y, -5000), ECC_Visibility, Q)) return false; Out = H.ImpactPoint; return true;
}
void ABakuWorld::Tick(float Delta) { Super::Tick(Delta);
    if(!StreetDetails) StreetDetails=MakeShared<FBakuStreetDetail>();
    StreetDetails->Update(this,Focus());
    if ((Next -= Delta) <= 0) { Next = .2f; Want(Focus()); const FVector At = Focus(); for (auto& P : States) if (P.Value.Near >= 3 || P.Value.Trim) DoTrim(P.Key, P.Value, Away(P.Key, At)); } Work(.0035); }
