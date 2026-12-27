#include "BakuLanes.h"
#include "BakuCity.h"
#include "BakuTraffic.h"
#include "BakuWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using namespace Baku;
static const double CellSize = 12000, Seen = 26000, Forget = 34000, Step = 300;

ABakuLanes::ABakuLanes() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

// Faylda küçənin nömrəsi yox, yeri yazılıb: şəhər yenidən yığılanda nömrələr dəyişir, yerlər isə qalır.
const TMap<int32, int32>& ABakuLanes::All()
{
	static TMap<int32, int32> L; static bool bRead = false; const FCity& C = City(); if (bRead || !C.Edges.Num()) return L; bRead = true;
	FString S; TArray<TSharedPtr<FJsonValue>> J; if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/busLanes.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J)) { UE_LOG(LogTemp, Warning, TEXT("BAKU bus lanes: no data")); return L; }
	int32 Lost = 0;
	for (const auto& V : J)
	{
		const auto& P = V->AsArray(); if (P.Num() < 4) continue; const FVector A = ToWorld(P[0]->AsNumber(), 0, P[1]->AsNumber()), B = ToWorld(P[2]->AsNumber(), 0, P[3]->AsNumber()), M = (A + B) / 2; int32 Found = -1;
		if (const auto* G = C.EdgeGrid.Find(FIntPoint(FMath::FloorToInt32(M.X / 6000), FMath::FloorToInt32(M.Y / 6000)))) for (int32 I : *G) if (FVector::DistSquared2D(C.Nodes[C.Edges[I].A], A) < 900 && FVector::DistSquared2D(C.Nodes[C.Edges[I].B], B) < 900) { Found = I; break; }
		if (Found >= 0) L.Add(Found, P.Num() > 4 ? (int32)P[4]->AsNumber() : 0); else Lost++;
	}
	UE_LOG(LogTemp, Display, TEXT("BAKU bus lanes: %d streets, %d not found"), L.Num(), Lost); return L;
}
/** Yolayrıcının yarısı, m; küçənin ortasındakı nöqtədə 0. */
float ABakuLanes::Corner(int32 Node) { const auto& T = ABakuTraffic::NodeHalf; return T.IsValidIndex(Node) ? T[Node] : 0; }
bool ABakuLanes::Bus(int32 Edge) { return All().Contains(Edge); }
int32 ABakuLanes::Mine(int32 Edge) { const FStreet& E = City().Edges[Edge]; const int32 N = FMath::Max(1, E.Lanes); return FMath::Clamp(E.Direction > 0 ? E.Direction : E.One ? N : FMath::Max(1, N / 2), 1, N); }
float ABakuLanes::Offset(int32 Edge, int32 Lane)
{
	const FStreet& E = City().Edges[Edge]; const int32 N = FMath::Max(1, E.Lanes); if (N < 2) return E.One ? 0.f : E.W * .25f; /* dar ikitərəfli küçə: hərə öz sağında */ const int32 All2 = Mine(Edge), Own = Cars(Edge), K = Lane < 0 ? 0 : FMath::Min(Lane, Own - 1) + All2 - Own; return E.W / 2 - .3f - (K + .5f) * (E.W - .6f) / N;
}

