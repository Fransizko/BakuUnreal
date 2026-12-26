#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BakuMaker.generated.h"

/** Editor only: turns an exported .gltf (always written by export_gltf.js) straight into a mesh of the project, many times faster than the general importer. */
UCLASS()
class UBakuMaker : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** File and Far are .gltf files, Far may be empty. Package is like /Game/City/City_0_1. Surfaces are given by slot name. Returns the number of triangles, 0 when it failed. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static int32 Make(const FString& File, const FString& Far, const FString& Package, const TMap<FName, class UMaterialInterface*>& Surfaces, bool bCollide);
	/** Frees everything that is no longer used, at once. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static void Clean();
	/** Compares a mesh with one made by the general importer, for testing. */
	UFUNCTION(BlueprintCallable, Category = "Baku") static FString Look(class UStaticMesh* Mesh);
};
