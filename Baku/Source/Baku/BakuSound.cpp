#include "BakuSound.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuMetro.h"
#include "BakuRooms.h"
#include "BakuTraffic.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

static const int32 Rate = 24000;
ABakuSound::ABakuSound() { PrimaryActorTick.bCanEverTick = true; Out = CreateDefaultSubobject<UAudioComponent>(TEXT("Out")); RootComponent = Out; Out->bAutoActivate = false; Out->bAllowSpatialization = false; Out->bIsUISound = true; }
void ABakuSound::BeginPlay()
{
	Super::BeginPlay(); R.Initialize(99); Wave = NewObject<USoundWaveProcedural>(this); Wave->SetSampleRate(Rate); Wave->NumChannels = 1; Wave->Duration = INDEFINITELY_LOOPING_DURATION; Wave->SoundGroup = SOUNDGROUP_Default; Wave->bLooping = false; Out->SetSound(Wave); Out->Play();
}
void ABakuSound::Tick(float Delta)
{
	Super::Tick(Delta); if (!Wave) return; const int32 Want = Rate / 5 * 2, Have = Wave->GetAvailableAudioByteCount(); if (Have > Want) return; const int32 N = FMath::Min((Want - Have) / 2 + 256, Rate / 4);
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); const auto* Car = Cast<ABakuCar>(P); FVector Door; const bool bIn = ABakuRooms::Inside(this, Door); const float Kmh = Car ? FMath::Abs(Car->SpeedKmh()) : 0;
	// a five-speed gearbox: the engine climbs in every gear and drops at the change
	const float Aim = Car ? Car->RpmNow() : 800, Skid = Car ? Car->Skid() : 0;
	static float Bang = 0; if (ABakuCar::Bump > 0) { Bang = FMath::Max(Bang, ABakuCar::Bump); ABakuCar::Bump = 0; } const FVector G = P ? Baku::ToGame(P->GetActorLocation()) : FVector::ZeroVector; const float Shore = FMath::Clamp(1 - (G.Y - 2) / 14, 0.f, 1.f) * (bIn ? 0 : 1); const float Walk = P && !Car && !bIn ? P->GetVelocity().Size2D() / 100 : P && !Car ? P->GetVelocity().Size2D() / 130 : 0; const float Night = ABakuTraffic::Night(), City = bIn ? .012f : .05f * (1 - .45f * Night); if (HornT > 9 && R.GetFraction() < Delta * .05f && !bIn) { HornT = 0; HornF = R.FRandRange(330, 520); }
	Bytes.SetNumUninitialized(N * 2); int16* S = reinterpret_cast<int16*>(Bytes.GetData()); const float Dt = 1.f / Rate; const float CarVol = Car ? .15f + .17f * Car->Throttle() + .05f * FMath::Clamp(Kmh / 90, 0.f, 1.f) : 0;
	for (int32 I = 0; I < N; I++)
	{
		Rpm += (Aim - Rpm) * .0006f; Vol += (CarVol - Vol) * .0004f; Phase += Rpm / 60 * 2 * Dt; if (Phase > 1) Phase -= 1; const float W = R.FRandRange(-1, 1);
		float E = 0; for (int32 K = 1; K < 7; K++) E += FMath::Sin(Phase * UE_TWO_PI * K + K * .7f) / K * (K % 2 ? 1 : .7f); E += FMath::Sin(Phase * UE_PI) * .8f; Low += (E * .5f + W * .12f * Vol - Low) * .16f; float V = Low * Vol;
		Low2 += (W - Low2) * .02f; V += Low2 * (City + FMath::Clamp(Kmh / 130, 0.f, 1.f) * .35f); Hum += (W - Hum) * .004f; V += Hum * City * 2.2f;
		SeaT += Dt; Sea += (W - Sea) * .07f; V += Sea * Shore * .16f * (.35f + .65f * FMath::Pow(.5f + .5f * FMath::Sin(SeaT * .72f), 2)) * (Car ? .4f : 1);
		if (Walk > .3f) { StepT += Dt * (Walk > 2.2f ? 2.75f : 1.75f); if (StepT > 1) { StepT -= 1; Step = 0; } } Step += Dt; if (Step < .09f) V += Low2 * 3.2f * FMath::Exp(-Step * 60) + W * .05f * FMath::Exp(-Step * 110);
		if (Skid > .05f) { SkidP += (690 + 60 * Low2 * 20) * Dt; if (SkidP > 1) SkidP -= 1; V += (FMath::Sin(SkidP * UE_TWO_PI) * .3f + Low2 * 2.2f) * Skid * .12f; } HornT += Dt; if (HornT < .38f) V += (FMath::Sin(HornT * HornF * UE_TWO_PI) + FMath::Sin(HornT * HornF * 1.26f * UE_TWO_PI)) * .012f;
		{ static float Honk = 0, HonkP = 0; Honk += ((Car && ABakuCar::Horn ? 1.f : 0.f) - Honk) * .004f; if (Honk > .002f) { HonkP += Dt; V += (FMath::Tanh(3 * FMath::Sin(HonkP * 415 * UE_TWO_PI)) + FMath::Tanh(3 * FMath::Sin(HonkP * 523 * UE_TWO_PI))) * .13f * Honk; } else HonkP = 0; } if (const float Rm = ABakuMetro::Rumble; Rm > .01f) V += (Low2 * 2.6f + Hum * 6) * Rm * .5f; if (Bang > .002f) { static float Ring = 0; Ring += Dt; Bang *= 1 - Dt * 9; V += (Low2 * 9 + W * .28f * Bang + (FMath::Sin(Ring * 1210) + FMath::Sin(Ring * 1987) + FMath::Sin(Ring * 3110)) * .1f) * Bang; } S[I] = (int16)(FMath::Clamp(FMath::Tanh(V * 1.4f), -1.f, 1.f) * 23000);
	}
	Wave->QueueAudio(Bytes.GetData(), Bytes.Num());
}
