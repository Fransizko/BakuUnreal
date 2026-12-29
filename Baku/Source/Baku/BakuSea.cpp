#include "BakuSea.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

ABakuSea::ABakuSea()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Water = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Water")); RootComponent = Water; Water->SetMobility(EComponentMobility::Movable);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision); Water->SetGenerateOverlapEvents(false); Water->SetCastShadow(false); Water->bAffectDistanceFieldLighting = false; Water->bAffectDynamicIndirectLighting = false; Water->bVisibleInRayTracing = false;
}

void ABakuSea::BeginPlay()
{
	Super::BeginPlay();
	auto* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_BakuWater.M_BakuWater"));
	if (!Look) { UE_LOG(LogTemp, Warning, TEXT("BAKU sea: M_BakuWater is missing, the flat sea stays")); SetActorTickEnabled(false); return; }
	// halqalar: aralıq məsafənin 3,3 %-i, 200 dilim
	constexpr int32 Slices = 200; constexpr float First = 40, Last = 42000 * 100.f, Grow = 1.033f; TArray<float> R; for (float Q = First; Q < Last; Q *= Grow) R.Add(Q); R.Add(Last);
	FMeshDescription D; FStaticMeshAttributes At(D); At.Register(); auto Pos = At.GetVertexPositions(); auto Nor = At.GetVertexInstanceNormals(); auto Tan = At.GetVertexInstanceTangents(); auto Sig = At.GetVertexInstanceBinormalSigns(); auto Uv = At.GetVertexInstanceUVs(); auto Slot = At.GetPolygonGroupMaterialSlotNames();
	const int32 Count = 1 + R.Num() * Slices; D.ReserveNewVertices(Count); D.ReserveNewVertexInstances(Count); D.ReserveNewTriangles(R.Num() * Slices * 2); const FPolygonGroupID G = D.CreatePolygonGroup(); Slot[G] = TEXT("Water"); TArray<FVertexInstanceID> Id; Id.Reserve(Count);
	auto Put = [&](float X, float Y) { const FVertexID V = D.CreateVertex(); Pos[V] = FVector3f(X, Y, 0); const FVertexInstanceID I = D.CreateVertexInstance(V); Nor[I] = FVector3f(0, 0, 1); Tan[I] = FVector3f(1, 0, 0); Sig[I] = 1; Uv.Set(I, 0, FVector2f(X, Y) / 10000); Id.Add(I); };
	Put(0, 0); for (const float Q : R) for (int32 S = 0; S < Slices; S++) { const float A = S * UE_TWO_PI / Slices; Put(FMath::Cos(A) * Q, FMath::Sin(A) * Q); }
	auto Tri = [&](int32 A, int32 B, int32 C) { D.CreateTriangle(G, { Id[A], Id[B], Id[C] }); };
	for (int32 S = 0; S < Slices; S++) { const int32 N = (S + 1) % Slices; Tri(0, 1 + N, 1 + S); for (int32 K = 0; K + 1 < R.Num(); K++) { const int32 A = 1 + K * Slices + S, B = 1 + K * Slices + N, C = A + Slices, E = B + Slices; Tri(A, B, E); Tri(A, E, C); } }
	Net = NewObject<UStaticMesh>(this, TEXT("SeaNet")); Net->GetStaticMaterials().Add(FStaticMaterial(Look, FName(TEXT("Water")))); Net->NeverStream = true;
	UStaticMesh::FBuildMeshDescriptionsParams P; P.bBuildSimpleCollision = false; P.bFastBuild = true; P.bCommitMeshDescription = false; Net->BuildFromMeshDescriptions({ &D }, P);
	Water->SetStaticMesh(Net); Water->SetMaterial(0, Look);
	UE_LOG(LogTemp, Display, TEXT("BAKU sea: %d rings, %d triangles"), R.Num(), D.Triangles().Num());
}

void ABakuSea::HideFlat() { bFlat = false; for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It) if (It->GetActorScale3D().X > 1000) It->SetActorHiddenInGame(true); UE_LOG(LogTemp, Display, TEXT("BAKU sea: water drawn after %.1f s"), GetWorld()->GetRealTimeSeconds()); }

void ABakuSea::Tick(float Delta)
{
	Super::Tick(Delta);
	if (bFlat) { Shown = Water->SceneProxy && Water->WasRecentlyRendered(.2f) ? Shown + Delta : 0; if (Shown > .15f) HideFlat(); }
	if (auto* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) { const FVector C = PC->PlayerCameraManager->GetCameraLocation(); SetActorLocation(FVector(C.X, C.Y, 0)); }
}
