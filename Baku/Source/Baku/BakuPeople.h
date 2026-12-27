#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "GameFramework/Actor.h"
#include "BakuPeople.generated.h"

/** Idle, walk and run mixed by speed, without a blueprint. */
USTRUCT()
struct FBakuAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FBakuAnimProxy() {}
	FBakuAnimProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	class UAnimSequence* Clip[3] = { nullptr, nullptr, nullptr }; float Pace[3] = { 0, 1.35f, 3.9f }; FVector Drift[3]; float Speed = 0, Phase = 0, Rest = 0;
	virtual void Update(float Delta) override;
	virtual bool Evaluate(FPoseContext& Output) override;
private:
	void Get(int32 I, FPoseContext& To) const;
};
UCLASS(transient, NotBlueprintable)
class UBakuAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Clips; float Pace[3] = { 0, 1.35f, 3.9f }; FVector Drift[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector }; float Speed = 0, Start = 0;
	/** Loads the moves for a man or a woman. */
	void Dress(bool bFemale);
	virtual void NativeUpdateAnimation(float Delta) override;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBakuAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete P; }
};

/** People on the pavements round the player. */
UCLASS()
class ABakuPeople : public AActor
{
	GENERATED_BODY()
public:
	ABakuPeople();
	float RoadLimit(const FVector& At, const FVector& Forward, float Speed, float Length, float Width) const;
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	UPROPERTY(EditAnywhere, Category = "Baku") int32 Count = 70;
	/** Puts one of the models on a component. The figure stands on the component's origin and looks along +X. */
	static bool Dress(class USkeletalMeshComponent* C, int32 Index); static int32 Models();
private:
	struct FPerson { int32 From = -1, To = -1, Companion = -1; float Pace = 1.3f, Speed = 0, Wait = 0, Side = 0, Dodge = 0; FVector Away = FVector::ZeroVector, Pos = FVector::ZeroVector; float Yaw = 0; };
	TArray<FPerson> List; UPROPERTY() TArray<TObjectPtr<class USkeletalMeshComponent>> Bodies; bool Spawn(int32 I, float Min); FVector Focus() const;
};
