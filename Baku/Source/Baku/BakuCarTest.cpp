#include "BakuCarTest.h"
#include "BakuCar.h"
#include "BakuBuses.h"
#include "BakuHUD.h"
#include "BakuTraffic.h"
#include "Camera/CameraActor.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "BakuCity.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"

static const FVector Base(0, 0, 90000);
void ABakuCarTest::BeginPlay() { Super::BeginPlay(); Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); Plate(Base - FVector(0, 0, 50), FVector(120000, 120000, 100)); }
void ABakuCarTest::Plate(const FVector& At, const FVector& Size) { auto* A = GetWorld()->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(FRotator::ZeroRotator, At, Size / 100)); A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(Cube); A->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll")); A->FinishSpawning(FTransform(FRotator::ZeroRotator, At, Size / 100)); }
void ABakuCarTest::Say(const FString& S) { UE_LOG(LogTemp, Display, TEXT("BAKU CAR %s"), *S); Out += S + TEXT("\n"); }
void ABakuCarTest::Hold(float Kmh) { Car->TestGas = FMath::Clamp((Kmh - Car->SpeedKmh()) * .15f, -.4f, 1.f); }
void ABakuCarTest::Next(float Kmh)
{
	Phase++; T = Peak = Slip = Tilt = Mark = Sum = Sum2 = Last = 0; N = 0; bFlag = false; Car->TestGas = Car->TestSteer = 0; auto* B = Cast<UPrimitiveComponent>(Car->GetRootComponent()); const FVector P = Base + FVector(Phase * 3000 - 12000, -20000, 75); Car->TestBrake = Car->TestHand = false; Car->SetActorLocationAndRotation(P, FRotator(0, 90, 0), false, nullptr, ETeleportType::TeleportPhysics); B->SetPhysicsLinearVelocity(FVector(0, Kmh / .036f, 0)); B->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector); Start = P;
}
void ABakuCarTest::Tick(float Delta)
{
	Super::Tick(Delta); auto* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !PC->GetPawn()) return; if ((Wait -= Delta) > 0) return;
	if (!Car)
	{
		int32 M = 10; FParse::Value(FCommandLine::Get(), TEXT("CarModel="), M); Car = GetWorld()->SpawnActor<ABakuCar>(ABakuCar::StaticClass(), FTransform(FRotator(0, 90, 0), Base + FVector(0, 0, 80))); Car->Setup(M, FLinearColor::White); Car->bTest = true; PC->GetPawn()->SetActorHiddenInGame(true); PC->SetViewTarget(Car); Say(FString::Printf(TEXT("== %s"), *Car->ModelName())); { int32 F = 0; FParse::Value(FCommandLine::Get(), TEXT("CarFrom="), F); FParse::Value(FCommandLine::Get(), TEXT("CarTo="), To); Phase = F - 1; } Next(0); return;
	}
	T += Delta; auto* B = Cast<UPrimitiveComponent>(Car->GetRootComponent()); const FVector V = B->GetPhysicsLinearVelocity() / 100, P = Car->GetActorLocation(); const float Kmh = Car->SpeedKmh(), Yaw = FMath::DegreesToRadians(B->GetPhysicsAngularVelocityInDegrees().Z), Side = V.Size2D() > 2 ? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)FVector::DotProduct(V.GetSafeNormal2D(), Car->Nose().GetSafeNormal2D()), -1.f, 1.f))) : 0; const float Az = (V.Z - Last) / FMath::Max(Delta, .001f); Last = V.Z; Slip = FMath::Max(Slip, Side); Tilt = FMath::Max(Tilt, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)Car->GetActorUpVector().Z, -1.f, 1.f))));
	switch (Phase)
	{
	case 0: if (T > 2) { Sum += FMath::Abs(V.Size()); N++; } if (T > 4) { Say(FString::Printf(TEXT("standing: height %.1f cm, shaking %.3f m/s, moved %.2f m"), P.Z - Base.Z, Sum / FMath::Max(N, 1), FVector::Dist2D(P, Start) / 100)); Next(0); } break;
	case 1: Car->TestGas = 1; if (T > Peak) { Peak += 1.5f; Say(FString::Printf(TEXT("   %.1f s: %.0f km/h, gear %d, %.0f rpm, lean %.1f"), T, Kmh, Car->GearNow(), Car->RpmNow(), Tilt)); } if (Kmh > 60 && !Mark) Mark = T; if (Kmh > 100 || T > 22) { Say(FString::Printf(TEXT("0-60 in %.1f s, %s %.1f s, off line %.2f m"), Mark, Kmh > 100 ? TEXT("0-100 in") : *FString::Printf(TEXT("only %.0f km/h after"), Kmh), T, FMath::Abs(P.X - Start.X) / 100)); Next(100); } break;
	case 2:
		if (bFlag)
		{
			Car->TestBrake = true;
			Car->TestGas = 1;
			if (T > 3) Peak = FMath::Max(Peak, FMath::Abs(Kmh));
			if (T > 5)
			{
				Say(FString::Printf(TEXT("brake hold: %.2f km/h, gear %d, %s"), Peak, Car->GearNow(),
					Peak < .5f && Car->GearNow() == 1 ? TEXT("PASS") : TEXT("FAIL")));
				Next(50);
			}
			break;
		}
		Car->TestGas = -1; if (Kmh < 1 || T > 12) { Say(FString::Printf(TEXT("100-0 in %.1f m, %.1f s, dive %.1f deg, off line %.2f m"), FVector::Dist2D(P, Start) / 100, T, Tilt, FMath::Abs(P.X - Start.X) / 100)); Phase--; Next(60); bFlag = true; } break;
	case 3: Hold(50); if (T > .5f) Car->TestSteer = 1; if (T > 2) { Sum += FMath::Abs(Yaw); Sum2 += V.Size2D(); N++; } if (T > 6) { Say(Car->Tyres()); const float W = Sum / FMath::Max(N, 1), S = Sum2 / FMath::Max(N, 1); Say(FString::Printf(TEXT("full lock at 50: speed %.0f, turn radius %.1f m, side force %.2f g, sliding %.0f deg, lean %.1f deg"), S * 3.6f, S / FMath::Max(W, .01f), S * W / 9.81f, Slip, Tilt)); Next(90); } break;
	case 4: Peak = FMath::Max(Peak, FMath::Abs(P.X - Start.X) / 100); if (T < 4.2f) { Hold(90); Car->TestSteer = T < .3f ? 0 : FMath::Fmod(T - .3f, 1.6f) < .8f ? 1 : -1; } else { Car->TestSteer = 0; Hold(90); } if (T > 5.6f) { Sum += FMath::Abs(Yaw); N++; } if (T > 7) { Say(FString::Printf(TEXT("quick left-right at 90: path %.1f m wide, sliding %.0f deg%s, lean %.1f deg, 1.5 s later still turning %.1f deg/s, speed %.0f"), Peak, Slip, Slip > 45 ? TEXT(" SPIN") : TEXT(""), Tilt, FMath::RadiansToDegrees(Sum / FMath::Max(N, 1)), Kmh)); Next(40); for (int32 K = 0; K < 6; K++) Plate(FVector(Start.X, Start.Y + 1500 + K * 500, Base.Z), FVector(600, 60, 6)); Plate(FVector(Start.X, Start.Y + 6000, Base.Z), FVector(600, 300, 26)); } break;
	case 5: Hold(40); if (T > .8f) { Peak = FMath::Max(Peak, FMath::Abs(Az)); Sum += Az * Az; N++; } if (T > 7) { Say(FString::Printf(TEXT("six 3 cm ribs and one 13 cm kerb at 40: worst push %.1f m/s2, average %.1f, pitch %.1f deg, off line %.2f m"), Peak, FMath::Sqrt(Sum / FMath::Max(N, 1)), Tilt, FMath::Abs(P.X - Start.X) / 100)); Next(0); } break;
	case 6: Car->TestGas = T < 5 ? -1 : 1; if (T < 5) Mark = FMath::Min(Mark, Kmh); else if (Kmh > 5 && !bFlag) { bFlag = true; Say(FString::Printf(TEXT("backwards %.0f km/h, forward again after %.1f s"), Mark, T - 5)); Next(120); } if (T > 11) { Say(FString::Printf(TEXT("backwards %.0f km/h: no forward again, now %.0f, gear %d"), Mark, Kmh, Car->GearNow())); Next(120); } break;
	case 7:
		if (!bFlag) { Hold(120); Car->TestSteer = T > 1 && T < 1.6f ? 1 : 0; if (T > 5) { Say(FString::Printf(TEXT("short steer at 120: direction changed %.1f deg, sliding %.0f deg%s, still turning %.1f deg/s"), FMath::Abs(FMath::RadiansToDegrees(FMath::Atan2(Car->Nose().X, Car->Nose().Y))), Slip, Slip > 45 ? TEXT(" SPIN") : TEXT(""), FMath::RadiansToDegrees(FMath::Abs(Yaw)))); Phase--; Next(55); bFlag = true; } }
		else { Car->TestGas = 0; Car->TestSteer = T > .3f && T < 2.2f ? 1 : 0; Car->TestHand = T > .5f && T < 1.9f; if (T > 4.5f) { Say(FString::Printf(TEXT("handbrake turn at 55: direction changed %.0f deg, sliding %.0f deg, speed left %.0f, still turning %.1f deg/s"), FMath::Abs(FMath::RadiansToDegrees(FMath::Atan2(Car->Nose().X, Car->Nose().Y))), Slip, Kmh, FMath::RadiansToDegrees(FMath::Abs(Yaw)))); Next(40); } }
		break;
	default:
	{
		// one crash after the other: speed of my car, speed and direction of the other one, sideways offset
		struct FCrash { const TCHAR* Name; float Mine, Theirs, Turn, Off; int32 Model; }; static const FCrash L[] = { { TEXT("standing car, 40"), 40, 0, 0, 0, 1 }, { TEXT("standing car, 90"), 90, 0, 0, 0, 1 }, { TEXT("standing car, 140"), 140, 0, 0, 0, 1 }, { TEXT("half over the corner, 90"), 90, 0, 0, 110, 1 }, { TEXT("head-on, 70 against 50"), 70, 50, 180, 0, 1 }, { TEXT("from the side, 80"), 80, 30, 90, 640, 1 }, { TEXT("askew car, 60"), 60, 0, 35, 60, 1 }, { TEXT("small into heavy, 90"), 90, 0, 0, 0, -1 }, { TEXT("wall, 100"), 100, 0, 0, 0, -2 }, { TEXT("wall edge, 80"), 80, 0, 0, 0, -3 } };
		const int32 K = Phase - 8; if (K >= UE_ARRAY_COUNT(L) || Phase >= To) { FString File = Baku::Shots() / TEXT("car.txt"); FParse::Value(FCommandLine::Get(), TEXT("CarOut="), File); FFileHelper::SaveStringToFile(Out, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); UE_LOG(LogTemp, Display, TEXT("BAKU CAR DONE")); FPlatformMisc::RequestExit(false); SetActorTickEnabled(false); break; } const FCrash& Q = L[K]; const float Gap = 1100 + Q.Mine / 3.6f * 30;
		if (!bFlag) { bFlag = true; Car->Worst = 0; Mark = 0; B->SetPhysicsLinearVelocity(FVector(0, Q.Mine / .036f, 0)); if (Other) Other->Destroy(); Other = nullptr; int32 M = Q.Model; if (M == -1) { M = 0; for (int32 I = 0; I < Baku::City().Cars.Num(); I++) if (Baku::City().Cars[I].Length > Baku::City().Cars[M].Length) M = I; } if (M < 0) Plate(P + FVector(M == -3 ? 240 : 0, Gap, 100), FVector(M == -3 ? 400 : 1600, 60, 500)); else { const FTransform W(FRotator(0, Q.Turn + 90, 0), FVector(P.X + Q.Off, P.Y + Gap, Base.Z + ABakuCar::Middle(M) + 1)); Other = GetWorld()->SpawnActorDeferred<ABakuCar>(ABakuCar::StaticClass(), W, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); Other->FinishSpawning(W); Other->Setup(M, FLinearColor::Red); Other->Roll(Other->Nose() * Q.Theirs / .036f); } break; }
		Car->TestGas = T < 3 ? .6f : -.5f; Mark = FMath::Max(Mark, (float)P.Z - (float)Base.Z); if (Other) Sum = FMath::Max(Sum, Other->GetActorLocation().Z - Base.Z); Peak = FMath::Max(Peak, FMath::Abs(V.Z)); if (T > 6) { Say(FString::Printf(TEXT("crash %s: %s, highest middle %.0f cm, other car %.0f cm, up speed %.1f m/s, tilt %.0f deg, hardest push %.1f m/s"), Q.Name, Car->Worst > 0 ? TEXT("hit") : TEXT("MISSED"), Mark, Sum, Peak, Tilt, Car->Worst)); Next(40); }
	} break;
	}
}

