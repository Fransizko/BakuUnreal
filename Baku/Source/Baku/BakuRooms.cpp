#include "BakuRooms.h"
#include "BakuMetro.h"
#include "BakuPeople.h"
#include "BakuTraffic.h"
#include "BakuWalker.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static const FVector Home(0, 0, 90000);
ABakuRooms::ABakuRooms()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); Room = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Room")); Room->SetupAttachment(RootComponent); Room->SetCollisionProfileName(TEXT("BlockAll")); Room->SetMobility(EComponentMobility::Movable);
	for (int32 I = 0; I < 12; I++) { auto* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), I)); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetAttenuationRadius(900); L->SetSourceRadius(18); L->SetCastShadows(I < 3); Lamps.Add(L); }
	for (int32 I = 0; I < 7; I++) { auto* P = CreateDefaultSubobject<USkeletalMeshComponent>(*FString::Printf(TEXT("Folk%d"), I)); P->SetupAttachment(RootComponent); P->SetCollisionProfileName(TEXT("NoCollision")); P->SetVisibility(false); Folk.Add(P); }
}
ABakuRooms* ABakuRooms::Get(const UObject* W) { return Cast<ABakuRooms>(UGameplayStatics::GetActorOfClass(W, ABakuRooms::StaticClass())); }
bool ABakuRooms::Inside(const UObject* W, FVector& Door) { if (ABakuMetro::Below(W, Door)) return true; static TWeakObjectPtr<ABakuRooms> R; if (!R.IsValid()) R = Get(W); if (!R.IsValid() || !R->Now) return false; Door = R->Now->Door; return true; }
bool ABakuRooms::AtDoor(const FVector& At) const { const FVector L = At - Home; return Now && FMath::Abs(L.X) < 190 && L.Y < 270; }
bool ABakuRooms::Enter(ABakuWalker* Who, const Baku::FFront& F)
{
	static const TCHAR* Kinds[] = { TEXT("market"), TEXT("cafe"), TEXT("restaurant"), TEXT("pharmacy"), TEXT("bank"), TEXT("clothes"), TEXT("electronics"), TEXT("beauty"), TEXT("clothes"), TEXT("cafe"), TEXT("market"), TEXT("electronics"), TEXT("market"), TEXT("lobby"), TEXT("home"), TEXT("house"), TEXT("school"), TEXT("clinic"), TEXT("office"), TEXT("mosque") };
	if (!Data) { FString S; if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/rooms.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), Data) || !Data) return false; }
	const FString Kind = Kinds[FMath::Clamp(F.Cat, 0, 19)]; TSharedPtr<FJsonObject> R; for (auto& V : Data->GetArrayField(TEXT("rooms"))) if (V->AsObject()->GetStringField(TEXT("name")) == Kind) R = V->AsObject(); auto* M = ABakuTraffic::Mesh(TEXT("Room_") + Kind, TEXT("Rooms")); if (!R || !M) return false;
	Room->SetStaticMesh(M); Room->SetWorldLocation(Home); for (int32 I = 0; I < M->GetStaticMaterials().Num(); I++) { Room->SetMaterial(I, M->GetMaterial(I)); if (M->GetStaticMaterials()[I].MaterialSlotName.ToString().Contains(TEXT("accent"))) Room->CreateDynamicMaterialInstance(I)->SetVectorParameterValue(TEXT("Color"), F.Color); }
	const bool bWarm = R->GetBoolField(TEXT("warm")); const auto& L = R->GetArrayField(TEXT("lights")); for (int32 I = 0; I < Lamps.Num(); I++) { if (I < L.Num()) { const auto& P = L[I]->AsArray(); Lamps[I]->SetWorldLocation(Home + Baku::ToWorld(P[0]->AsNumber(), P[1]->AsNumber() - .35, P[2]->AsNumber())); Lamps[I]->SetIntensity(bWarm ? 260 : 330); Lamps[I]->SetLightColor(bWarm ? FLinearColor(1, .77f, .5f) : FLinearColor(1, .96f, .9f)); } else Lamps[I]->SetIntensity(0); }
	const auto& Q = R->GetArrayField(TEXT("people")); const int32 Seed = GetTypeHash(F.Id); for (int32 I = 0; I < Folk.Num(); I++) { Folk[I]->SetVisibility(I < Q.Num()); if (I >= Q.Num()) continue; const auto& P = Q[I]->AsArray(); ABakuPeople::Dress(Folk[I], FMath::Abs(Seed + I * 5) % FMath::Max(1, ABakuPeople::Models())); const FVector D = Baku::Heading(P[2]->AsNumber()); Folk[I]->SetWorldLocationAndRotation(Home + Baku::ToWorld(P[0]->AsNumber(), 0, P[1]->AsNumber()), Baku::Facing(D)); }
	Now = &F; Look = FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(F.Normal.Y, F.Normal.X)), 0); Who->SetActorLocationAndRotation(Home + FVector(0, 235, 96), FRotator(0, 90, 0), false, nullptr, ETeleportType::TeleportPhysics); if (auto* PC = Cast<APlayerController>(Who->GetController())) PC->SetControlRotation(FRotator(-6, 90, 0)); if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) S->SetInside(true); return true;
}
void ABakuRooms::Leave(ABakuWalker* Who)
{
	if (!Now) return; const FVector To = Now->Door + Now->Normal * 95; Now = nullptr; Room->SetStaticMesh(nullptr); for (auto& L : Lamps) L->SetIntensity(0); for (auto& P : Folk) P->SetVisibility(false); if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) S->SetInside(false);
	FHitResult H; FCollisionQueryParams Ask(NAME_None, true, Who); FVector At = To + FVector(0, 0, 110); if (GetWorld()->LineTraceSingleByChannel(H, To + FVector(0, 0, 170), To - FVector(0, 0, 400), ECC_Visibility, Ask)) At = H.ImpactPoint + FVector(0, 0, Who->GetSimpleCollisionHalfHeight() + 5); Who->SetActorLocationAndRotation(At, Look, false, nullptr, ETeleportType::TeleportPhysics); if (auto* PC = Cast<APlayerController>(Who->GetController())) PC->SetControlRotation(Look);
}