// Hansı küçədə nə çəkiləcək: xətt bütün zolaq boyu, yazı isə yolayrıcından sonra və hər 90 metrdən bir.
void ABakuLanes::Plan()
{
	bPlanned = true; const FCity& C = City(); const TMap<int32, int32>& L = All(); TMap<int32, int32> From; TSet<int32> Later; auto Dir = [&C](int32 I) { return (C.Nodes[C.Edges[I].B] - C.Nodes[C.Edges[I].A]).GetSafeNormal2D(); };
	for (const auto& Q : L) { const int32 I = Q.Key; int32 Best = -1; double BD = .75; for (int32 K : C.Out[C.Edges[I].B]) if (L.Contains(K)) { const double D = FVector::DotProduct(Dir(I), Dir(K)); if (D > BD) { BD = D; Best = K; } } if (Best >= 0) { From.Add(I, Best); Later.Add(Best); } }
	TSet<int32> Used; auto Add = [&](int32 I, float At, bool bWord) { const FVector A = C.Nodes[C.Edges[I].A], P = A + (C.Nodes[C.Edges[I].B] - A) * .5; Marks.FindOrAdd(FIntPoint(FMath::FloorToInt32(P.X / CellSize), FMath::FloorToInt32(P.Y / CellSize))).Add({ I, At, bWord }); };
	auto Walk = [&](int32 I)
	{
		float Since = 1e3f; // son yazıdan sonrakı yol
		for (; I >= 0 && !Used.Contains(I); I = From.Contains(I) ? From[I] : -1)
		{
			Used.Add(I); Add(I, 0, false); const FStreet& E = C.Edges[I]; const float Long = FVector::Dist2D(C.Nodes[E.A], C.Nodes[E.B]) / 100; const float Free = Corner(E.A) > 0 ? Corner(E.A) + 9 : 4; if (Corner(E.A) > 0) Since = FMath::Max(Since, 60.f);
			for (float S = Free; S < Long - 8 - Corner(E.B); S += 1) { if (Since + S < 90) continue; Add(I, S, true); if (S + 5.5f < Long - 6 - Corner(E.B)) Add(I, S + 5.5f, true); Since = -S; } Since += Long;
		}
	};
	for (const auto& Q : L) if (!Later.Contains(Q.Key)) Walk(Q.Key); for (const auto& Q : L) Walk(Q.Key);
}
bool ABakuLanes::Road(const FVector& At, FVector& Hit, FVector& Up) const
{
	FHitResult H; FCollisionQueryParams Ask(NAME_None, true, this); if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) Ask.AddIgnoredActor(P); if (!GetWorld()->LineTraceSingleByChannel(H, At + FVector(0, 0, 420), At - FVector(0, 0, 420), ECC_Visibility, Ask) || H.ImpactNormal.Z < .85f) return false; Hit = H.ImpactPoint; Up = H.ImpactNormal; return true;
}
// Hərflər trafaret kimi: en və hündürlük 0..1, hərəkət istiqamətində yuxarı.
static const TArray<TArray<FVector2f>>& Letters(int32 I)
{
	static const TArray<TArray<FVector2f>> L[3] = {
		{ { { .06f, 0 }, { .06f, 1 } }, { { .28f, 1 }, { .78f, 1 }, { .97f, .87f }, { .97f, .66f }, { .8f, .53f }, { .28f, .53f } }, { { .8f, .5f }, { 1, .37f }, { 1, .14f }, { .8f, 0 }, { .28f, 0 } } },
		{ { { .02f, 1 }, { .02f, .2f }, { .22f, 0 }, { .4f, 0 } }, { { .6f, 0 }, { .78f, 0 }, { .98f, .2f }, { .98f, 1 } } },
		{ { { .98f, .8f }, { .8f, 1 }, { .2f, 1 }, { .02f, .84f }, { .02f, .66f }, { .22f, .54f }, { .42f, .52f } }, { { .58f, .48f }, { .78f, .46f }, { .98f, .34f }, { .98f, .16f }, { .8f, 0 }, { .2f, 0 }, { .02f, .2f } } } };
	return L[I];
}
bool ABakuLanes::Paint(const FMark& M, TArray<FTransform>& Out, int32& Budget)
{
	const FCity& C = City(); const FStreet& E = C.Edges[M.Edge]; const FVector A = C.Nodes[E.A], B = C.Nodes[E.B], D = (B - A).GetSafeNormal2D(), R(-D.Y, D.X, 0); const float Long = FVector::Dist2D(A, B) / 100, Lane = (E.W - .6f) / FMath::Max(1, E.Lanes); const double Tilt = (B.Z - A.Z) / FMath::Max(1., FVector::Dist2D(A, B));
	auto At = [&](float S, float Side) { return A + D * S * 100 + R * Side * 100 + FVector(0, 0, Tilt * S * 100); };
	auto Bar = [&Out](const FVector& P, const FVector& Q, const FVector& Up, float Wide) { const FVector X = Q - P; if (X.SizeSquared() < 4) return; Out.Emplace(FRotationMatrix::MakeFromXZ(X, Up).ToQuat(), (P + Q) / 2, FVector(X.Size() / 100, Wide, .004f)); };
	if (M.bWord)
	{
		const float Mid = ABakuLanes::Offset(M.Edge, -1), Wide = FMath::Min(2.3f, Lane - .7f), High = 1.7f; if (Wide < 1.4f) return true; FVector P[3], Up; Budget -= 3; if (!Road(At(M.At, Mid), P[0], Up) || !Road(At(M.At + High, Mid), P[1], Up) || !Road(At(M.At + High / 2, Mid + Wide / 2), P[2], Up)) return false;
		const FVector Y = (P[1] - P[0]) / High, Side = (P[2] - (P[0] + P[1]) / 2) / (Wide / 2), N = FVector::CrossProduct(Y, Side).GetSafeNormal(), Z = N.Z < 0 ? -N : N; const float One = Wide * .27f, Gap = Wide * .095f;
		for (int32 K = 0; K < 3; K++) for (const auto& Line : Letters(K)) for (int32 I = 0; I + 1 < Line.Num(); I++) { auto Q = [&](const FVector2f& V) { return P[0] + Side * (-Wide / 2 + K * (One + Gap) + V.X * One) + Y * V.Y * High + Z * 2.6; }; const FVector U = Q(Line[I]), W = Q(Line[I + 1]), X = (W - U).GetSafeNormal() * 5; Bar(U - X, W + X, Z, .15f); }
		return true;
	}
	// xətt: yolayrıcının içində yoxdur, ondan əvvəlki 14 metr qırıqdır ki, sağa dönən maşın keçə bilsin
	const int32 Zebra = All().FindRef(M.Edge); const float CA = Corner(E.A), CB = Corner(E.B), S0 = FMath::Max(CA > 0 ? CA + 1 : 0.f, Zebra & 1 ? 2.4f : 0.f), S1 = Long - FMath::Max(CB > 0 ? CB + 1 : 0.f, Zebra & 2 ? 3.4f : 0.f), Cut = CB > 0 ? FMath::Max(S0, S1 - 14) : S1; if (S1 - S0 < .5f) return true; const float Side = E.W / 2 - .3f - Lane;
	auto Line = [&](float X0, float X1) { if (X1 - X0 < .4f) return true; const int32 N = FMath::Max(1, FMath::CeilToInt32((X1 - X0) * 100 / Step)); FVector Was, Up; Budget -= N + 1; if (!Road(At(X0, Side), Was, Up)) return false; Was += Up * 2.6; for (int32 I = 1; I <= N; I++) { FVector P, U; if (!Road(At(FMath::Lerp(X0, X1, float(I) / N), Side), P, U)) return false; P += U * 2.6; if (FMath::Abs(P.Z - Was.Z) < 60) { const FVector X = (P - Was).GetSafeNormal() * 1.5; Bar(Was - X, P + X, U, .2f); } Was = P; } return true; };
	bool bAll = Line(S0, Cut); for (float S = Cut + 1; S + 1 < S1; S += 2.4f) bAll &= Line(S, S + 1.2f); return bAll;
}
void ABakuLanes::Tick(float Delta)
{
	Super::Tick(Delta); if (!City().Edges.Num()) return; if (!bPlanned) Plan(); if (!Marks.Num()) { SetActorTickEnabled(false); return; }
	const auto* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return; FVector Me; FRotator Turn; PC->GetPlayerViewPoint(Me, Turn); if (Me.Z > 60000) return;
	if ((NextLook -= Delta) < 0)
	{
		NextLook = .4f; const int32 N = FMath::CeilToInt32(Seen / CellSize); const FIntPoint K(FMath::FloorToInt32(Me.X / CellSize), FMath::FloorToInt32(Me.Y / CellSize)); auto Far = [&Me](const FIntPoint& Q) { const double X = FMath::Max3(Q.X * CellSize - Me.X, 0., Me.X - (Q.X + 1) * CellSize), Y = FMath::Max3(Q.Y * CellSize - Me.Y, 0., Me.Y - (Q.Y + 1) * CellSize); return FMath::Sqrt(X * X + Y * Y); };
		for (int32 X = -N; X <= N; X++) for (int32 Y = -N; Y <= N; Y++) { const FIntPoint Q = K + FIntPoint(X, Y); if (Live.Contains(Q) || Far(Q) > Seen) continue; if (const auto* L = Marks.Find(Q)) Live.Add(Q).Work = *L; }
		for (auto I = Live.CreateIterator(); I; ++I) if (Far(I.Key()) > Forget) { if (I.Value().Mesh) I.Value().Mesh->DestroyComponent(); I.RemoveCurrent(); }
	}
	// hər kadrda az iş: yolun hündürlüyü şüa ilə ölçülür
	int32 Budget = 70; const auto* G = ABakuWorld::Get(this); for (auto& Pair : Live)
	{
		FCell& Q = Pair.Value; if (Q.bReady || Budget <= 0) continue;
		while (Budget > 0 && Q.Done < Q.Work.Num()) { const FStreet& E = City().Edges[Q.Work[Q.Done].Edge]; if (G && (!G->Solid(City().Nodes[E.A]) || !G->Solid(City().Nodes[E.B]))) break; Paint(Q.Work[Q.Done], Q.Out, Budget); Q.Done++; }
		if (Q.Done < Q.Work.Num()) continue; Q.bReady = true; Painted += Q.Out.Num(); if (!Q.Out.Num()) continue;
		auto* M = NewObject<UInstancedStaticMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); M->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_marking.MI_marking"))); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetCullDistances(24000, 30000); M->SetMobility(EComponentMobility::Movable); M->RegisterComponent(); M->AddInstances(Q.Out, false, true); Q.Mesh = M; AddInstanceComponent(M);
		UE_LOG(LogTemp, Display, TEXT("BAKU bus lane marks: %d pieces here, %d in all"), Q.Out.Num(), Painted); Q.Out.Empty();
	}
}
