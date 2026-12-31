#include "BakuScatter.h"
#include "BakuLanes.h"
#include "BakuController.h"
#include "Algo/BinarySearch.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuHUD.h"
#include "BakuGuide.h"
#include "BakuRooms.h"
#include "BakuTraffic.h"
#include "BakuWalker.h"
#include "BakuWorld.h"
#include "Camera/CameraActor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Engine/Texture2D.h"
#include "Engine/Texture2DArray.h"
#include "StaticMeshResources.h"
#include "PhysicsEngine/BodySetup.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HighResScreenshot.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"

ABakuScatter::ABakuScatter()
{
	Field = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Field"));
	RootComponent = Field; Field->SetMobility(EComponentMobility::Static);
}
void ABakuScatter::Fill(UStaticMesh* Mesh, const TArray<FTransform>& Places, float FarMetres, bool bCollide)
{
	Modify(); Field->Modify(); Field->SetStaticMesh(Mesh); Field->ClearInstances(); Field->SetCullDistances(FarMetres * 85.f, FarMetres * 100.f);
	Field->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); Field->AddInstances(Places, false, true);
}

bool ABakuScatter::Dress(UStaticMesh* Mesh, const TArray<UMaterialInterface*>& Surfaces, bool bNanite)
{
#if WITH_EDITOR
	if (!Mesh || Mesh->GetStaticMaterials().Num() != Surfaces.Num()) return false;
	Mesh->Modify(); TArray<FStaticMaterial> M = Mesh->GetStaticMaterials();
	for (int32 I = 0; I < M.Num(); I++) if (Surfaces[I]) M[I].MaterialInterface = Surfaces[I];
	Mesh->SetStaticMaterials(M);
	if (!Mesh->GetBodySetup()) Mesh->CreateBodySetup();
	Mesh->GetBodySetup()->CollisionTraceFlag = CTF_UseComplexAsSimple; Mesh->GetBodySetup()->InvalidatePhysicsData(); Mesh->GetBodySetup()->CreatePhysicsMeshes();
	if (bool(Mesh->GetNaniteSettings().bEnabled) != bNanite) { FMeshNaniteSettings N = Mesh->GetNaniteSettings(); N.bEnabled = bNanite; Mesh->SetNaniteSettings(N); Mesh->Build(true); }
	Mesh->MarkPackageDirty(); return true;
#else
	return false;
#endif
}

bool ABakuScatter::Stack(UTexture2DArray* Into, const TArray<UTexture2D*>& Pictures)
{
#if WITH_EDITOR
	if (!Into) return false; Into->SourceTextures.Reset(); for (UTexture2D* T : Pictures) if (T) Into->SourceTextures.Add(T); Into->SRGB = true; Into->AddressX = Into->AddressY = TA_Wrap; const bool bOk = Into->UpdateSourceFromSourceTextures(true); Into->UpdateResource(); Into->MarkPackageDirty(); return bOk;
#else
	return false;
#endif
}

bool ABakuScatter::AddFar(UStaticMesh* Mesh, UStaticMesh* Far, float Screen, UMaterialInterface* Surface)
{
#if WITH_EDITOR
	if (!Mesh || !Far) return false; if (Mesh->GetNumSourceModels() > 1) Mesh->SetNumSourceModels(1); const FMeshDescription* D = Far->GetMeshDescription(0); if (!D) return false;
	Mesh->Modify(); if (Surface) { TArray<FStaticMaterial> M = Mesh->GetStaticMaterials(); const FName Slot(TEXT("M_cityFar")); if (!M.ContainsByPredicate([&](const FStaticMaterial& S) { return S.MaterialSlotName == Slot; })) { M.Add(FStaticMaterial(Surface, Slot, Slot)); Mesh->SetStaticMaterials(M); } } Mesh->SetNumSourceModels(2); FMeshDescription* N = Mesh->CreateMeshDescription(1); *N = *D; Mesh->CommitMeshDescription(1); Mesh->GetSourceModel(1).BuildSettings = Mesh->GetSourceModel(0).BuildSettings; Mesh->GetSourceModel(1).ReductionSettings.PercentTriangles = 1; Mesh->bAutoComputeLODScreenSize = false; Mesh->GetSourceModel(0).ScreenSize.Default = 1; Mesh->GetSourceModel(1).ScreenSize.Default = Screen; Mesh->Build(true); Mesh->MarkPackageDirty(); return Mesh->GetNumLODs() == 2;
#else
	return false;
#endif
}

