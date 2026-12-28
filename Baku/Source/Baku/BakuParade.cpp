#include "BakuParade.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuTraffic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

void ABakuParade::BeginPlay()
{
	Super::BeginPlay(); auto Put = [this](UStaticMesh* M, const FTransform& T) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(M); C->SetWorldTransform(T); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); return C; };
	auto* Floor = Put(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), FTransform(FQuat::Identity, FVector(0, 0, 59990), FVector(400, 600, .2))); Floor->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_AutoGlass.M_AutoGlass"))); Floor->SetMaterial(0, nullptr);
	const auto& L = Baku::City().Cars; FRandomStream R(5); for (int32 I = 0; I < L.Num(); I++) { const auto& M = L[I]; const FTransform T(FRotator(0, 35, 0), FVector((I % 6) * -560., (I / 6) * 1500., 60000)); const FLinearColor K = Baku::PaintFor(M.Colors, R); auto* B = Put(ABakuTraffic::Mesh(TEXT("Car_") + M.Id), T); if (M.Room) Put(ABakuTraffic::Mesh(TEXT("Room_") + M.Id), T); ABakuCar::Dress(B, K, M.Room, I / 90.f); for (int32 W = 0; W < 4; W++) { const bool bLeft = W % 2 == 0; Put(ABakuTraffic::Mesh(TEXT("Wheel_") + M.Id), FTransform(FQuat(FVector::UpVector, bLeft ? UE_PI : 0), FVector((bLeft ? 1 : -1) * M.Track * 100, (W < 2 ? M.AxleF : M.AxleR) * 100, M.Radius * 100)) * T); } }
	UE_LOG(LogTemp, Display, TEXT("BAKU parade %d"), L.Num());
}
