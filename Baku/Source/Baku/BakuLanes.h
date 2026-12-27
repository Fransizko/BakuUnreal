#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BakuLanes.generated.h"

/** Avtobus zolaqları. Yerləri realdır (OpenStreetMap, BakuData/busLanes.json, Generator/Tools/busLanes.cjs), görünüşü Füzuli küçəsinin fotosuna görədir: sağ zolaq, ağ bütöv xətt və BUS yazısı. */
UCLASS()
class ABakuLanes : public AActor
{
	GENERATED_BODY()
public:
	ABakuLanes();
	virtual void Tick(float Delta) override;
	/** Bu küçənin (istiqamətli hissənin) sağ zolağı avtobuslarındır. */
	static bool Bus(int32 Edge);
	/** Küçənin bu istiqamətdəki zolaqlarının sayı, avtobus zolağı da daxil. */
	static int32 Mine(int32 Edge);
	/** Maşınlara qalan zolaqlar. */
	static int32 Cars(int32 Edge) { const int32 N = Mine(Edge); return N > 1 && Bus(Edge) ? N - 1 : N; }
	/** Yolun oxundan sağa məsafə, m. Lane: 0 maşınların ən sağ zolağı; -1 avtobusun yeri. */
	static float Offset(int32 Edge, int32 Lane);
private:
	struct FMark { int32 Edge; float At; bool bWord; };
	struct FCell { TArray<FMark> Work; int32 Done = 0; TArray<FTransform> Out; TObjectPtr<class UInstancedStaticMeshComponent> Mesh; bool bReady = false; };
	static const TMap<int32, int32>& All(); static float Corner(int32 Node);
	TMap<FIntPoint, TArray<FMark>> Marks; TMap<FIntPoint, FCell> Live; bool bPlanned = false; float NextLook = 0; int32 Painted = 0;
	void Plan(); bool Paint(const FMark& M, TArray<FTransform>& Out, int32& Budget); bool Road(const FVector& At, FVector& Hit, FVector& Up) const;
};