bool ABakuScatter::ExactGround(UStaticMesh* Mesh)
{
#if WITH_EDITOR
	if (!Mesh) return false; FMeshNaniteSettings N = Mesh->GetNaniteSettings();
	if (N.FallbackTarget == ENaniteFallbackTarget::PercentTriangles && N.FallbackPercentTriangles >= 1.f) return false;
	Mesh->Modify(); N.FallbackTarget = ENaniteFallbackTarget::PercentTriangles; N.FallbackPercentTriangles = 1.f; Mesh->SetNaniteSettings(N); Mesh->Build(true); if (UBodySetup* B = Mesh->GetBodySetup()) { B->InvalidatePhysicsData(); B->CreatePhysicsMeshes(); } Mesh->MarkPackageDirty(); return true;
#else
	return false;
#endif
}

ABakuWalkTest::ABakuWalkTest() { PrimaryActorTick.bCanEverTick = true; }
void ABakuWalkTest::Ground()
{
	// every lamp, tree and bench stands on the ground of the city data: the collision must be at the same height
	FCollisionQueryParams Ask(NAME_None, true); TArray<AActor*> Fields; UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABakuScatter::StaticClass(), Fields); Ask.AddIgnoredActors(Fields); TArray<float> Off; int32 None = 0;
	for (AActor* A : Fields) { auto* F = Cast<ABakuScatter>(A)->Field.Get(); for (int32 I = 0; I < F->GetInstanceCount(); I += 3) { FTransform T; F->GetInstanceTransform(I, T, true); FHitResult H; const FVector P = T.GetLocation(); if (GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 150), P - FVector(0, 0, 400), ECC_Visibility, Ask)) Off.Add(FMath::Abs(H.ImpactPoint.Z - P.Z)); else None++; } }
	// every shop door: the front must be there, the pavement at its foot, and room for a person before it
	int32 Good = 0, Hidden = 0, Drop = 0, Tight = 0; FString Bad; int32 All = 0; for (const auto& F : Baku::City().Fronts) { if (auto* G = ABakuWorld::Get(this); G && !G->Solid(F.Door)) continue; All++; FHitResult H; const FVector In = F.Door + FVector(0, 0, 130), Out = F.Door + F.Normal * 170 + FVector(0, 0, 130), Foot = F.Door + F.Normal * 85; const bool bFace = GetWorld()->LineTraceSingleByChannel(H, Out, In - F.Normal * 60, ECC_Visibility, Ask) && H.Distance > 110; const bool bFloor = GetWorld()->LineTraceSingleByChannel(H, Foot + FVector(0, 0, 120), Foot - FVector(0, 0, 320), ECC_Visibility, Ask) && FMath::Abs(H.ImpactPoint.Z - F.Door.Z) < 190; const bool bRoom = !GetWorld()->OverlapBlockingTestByChannel((bFloor ? H.ImpactPoint : Foot) + F.Normal * 25 + FVector(0, 0, 128), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeCapsule(28, 80), Ask); if (bFace && bFloor && bRoom) Good++; else { if (!bFace) Hidden++; else if (!bFloor) Drop++; else Tight++; const FVector G = Baku::ToGame(F.Door); Bad += FString::Printf(TEXT("%s,%s,%.1f,%.1f,%.1f,%s\n"), !bFace ? TEXT("covered") : !bFloor ? TEXT("no floor") : TEXT("tight"), *F.Text, G.X, G.Y, G.Z, *F.Id); } }
	FFileHelper::SaveStringToFile(Bad, *(Baku::Shots() / TEXT("doors_bad.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); UE_LOG(LogTemp, Display, TEXT("BAKU doors: %d good of %d, covered %d, no floor %d, tight %d"), Good, All, Hidden, Drop, Tight);
	Off.Sort(); if (Off.Num()) UE_LOG(LogTemp, Display, TEXT("BAKU ground: %d places, half within %.1f cm, 95%% within %.1f cm, worst %.1f cm, no ground %d"), Off.Num(), Off[Off.Num() / 2], Off[Off.Num() * 95 / 100], Off.Last(), None);
}
void ABakuWalkTest::Tick(float Delta)
{
	Super::Tick(Delta); APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); if (!P) return;
	// -BakuPath=<file>: walks along the given ways (a line: name;x,z,y x,z,y ...) and writes where it could not go on. For the foot tunnels, the lines come from foot.json of the regions
	static TArray<TPair<FString, TArray<FVector>>> Path; static int32 Way = -1, Point = 0, Good = 0; static float Stuck = 0, Best = 0, Settle = 0; static FString Report; FString File;
	if (Way == -1 && FParse::Value(FCommandLine::Get(), TEXT("BakuPath="), File)) { TArray<FString> L; FFileHelper::LoadFileToStringArray(L, *File); for (const FString& Q : L) { FString N, R; if (!Q.Split(TEXT(";"), &N, &R)) continue; TArray<FString> A; R.ParseIntoArray(A, TEXT(" ")); auto& W = Path.AddDefaulted_GetRef(); W.Key = N; for (const FString& S : A) { TArray<FString> V; S.ParseIntoArray(V, TEXT(",")); if (V.Num() == 3) W.Value.Add(Baku::ToWorld(FCString::Atof(*V[0]), FCString::Atof(*V[2]), FCString::Atof(*V[1]))); } } Way = 0; Point = -1; UGameplayStatics::SetGlobalTimeDilation(this, 2); } // twice as fast, more makes the walker jump over the steps
	if (Path.Num())
	{
		if (Way >= Path.Num()) { UE_LOG(LogTemp, Display, TEXT("BAKU PATHS DONE good %d of %d"), Good, Path.Num()); FFileHelper::SaveStringToFile(FString::Printf(TEXT("good %d of %d\n"), Good, Path.Num()) + Report, *(Baku::Shots() / TEXT("path.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); Path.Reset(); FPlatformMisc::RequestExit(false); return; }
		auto& W = Path[Way]; auto* Ch = Cast<ACharacter>(P); if (!Ch || W.Value.Num() < 2) { Way++; Point = -1; return; }
		if (Point < 0) { if (Ch->GetCharacterMovement()) Ch->GetCharacterMovement()->MaxWalkSpeed = 380; if (Settle == 0) { P->SetActorLocation(W.Value[0] + FVector(0, 0, 130), false, nullptr, ETeleportType::TeleportPhysics); if (auto* G = ABakuWorld::Get(this)) G->Rush(W.Value[0]); } Settle += Delta; auto* G = ABakuWorld::Get(this); if (Settle < 1.5f || (G && Settle < 25 && !G->Settled(W.Value[0]))) { P->SetActorLocation(W.Value[0] + FVector(0, 0, 130), false, nullptr, ETeleportType::TeleportPhysics); return; } Point = 1; Stuck = 0; Best = 1e9f; return; }
		const FVector To = W.Value[Point], Now = P->GetActorLocation(); const float D = FVector::Dist2D(To, Now); if (D < Best - 5) { Best = D; Stuck = 0; } else Stuck += Delta; P->AddMovementInput((To - Now).GetSafeNormal2D());
		if (auto* PC = Cast<APlayerController>(P->GetController())) PC->SetControlRotation(FRotator(-4, (To - Now).Rotation().Yaw, 0));
		const bool bLast = Point == W.Value.Num() - 1; if (D < 45) { const float Off = (Now.Z - 90 - To.Z) / 100; if (FMath::Abs(Off) > .8f) { Report += FString::Printf(TEXT("%s: height differs by %.1f m at point %d\n"), *W.Key, Off, Point); Way++; Point = -1; Settle = 0; return; } if (bLast) { Good++; Way++; Point = -1; Settle = 0; } else { Point++; Best = 1e9f; Stuck = 0; } }
		else if (Stuck > 2.5f) { const FVector G = Baku::ToGame(Now); Report += FString::Printf(TEXT("%s: stopped at %.1f,%.1f height %.1f, point %d of %d, %.1f m away\n"), *W.Key, G.X, G.Z, G.Y, Point, W.Value.Num(), D / 100); Way++; Point = -1; Settle = 0; }
		return;
	}
	static const FVector Ways[] = { FVector(1, 0, 0), FVector(0, 1, 0), FVector(-1, 0, 0), FVector(0, -1, 0), FVector(.93f, -.37f, 0) }; // the last one goes straight into the Real Market shop
	Left -= Delta; if (Leg >= 0) { P->AddMovementInput(Ways[Leg]); Sum += Delta; Frames++; }
	if (Left > 0) return;
	const FVector At = P->GetActorLocation();
	if (Leg < 0) { Ground(); UE_LOG(LogTemp, Display, TEXT("BAKU start at game x %.1f y %.1f z %.1f"), -At.X / 100, At.Z / 100, At.Y / 100); }
	else { FHitResult H; FCollisionQueryParams Ask(NAME_None, true, P); const bool bUnder = GetWorld()->LineTraceSingleByChannel(H, At, At - FVector(0, 0, 300), ECC_Visibility, Ask); UE_LOG(LogTemp, Display, TEXT("BAKU leg %d: walked %.1f m, height change %.1f m, feet above ground %.0f cm%s, blocked by %s"), Leg, FVector::Dist2D(From, At) / 100, (At.Z - From.Z) / 100, bUnder ? (At.Z - H.ImpactPoint.Z - P->GetSimpleCollisionHalfHeight()) : -1.f, bUnder ? TEXT("") : TEXT(" NOTHING UNDER THE FEET"), P->GetVelocity().Size2D() < 50 ? TEXT("a wall") : TEXT("nothing")); }
	if (++Leg >= 5) { UE_LOG(LogTemp, Display, TEXT("BAKU walk average %.0f fps"), Frames / FMath::Max(Sum, .001f)); UE_LOG(LogTemp, Display, TEXT("BAKU WALK DONE")); FScreenshotRequest::RequestScreenshot(Baku::Shots() / TEXT("gezinti.png"), false, false); Leg = 0; SetActorTickEnabled(false); FTimerHandle T; GetWorldTimerManager().SetTimer(T, [] { FPlatformMisc::RequestExit(false); }, 1.5f, false); return; }
	From = At; Left = Leg == 4 ? 13 : 3;
}

void ABakuDriveTest::Tick(float Delta)
{
	auto RightOf = [](const Baku::FStreet& E) { const int32 I = int32(&E - Baku::City().Edges.GetData()); return ABakuLanes::Bus(I) ? ABakuLanes::Offset(I, 0) * 100 : E.W * 22; };
	Super::Tick(Delta); T += Delta; const auto& C = Baku::City(); auto* PC = GetWorld()->GetFirstPlayerController(); if (T < 0 || !PC) return;
	if (!Car)
	{
		// a car on a long wide street near the player, as if it had just been taken
		FVector Me = PC->GetPawn()->GetActorLocation(); { FString At, X, Z; if (FParse::Value(FCommandLine::Get(), TEXT("DriveAt="), At, false) && At.Split(TEXT("_"), &X, &Z)) Me = Baku::ToWorld(FCString::Atod(*X), 0, FCString::Atod(*Z)); } auto Flat = [](FVector V) { V.Z = 0; return V; }; float BD = 1e12; for (int32 I = 0; I < C.Edges.Num(); I++) { const auto& E = C.Edges[I]; if (E.W < 9) continue; const float L = FVector::Dist(C.Nodes[E.A], C.Nodes[E.B]), Q = FVector::Dist(Flat(C.Nodes[E.A]), Flat(Me)); if (L > 4000 && Q < BD) { BD = Q; Street = I; } } if (Street < 0) return;
		const auto& E = C.Edges[Street]; const FVector D = (C.Nodes[E.B] - C.Nodes[E.A]).GetSafeNormal(); const FTransform W(ABakuCar::Stand(FQuat(Baku::Facing(D))), C.Nodes[E.A] + D * 300 + FVector(-D.Y, D.X, 0) * 200 + FVector(0, 0, 120)); Car = GetWorld()->SpawnActor<ABakuCar>(ABakuCar::StaticClass(), W); FRandomStream R(3); { int32 M = 0; FString Id = TEXT("w210"); FParse::Value(FCommandLine::Get(), TEXT("DriveCar="), Id); for (int32 I = 0; I < C.Cars.Num(); I++) if (C.Cars[I].Id == Id) M = I; Car->Setup(M, Baku::PaintFor(C.Cars[M].Colors, R)); } Car->bTest = true; Car->Driver = Cast<ABakuWalker>(PC->GetPawn()); PC->GetPawn()->SetActorHiddenInGame(true); PC->GetPawn()->SetActorEnableCollision(false); PC->Possess(Car); Was = Car->GetActorLocation(); Goal = E.B; T = 0; if (auto* G = ABakuWorld::Get(this)) G->Rush(Was); return;
	}
	const FVector P = Car->GetActorLocation(); auto* Gd = ABakuGuide::Get(this); static bool bAim = false; { FString To2; if (!bAim && T > 1.5f && Gd && FParse::Value(FCommandLine::Get(), TEXT("DriveTo="), To2)) { bAim = true; const auto L = Gd->Find(To2, P); if (L.Num()) Gd->Aim(L[0].At, L[0].Name); UE_LOG(LogTemp, Display, TEXT("BAKU GPS %s: %d found, first %s (%s), way %.0f m, %s"), *To2, L.Num(), L.Num() ? *L[0].Name : TEXT("-"), L.Num() ? *L[0].Kind : TEXT("-"), Gd->Left, *Gd->Hint); } }
	{ static int32 Step = 0; auto* H = GetWorld()->GetFirstPlayerController()->GetHUD<ABakuHUD>(); const float Ms[] = { 1100, 4200, 34000 }; if (H && bAim) { if (Step < 6 && Step % 2 == 0 && T > 9 + Step * 1.2f) { if (!H->bMap) H->Open(true); H->Look(Step == 4 ? Baku::ToWorld(5000, 0, 4000) : P, Ms[Step / 2]); Step++; } else if (Step < 6 && Step % 2 == 1 && T > 9 + Step * 1.2f - .3f) { FScreenshotRequest::RequestScreenshot(Baku::Shots() / FString::Printf(TEXT("map%d.png"), Step / 2 + 1), true, false); Step++; } else if (Step == 6 && T > 9 + 6.4f) { H->Open(false); Step++; } } }
	if (Gd && Gd->Route.Num() > 1) { static float Say = 0; if (T > Say) { Say = T + (T < 16 ? 1 : 6); if (T < 16) { FString Pt; for (int32 I = 0; I < FMath::Min(9, Gd->Route.Num()); I++) Pt += FString::Printf(TEXT(" %.0f,%.0f"), -Gd->Route[I].X / 100, Gd->Route[I].Y / 100); UE_LOG(LogTemp, Display, TEXT("BAKU route: me %.1f,%.1f nose %.2f,%.2f steer %.2f gas %.2f line%s"), -P.X / 100, P.Y / 100, -Car->Nose().X, Car->Nose().Y, Car->TestSteer, Car->TestGas, *Pt); } UE_LOG(LogTemp, Display, TEXT("BAKU GPS at %.0f s: %s, %s | %s | %.0f m left"), T, *Gd->Street, *Gd->District, *Gd->Hint, Gd->Left); } }
	FVector To = C.Nodes[Goal] - P; To.Z = 0; if (To.Size() < 1100 + Car->SpeedKmh() * 14) { int32 Best = -1; float BA = -2; for (int32 I : C.Out[Goal]) { const FVector D = (C.Nodes[C.Edges[I].B] - C.Nodes[Goal]).GetSafeNormal2D(); const float A = FVector::DotProduct(D, Car->Nose().GetSafeNormal2D()) + C.Edges[I].W * .03f; if (A > BA) { BA = A; Best = I; } } if (Best >= 0) { Street = Best; Goal = C.Edges[Best].B; } }
	static float Dodge = 0; Dodge = FMath::Max(0.f, Dodge - Delta); const auto& E = C.Edges[Street]; const FVector D = (C.Nodes[E.B] - C.Nodes[E.A]).GetSafeNormal2D(), Lane = C.Nodes[Goal] + FVector(-D.Y, D.X, 0) * RightOf(E) - P; FVector Lane2 = Lane; if (Gd && Gd->Route.Num() > 1) { float Run = 0; const float Ahead = 700 + Car->SpeedKmh() * 16; const bool bPast = FVector::DotProduct(Gd->Route[0] - P, Gd->Route[1] - Gd->Route[0]) < 0; /* measured from the middle of the road, not from the car, or it creeps to the kerb */ FVector Q = bPast ? FMath::ClosestPointOnSegment(P, Gd->Route[0], Gd->Route[1]) : P; Lane2 = Gd->Route.Last() - P; for (int32 I = bPast ? 1 : 0; I < Gd->Route.Num(); I++) { const float S = FVector::Dist2D(Q, Gd->Route[I]); if (Run + S > Ahead) { const FVector D2 = (Gd->Route[I] - Q).GetSafeNormal2D(); Lane2 = Q + D2 * (Ahead - Run) + FVector(-D2.Y, D2.X, 0) * (Dodge > 0 ? -170 : 200) - P; break; } Run += S; Q = Gd->Route[I]; } } const FVector N = Car->Nose().GetSafeNormal2D(), L = Lane2.GetSafeNormal2D(); const float A = FMath::RadiansToDegrees(FMath::Atan2(N.X * L.Y - N.Y * L.X, FVector::DotProduct(N, L))); Car->TestSteer = FMath::Clamp(A / 18, -1.f, 1.f); static float Fast = [] { float V = 62; FParse::Value(FCommandLine::Get(), TEXT("DriveKmh="), V); return V; }(), Long = [] { float V = 22; FParse::Value(FCommandLine::Get(), TEXT("DriveTime="), V); return V; }(); float Want = FMath::Abs(A) > 22 ? 18 : FMath::Abs(A) > 9 ? FMath::Min(Fast, 40.f) : Fast;
	// like a person: slow down before a bend, keep off the car in front
	const float Ms = Car->SpeedKmh() / 3.6f, Stop = 1200 + Ms * Ms * 14; if (Gd && Gd->Route.Num() > 2) { float Run = 0; FVector Q = P, D0 = FVector::ZeroVector; for (int32 I = 0; I < Gd->Route.Num() && Run < Stop; I++) { const float S = FVector::Dist2D(Q, Gd->Route[I]); if (S > 150 && I > 0) { const FVector D2 = (Gd->Route[I] - Gd->Route[I - 1]).GetSafeNormal2D(); if (!D0.IsZero() && FVector::DotProduct(D0, D2) < .87f) Want = FMath::Min(Want, 18.f); D0 = D2; } Run += S; Q = Gd->Route[I]; } }
	{ FHitResult Hf; FCollisionQueryParams Af(NAME_None, false, Car); if (GetWorld()->SweepSingleByChannel(Hf, P + N * 200, P + N * (600 + Ms * 100), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(45), Af) && Hf.GetActor() && !Hf.GetActor()->IsA<ABakuWorld>()) Want = FMath::Min(Want, FMath::Max(0.f, (Hf.Distance / 100 - 4) * 3)); }
	Car->TestGas = T > Long ? (Car->SpeedKmh() > 1 ? -1 : 0) : Car->SpeedKmh() < Want ? 1 : Car->SpeedKmh() > Want + 5 ? -1 : -.3f;
	{ static float Still = 0, Back = 0, Side = 1; static int32 Turns = 0; Still = T > 5 && T < Long && Back <= 0 && Car->SpeedKmh() < 4 ? Still + Delta : 0; if (Still > 4) { Back = 3.6f; Dodge = 9; /* round the car that stands in the way */ Still = 0; Side = -Side; UE_LOG(LogTemp, Display, TEXT("BAKU drive: stuck %d at %.0f s, backing out"), ++Turns, T); } if (Back > 0) { Back -= Delta; Car->TestGas = Back > .9f ? -1 : 1; Car->TestSteer = Back > .9f ? Side : -Side; } }
	if (T > 1) { High = FMath::Max(High, P.Z); LowZ = FMath::Min(LowZ, P.Z); Slow.Add(Delta); { const float Vz = Car->GetVelocity().Z / 100; if (Frames > 5) { Rough += FMath::Square((Vz - WasV) / FMath::Max(Delta, .002f)); } WasV = Vz; } Sum += Delta; Frames++; Dist += FVector::Dist2D(P, Was) / 100; Top = FMath::Max(Top, Car->SpeedKmh()); Tilt = FMath::Max(Tilt, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)Car->GetActorUpVector().Z, -1.f, 1.f)))); FHitResult H; FCollisionQueryParams Ask(NAME_None, true, Car); if (!GetWorld()->LineTraceSingleByChannel(H, P, P - FVector(0, 0, 260), ECC_Visibility, Ask)) Air += Delta; if (GetWorld()->LineTraceSingleByChannel(H, P, P - FVector(0, 0, 20000), ECC_Visibility, Ask)) Fly = FMath::Max(Fly, H.Distance - ABakuCar::Middle(Car->ModelIndex)); } Was = P;
	const float When[] = { 5, 11, 17 }; if (Shot < 3 && T > When[Shot]) { FScreenshotRequest::RequestScreenshot(Baku::Shots() / FString::Printf(TEXT("drive%d.png"), ++Shot), true, false); }
	// -DriveKeys: R from a roof-down car beside the street, then E on the move
	if (FParse::Param(FCommandLine::Get(), TEXT("DriveKeys"))) { static int32 K = 0; static FVector Off; if (K == 0 && T > 8) { K = 1; Off = Car->GetActorLocation() + FVector(1500, 1500, 300); Car->SetActorLocationAndRotation(Off, FRotator(0, 40, 180), false, nullptr, ETeleportType::TeleportPhysics); Car->Flip(); } else if (K == 1 && T > 9.5f) { K = 2; const auto* St = C.StreetAt(Car->GetActorLocation(), 900); UE_LOG(LogTemp, Display, TEXT("BAKU keys: R moved the car %.0f m, up %.2f, street %s"), FVector::Dist(Off, Car->GetActorLocation()) / 100, Car->GetActorUpVector().Z, St ? *St->Name : TEXT("none")); } else if (K == 2 && T > 15) { K = 3; Off.X = T; Car->bTest = false; UE_LOG(LogTemp, Display, TEXT("BAKU keys: E at %.0f km/h"), Car->SpeedKmh()); Car->Leave(); } else if (K == 3 && (!Car->Driver || T > 26)) { K = 4; UE_LOG(LogTemp, Display, TEXT("BAKU keys: driver %s after %.1f s, car %.0f km/h, player is %s"), Car->Driver ? TEXT("STILL IN") : TEXT("out"), T - Off.X, Car->SpeedKmh(), *GetNameSafe(UGameplayStatics::GetPlayerPawn(this, 0))); UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); return; } if (K >= 3) return; }
	if (T > Long + 4) { Slow.Sort(); if (Slow.Num()) UE_LOG(LogTemp, Display, TEXT("BAKU drive frames: worst %.0f ms, 1%% worse than %.0f ms, over 50 ms %d of %d; road roughness %.2f m/s2, world at the end %.0f, %.0f, climbed %.1f m"), Slow.Last() * 1000, Slow[Slow.Num() * 99 / 100] * 1000, Slow.Num() - Algo::LowerBound(Slow, .05f), Slow.Num(), FMath::Sqrt(Rough / FMath::Max(Frames, 1)), -P.X / 100, P.Y / 100, (High - LowZ) / 100);
		 UE_LOG(LogTemp, Display, TEXT("BAKU drive: %.0f m, top %.0f km/h, steepest tilt %.0f deg, in the air %.1f s, stopped at %.0f km/h, average %.0f fps, moving traffic %d"), Dist, Top, Tilt, Air, Car->SpeedKmh(), Frames / FMath::Max(Sum, .001f), Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass()))->Moving()); { auto* Tr = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass())); UE_LOG(LogTemp, Display, TEXT("BAKU crashes: %d knocks, hardest %.1f m/s, street cars woken %d, now loose %d, highest over the road %.2f m"), Car->Knocks, Car->Worst, Tr->Woken, Tr->LooseCars(), Fly / 100); } UE_LOG(LogTemp, Display, TEXT("BAKU DRIVE DONE")); FPlatformMisc::RequestExit(false); SetActorTickEnabled(false); }
}