// -BakuStreetShots: küçə maşınlarını arxadan və yandan çəkir: dönmə işığı, əyləc, dönmə, avtobus zolağı
void ABakuStreetShots::Tick(float Delta)
{
	Super::Tick(Delta); auto* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !PC->GetPawn()) return; T += Delta;
	if (!Cam) { FString At, X, Z; FVector P(457, 25, 1330); if (FParse::Value(FCommandLine::Get(), TEXT("DriveAt="), At, false) && At.Split(TEXT("_"), &X, &Z)) P = FVector(FCString::Atod(*X), 25, FCString::Atod(*Z)); PC->GetPawn()->SetActorHiddenInGame(true); Cam = GetWorld()->SpawnActor<ACameraActor>(Baku::ToWorld(P.X, P.Y, P.Z), FRotator(-35, 0, 0)); PC->SetViewTarget(Cam); return; }
	if (T < 16) return; Wait -= Delta; if (bAsked) { if (Wait < 0) { bAsked = false; if (++K >= 11) { FPlatformMisc::RequestExit(false); SetActorTickEnabled(false); } } return; }
	if (K >= 8) { auto* H = PC->GetHUD<ABakuHUD>(); if (!H) return; if (!H->bMap) { H->Open(true); } H->Look(K == 8 ? Baku::ToWorld(457, 0, 1330) : Baku::ToWorld(44000, 0, 27000), K == 8 ? 2400 : K == 9 ? 7000 : 9e5f); if (Wait > -.5f) return; FScreenshotRequest::RequestScreenshot(Baku::Shots() / FString::Printf(TEXT("k_%d.png"), K + 1), true, false); bAsked = true; Wait = 1; return; }
	auto* Tr = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass())); if (!Tr) return; FTransform W; const int32 Kind = K % 4; bool bOk = false;
	if (Kind == 3) { double BD = 3e9; for (int32 I = 0; I < ABakuBuses::Where.Num() && I < ABakuBuses::Which.Num(); I++) { const FVector B = ABakuBuses::Where[I]; const int32 Wish = K < 4 ? 1 : 2; const double Q = FVector::DistSquared2D(B, Cam->GetActorLocation()) + (ABakuBuses::Which[I].Value == Wish ? 0 : 2e9); if (Q < BD) { BD = Q; W = FTransform(ABakuBuses::Which[I].Key, B); bOk = true; } } } else bOk = Tr->Example(Kind, W);
	if (!bOk && T < 70) return; const FVector F = W.GetRotation().GetRightVector(), S = FVector(-F.Y, F.X, 0), P = W.GetLocation(), Eye = Kind == 3 ? P + F * 1250 + S * (K < 4 ? -520 : 480) + FVector(0, 0, 190) : P - F * 520 + S * (K < 4 ? -230 : 260) + FVector(0, 0, 210); Cam->SetActorLocationAndRotation(Eye, (P + F * (Kind == 3 ? 150 : 90) + FVector(0, 0, Kind == 3 ? 140 : 60) - Eye).Rotation());
	FScreenshotRequest::RequestScreenshot(Baku::Shots() / FString::Printf(TEXT("k_%d.png"), K + 1), false, false); bAsked = true; Wait = 1.6f;
}
void ABakuStartTest::Tick(float Delta)
{
	Super::Tick(Delta); auto* Car = Cast<ABakuCar>(UGameplayStatics::GetPlayerPawn(this, 0)); T += Delta; if (Step > 0) { Sum += Delta; Frames++; } auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(Baku::Shots() / N, true, false); };
	auto Tell = [&](const TCHAR* W) { const FVector P = Car ? Car->GetActorLocation() : FVector::ZeroVector; UE_LOG(LogTemp, Display, TEXT("BAKU START %s: %s at %.0f, %.0f, %.0f km/h, gear %d, up %.2f"), W, Car ? *Car->ModelName() : TEXT("NOT IN A CAR"), -P.X / 100, P.Y / 100, Car ? Car->SpeedKmh() : 0, Car ? Car->GearNow() : 0, Car ? Car->GetActorUpVector().Z : 0); if (Car) UE_LOG(LogTemp, Display, TEXT("BAKU START %s"), *Car->Tyres()); };
	if (Step == 0 && T > 12) { Step = 1; Tell(TEXT("standing")); Shot(TEXT("start1.png")); if (Car) Car->bTest = true; }
	if (Step == 1 && T > 13 && Car) { Car->TestGas = T < 18.5f ? .85f : T < 20 ? 0 : -1; if (T > 16.5f && Sum > 0 && Sum < 1e5f) { Step = 2; Tell(TEXT("driving")); Shot(TEXT("start2.png")); } }
	if (Step == 2 && Car) { Car->TestGas = T < 18.5f ? .85f : T < 20 ? 0 : -1; if (T > 20.6f) { Step = 3; Tell(TEXT("braking")); Shot(TEXT("start3.png")); } }
	const bool bViews = FParse::Param(FCommandLine::Get(), TEXT("CarViews"));
	if (bViews && Car && Step >= 3)
	{
		Car->TestGas = 0;
		Car->TestBrake = true;
		if (Step == 3 && T > 22) { Car->View(); Step++; }
		else if (Step == 4 && T > 23) { Shot(TEXT("drive_far.png")); Step++; }
		else if (Step == 5 && T > 24) { Car->View(); Step++; }
		else if (Step == 6 && T > 25) { Shot(TEXT("drive_hood.png")); Step++; }
		else if (Step == 7 && T > 26) { Car->RearOn(); Step++; }
		else if (Step == 8 && T > 27) { Shot(TEXT("drive_rear.png")); Step++; }
		else if (Step == 9 && T > 28) { Car->RearOff(); Car->View(); Step++; }
		else if (Step == 10 && T > 29) { Shot(TEXT("drive_return.png")); Step++; }
	}
	if ((!bViews && Step == 3 && T > 23) || T > 30) { Tell(TEXT("end")); UE_LOG(LogTemp, Display, TEXT("BAKU START DONE, average %.0f fps"), Frames / FMath::Max(Sum, .01f)); FPlatformMisc::RequestExit(false); SetActorTickEnabled(false); }
}
