#include "BakuWalker.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BakuCar.h"
#include "Misc/ConfigCacheIni.h"
#include "TimerManager.h"
#include "BakuCarTest.h"
#include "BakuCity.h"
#include "BakuGuide.h"
#include "BakuBuses.h"
#include "BakuController.h"
#include "BakuHUD.h"
#include "BakuMetro.h"
#include "BakuParade.h"
#include "BakuLanes.h"
#include "BakuSea.h"
#include "BakuPeople.h"
#include "BakuRooms.h"
#include "BakuScatter.h"
#include "BakuSound.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "BakuTraffic.h"
#include "BakuWorld.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

ABakuWalker::ABakuWalker()
{
	GetCapsuleComponent()->InitCapsuleSize(32.f, 90.f);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0, 0, 72));
	Camera->bUsePawnControlRotation = true;
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm")); Arm->SetupAttachment(GetCapsuleComponent()); Arm->SetRelativeLocation(FVector(0, 0, 62)); Arm->TargetArmLength = 270; Arm->SocketOffset = FVector(0, 42, 12); Arm->bUsePawnControlRotation = true; Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 16; Arm->ProbeSize = 14;
	Back = CreateDefaultSubobject<UCameraComponent>(TEXT("Back")); Back->SetupAttachment(Arm); Back->SetFieldOfView(78); Camera->SetActive(false); bUseControllerRotationYaw = false;
	UCharacterMovementComponent* M = GetCharacterMovement(); M->bOrientRotationToMovement = true; M->RotationRate = FRotator(0, 540, 0); M->MaxAcceleration = 1400; M->BrakingDecelerationWalking = 1500;
	M->MaxWalkSpeed = 190.f; M->MaxStepHeight = 42.f; M->JumpZVelocity = 420.f; M->SetWalkableFloorAngle(50.f);
}
void ABakuWalker::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis("Forward", this, &ABakuWalker::Forward);
	Input->BindAxis("Right", this, &ABakuWalker::Right);
	Input->BindAxis("Turn", this, &APawn::AddControllerYawInput);
	Input->BindAxis("Look", this, &APawn::AddControllerPitchInput);
	Input->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	Input->BindAction("Run", IE_Pressed, this, &ABakuWalker::Run);
	Input->BindAction("Run", IE_Released, this, &ABakuWalker::Walk);
	Input->BindAction("Use", IE_Pressed, this, &ABakuWalker::Use);
	Input->BindAction("View", IE_Pressed, this, &ABakuWalker::View);
	Input->BindAction("Map", IE_Pressed, this, &ABakuWalker::MapKey);
	Input->BindAction("Night", IE_Pressed, this, &ABakuWalker::NightKey);
}
void ABakuWalker::Forward(float V) { if (V != 0.f) AddMovementInput(FRotationMatrix(FRotator(0, GetControlRotation().Yaw, 0)).GetUnitAxis(EAxis::X), V); }
void ABakuWalker::Right(float V) { if (V != 0.f) AddMovementInput(FRotationMatrix(FRotator(0, GetControlRotation().Yaw, 0)).GetUnitAxis(EAxis::Y), V); }
void ABakuWalker::Run() { GetCharacterMovement()->MaxWalkSpeed = 560.f; }
void ABakuWalker::BeginPlay()
{
	Super::BeginPlay(); if (ABakuPeople::Dress(GetMesh(), 9)) { GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -91), FRotator(0, -90, 0)); GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	{ FVector L; if (ABakuController::Last(L)) { const auto& C = Baku::City(); int32 B = -1; double BD = 4e8; for (int32 I = 0; I < C.Paths.Num(); I++) { const double D = FVector::DistSquared(C.Paths[I], L); if (D < BD) { BD = D; B = I; } } if (B >= 0) SetActorLocation(C.Paths[B] + FVector(0, 0, GetSimpleCollisionHalfHeight() + 25), false, nullptr, ETeleportType::TeleportPhysics); } }
	if (auto* G = ABakuWorld::Get(this)) { G->Rush(GetActorLocation()); Hold(true); }
	if (!FParse::Param(FCommandLine::Get(), TEXT("BakuOnFoot")) && !FParse::Param(FCommandLine::Get(), TEXT("BakuEmpty")) && (!ABakuController::Testing() || FParse::Param(FCommandLine::Get(), TEXT("BakuStartTest")))) GetWorldTimerManager().SetTimerForNextTick(this, &ABakuWalker::StartInCar);
}
static ABakuCar* CarNear(const AActor* Me, float Reach) { ABakuCar* B = nullptr; float BD = Reach; for (TActorIterator<ABakuCar> I(Me->GetWorld()); I; ++I) { const float D = FVector::Dist((*I)->GetActorLocation(), Me->GetActorLocation()); if (D < BD) { BD = D; B = *I; } } return B; }
void ABakuWalker::Tick(float Delta)
{
	Super::Tick(Delta); if (auto* G = ABakuWorld::Get(this); G && IsPlayerControlled() && GetActorLocation().Z < 80000) { const bool bOk = G->Solid(GetActorLocation()); FVector H; if (!bOk && !bHeld) Hold(false); else if (bOk && bHeld && G->Ground(GetActorLocation(), H)) { const double Z = H.Z + GetSimpleCollisionHalfHeight() + 5; if (bDrop || GetActorLocation().Z < Z) SetActorLocation(FVector(H.X, H.Y, Z), false, nullptr, ETeleportType::TeleportPhysics); bHeld = bDrop = false; GetCharacterMovement()->SetMovementMode(MOVE_Falling); } }
	{ const auto* PC = Cast<APlayerController>(GetController()); const bool bNear = PC && PC->PlayerCameraManager && FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), GetActorLocation() + FVector(0, 0, 62)) < 105; const bool bShow = !bEyes && !bNear; if (GetMesh()->IsVisible() != bShow) GetMesh()->SetVisibility(bShow); } if (auto* A = Cast<UBakuAnim>(GetMesh()->GetAnimInstance())) A->Speed = GetVelocity().Size2D() / 100; const float Now = GetWorld()->GetTimeSeconds(); if (Now < NextLook || !IsPlayerControlled()) return; NextLook = Now + .2f; Prompt.Empty(); const FVector At = GetActorLocation(); FString N;
	if (auto* Mt = ABakuMetro::Get(this)) { Prompt = Mt->Ask(At); if (Mt->Station >= 0 || !Prompt.IsEmpty()) return; }
	if (auto* R = ABakuRooms::Get(this); R && R->Now) { Place = R->Now->Text; if (R->AtDoor(At)) Prompt = TEXT("E  Çıxış"); return; }
	const auto* D = Baku::City().FrontNear(At, 230); if (D) Prompt = TEXT("E  ") + D->Text;
	else if (auto* C = CarNear(this, 340)) Prompt = TEXT("E  ") + C->ModelName(); else if (auto* T = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass())); T && T->Near(At, 330, N)) Prompt = TEXT("E  ") + N;
	const auto* F = Baku::City().FrontNear(At, 900, true); const auto* S = Baku::City().StreetAt(At, 4000); Place = F ? F->Text : S ? S->Name : FString();
}
void ABakuWalker::Use()
{
	auto* PC = Cast<APlayerController>(GetController()); if (!PC) return; if (auto* Mt = ABakuMetro::Get(this); Mt && Mt->Use(this)) return; if (auto* R = ABakuRooms::Get(this)) { if (R->Now) { if (R->AtDoor(GetActorLocation())) R->Leave(this); return; } if (const auto* D = Baku::City().FrontNear(GetActorLocation(), 230)) { if (R->Enter(this, *D)) return; } }
	ABakuCar* C = CarNear(this, 340);
	if (!C) if (auto* T = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass()))) { int32 M; FLinearColor K; FTransform W; if (T->Take(GetActorLocation(), 330, M, K, W)) { W.AddToTranslation(FVector(0, 0, ABakuCar::Middle(M) + 2)); W = ABakuCar::Stand(W); C = GetWorld()->SpawnActorDeferred<ABakuCar>(ABakuCar::StaticClass(), W, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); C->FinishSpawning(W); C->Setup(M, K); } }
	if (C) GetIn(C);
}
void ABakuWalker::GetIn(ABakuCar* C) { auto* PC = Cast<APlayerController>(GetController()); if (!PC) return; C->Driver = this; SetActorHiddenInGame(true); SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement(); PC->Possess(C); }
void ABakuWalker::StartInCar()
{
	const auto& L = Baku::City().Cars; if (!L.Num() || !GetController()) return; FString Id = TEXT("priorab"); if (GConfig) GConfig->GetString(TEXT("Baku"), TEXT("LastCar"), Id, GGameUserSettingsIni); FParse::Value(FCommandLine::Get(), TEXT("StartCar="), Id);
	int32 M = L.IndexOfByPredicate([&](const auto& Q) { return Q.Id == Id; }); if (M < 0) M = FMath::Max(0, L.IndexOfByPredicate([](const auto& Q) { return Q.Id == TEXT("priorab"); })); FRandomStream R(M * 7 + 3);
	const FTransform W(FQuat::Identity, GetActorLocation() + FVector(0, 0, 60)); auto* C = GetWorld()->SpawnActorDeferred<ABakuCar>(ABakuCar::StaticClass(), W, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); C->FinishSpawning(W); C->Setup(M, Baku::PaintFor(L[M].Colors, R)); bHeld = bDrop = false; GetIn(C); C->ToRoad(); C->Fresh = 1.2f;
}
void ABakuWalker::GetOut(ABakuCar* C)
{
	auto* PC = Cast<APlayerController>(C->GetController()); if (!PC) return; FVector Side = -C->GetActorRightVector(); Side.Z = 0; Side.Normalize(); FVector To = C->GetActorLocation() + Side * 190 + FVector(0, 0, 60); FCollisionQueryParams Ask(NAME_None, true, this); Ask.AddIgnoredActor(C); FHitResult H; if (GetWorld()->LineTraceSingleByChannel(H, C->GetActorLocation() + FVector(0, 0, 60), To, ECC_Visibility, Ask)) To = C->GetActorLocation() - Side * 190 + FVector(0, 0, 60);
	if (GetWorld()->LineTraceSingleByChannel(H, To + FVector(0, 0, 150), To - FVector(0, 0, 500), ECC_Visibility, Ask)) To.Z = H.ImpactPoint.Z + GetSimpleCollisionHalfHeight() + 4; SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics); SetActorHiddenInGame(false); SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Walking); PC->Possess(this); PC->SetControlRotation(FRotator(0, C->GetActorRotation().Yaw, 0));
}
void ABakuWalker::Hold(bool bToGround) { bHeld = true; bDrop = bToGround; GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement(); }
void ABakuWalker::View() { bEyes = !bEyes; Camera->SetActive(bEyes); Back->SetActive(!bEyes); bUseControllerRotationYaw = bEyes; GetCharacterMovement()->bOrientRotationToMovement = !bEyes; }
void ABakuWalker::MapKey() { if (auto* PC = Cast<APlayerController>(GetController())) if (auto* H = PC->GetHUD<ABakuHUD>()) H->Map2(); }
void ABakuWalker::NightKey() { if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) S->Set((S->Part + 1) % 3); }
void ABakuWalker::Walk() { GetCharacterMovement()->MaxWalkSpeed = 190.f; }
ABakuGameMode::ABakuGameMode() { DefaultPawnClass = ABakuWalker::StaticClass(); HUDClass = ABakuHUD::StaticClass(); PlayerControllerClass = ABakuController::StaticClass(); }
void ABakuGameMode::BeginPlay() { Super::BeginPlay(); if (FParse::Param(FCommandLine::Get(), TEXT("BakuParade"))) GetWorld()->SpawnActor<ABakuParade>(); if (FParse::Param(FCommandLine::Get(), TEXT("BakuCarTest"))) GetWorld()->SpawnActor<ABakuCarTest>(); if (FParse::Param(FCommandLine::Get(), TEXT("BakuStartTest"))) GetWorld()->SpawnActor<ABakuStartTest>(); if (FParse::Param(FCommandLine::Get(), TEXT("BakuStreetShots"))) GetWorld()->SpawnActor<ABakuStreetShots>(); FString F; int32 Part = 0; FParse::Value(FCommandLine::Get(), TEXT("BakuPart="), Part); GetWorld()->SpawnActor<ABakuSky>()->Set(Part, true); GetWorld()->SpawnActor<ABakuSea>(); if (!FParse::Param(FCommandLine::Get(), TEXT("BakuEmpty"))) { GetWorld()->SpawnActor<ABakuRooms>(); GetWorld()->SpawnActor<ABakuTraffic>(); GetWorld()->SpawnActor<ABakuBuses>(); GetWorld()->SpawnActor<ABakuLanes>(); GetWorld()->SpawnActor<ABakuGuide>(); GetWorld()->SpawnActor<ABakuMetro>(); GetWorld()->SpawnActor<ABakuPeople>(); GetWorld()->SpawnActor<ABakuSound>(); } if (FParse::Value(FCommandLine::Get(), TEXT("BakuShots="), F)) GetWorld()->SpawnActor<ABakuShots>(); if (FParse::Param(FCommandLine::Get(), TEXT("BakuWalk"))) GetWorld()->SpawnActor<ABakuWalkTest>(); if (FParse::Param(FCommandLine::Get(), TEXT("BakuDrive"))) GetWorld()->SpawnActor<ABakuDriveTest>(); }