ABakuShots::ABakuShots() { PrimaryActorTick.bCanEverTick = true; }
void ABakuShots::BeginPlay()
{
	Super::BeginPlay(); FString File; if (!FParse::Value(FCommandLine::Get(), TEXT("BakuShots="), File)) { Destroy(); return; }
	Out = FPaths::GetPath(File); TArray<FString> Lines; FFileHelper::LoadFileToStringArray(Lines, *File);
	for (const FString& L : Lines) { TArray<FString> P; if (L.StartsWith(TEXT("@"))) { FView V; V.Name = L.Mid(1).TrimEnd(); V.Command = TEXT("@"); Views.Add(V); continue; } if (L.StartsWith(TEXT("!"))) { if (Views.Num()) { FView V = Views[0]; for (int32 I = Views.Num() - 1; I >= 0; I--) if (Views[I].Command.IsEmpty()) { V = Views[I]; break; } V.Command = L.Mid(1).TrimEnd(); V.Name = FString::Printf(TEXT("t%d"), Views.Num()); Views.Add(V); } continue; } L.ParseIntoArray(P, TEXT(",")); if (P.Num() < 7) continue; auto F = [&P](int32 I) { return FCString::Atof(*P[I]); }; auto V = [](float X, float Y, float Z) { return FVector(-X * 100, Z * 100, Y * 100); }; Views.Add({ P[0], V(F(1), F(2), F(3)), V(F(4), F(5), F(6)) }); if (P.Num() > 7 && P[7].TrimStartAndEnd() == TEXT("h")) { Views.Last().bGround = true; } }
	UE_LOG(LogTemp, Display, TEXT("BAKU views %d"), Views.Num());
}
void ABakuShots::Tick(float Delta)
{
	Super::Tick(Delta); APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || Views.Num() == 0) return;
	if (At >= 0 && !bAsked && Views[At].Command != TEXT("@") && Late < 25) if (auto* G = ABakuWorld::Get(this); G && !G->Settled(Seat)) { Late += Delta; return; }
	if (bLift && Cam) if (auto* G = ABakuWorld::Get(this)) { FVector H; if (G->Ground(Seat, H)) Cam->SetActorLocation(FVector(Seat.X, Seat.Y, Seat.Z + H.Z)); else UE_LOG(LogTemp, Warning, TEXT("BAKU no ground under %s"), *Views[At].Name); bLift = false; }
	Wait -= Delta;
	if (At >= 0 && Wait < 3.f && !bAsked) { Sum += Delta; Frames++; Worst = FMath::Max(Worst, Delta); }
	if (At >= 0 && Wait <= 0 && !bAsked) { UE_LOG(LogTemp, Display, TEXT("BAKU %s %s: average %.0f fps, worst frame %.0f ms, game %.1f draw %.1f gpu %.1f ms"), *Views[At].Name, *Views[At].Command, Frames / FMath::Max(Sum, .001f), Worst * 1000, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())); FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s %s: %.0f fps, worst %.0f ms, %s, pool %d, screen %.0f\n"), *Views[At].Name, *Views[At].Command, Frames / FMath::Max(Sum, .001f), Worst * 1000, *ABakuController::Video(), IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize"))->GetInt(), IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat()), *(Out / TEXT("speed.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); FScreenshotRequest::RequestScreenshot(Out / (Views[At].Name + TEXT(".png")), false, false); bAsked = true; Wait = 1.2f; return; }
	if (At >= 0 && Wait > 0) return;
	if (++At >= Views.Num()) { UE_LOG(LogTemp, Display, TEXT("BAKU DONE")); FPlatformMisc::RequestExit(false); Views.Reset(); return; }
	const FView& V = Views[At]; if (V.Command == TEXT("@")) { auto* W = Cast<ABakuWalker>(PC->GetPawn()); auto* R = ABakuRooms::Get(this); const Baku::FFront* F = nullptr; for (const auto& Q : Baku::City().Fronts) if (Q.Brand == V.Name || Q.Kind == V.Name) { F = &Q; break; } if (!F && V.Name.StartsWith(TEXT("home"))) { const int32 Want = FCString::Atoi(*V.Name.Mid(4)); const auto& Hs = Baku::City().Homes; for (int32 I = 0; I < Hs.Num(); I++) if (Hs[I].Cat == Want) { F = Baku::City().HomeFront(I); break; } } if (W && R && F) { W->SetActorHiddenInGame(false); if (R->Now) R->Leave(W); PC->SetViewTarget(W); const bool bOk = R->Enter(W, *F); UE_LOG(LogTemp, Display, TEXT("BAKU room %s (%s): %s"), *V.Name, *F->Text, bOk ? TEXT("open") : TEXT("FAILED")); W->SetActorLocation(W->GetActorLocation() + FVector(150, 40, 0)); PC->SetControlRotation(FRotator(-7, 100, 0)); } Wait = 6; Sum = Worst = 0; Frames = 0; bAsked = false; return; }
	if (PC->GetPawn()) PC->GetPawn()->SetActorHiddenInGame(true);
	{ TArray<FString> K; V.Command.ParseIntoArray(K, TEXT("|")); for (auto& Q : K) GEngine->Exec(GetWorld(), *Q); } if (auto* G = ABakuWorld::Get(this)) G->Rush(V.Eye); Cam = GetWorld()->SpawnActor<ACameraActor>(V.Eye, (V.Look - V.Eye).Rotation()); PC->SetViewTarget(Cam); Seat = V.Eye; bLift = V.bGround; static const bool bQuick = FParse::Param(FCommandLine::Get(), TEXT("QuickShots")); Wait = At == 0 ? 12.f : bQuick ? 1.6f : 5.5f; Sum = Worst = 0; Frames = 0; bAsked = false; Late = 0;
}
