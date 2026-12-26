#include "BakuMaker.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "RenderingThread.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

#if WITH_EDITOR
static bool Read(const FString& File, FMeshDescription& D, TArray<FName>& Names)
{
	FString S; TSharedPtr<FJsonObject> G; TArray<uint8> B; if (!FFileHelper::LoadFileToString(S, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), G) || !G || !FFileHelper::LoadFileToArray(B, *FPaths::ChangeExtension(File, TEXT("bin")))) return false;
	const auto& Acc = G->GetArrayField(TEXT("accessors")); const auto& Views = G->GetArrayField(TEXT("bufferViews")); const auto& Mats = G->GetArrayField(TEXT("materials"));
	auto At = [&](int32 I, int32& Count, int32& Type) { auto A = Acc[I]->AsObject(); auto V = Views[A->GetIntegerField(TEXT("bufferView"))]->AsObject(); Count = A->GetIntegerField(TEXT("count")); Type = A->GetIntegerField(TEXT("componentType")); int32 O = 0, O2 = 0; V->TryGetNumberField(TEXT("byteOffset"), O); A->TryGetNumberField(TEXT("byteOffset"), O2); return B.GetData() + O + O2; };
	FStaticMeshAttributes M(D); M.Register(); auto Pos = M.GetVertexPositions(); auto Nor = M.GetVertexInstanceNormals(); auto Uv = M.GetVertexInstanceUVs(); auto Col = M.GetVertexInstanceColors(); auto Slot = M.GetPolygonGroupMaterialSlotNames(); Uv.SetNumChannels(1);
	int32 AllV = 0, AllT = 0, C, T; for (auto& Me : G->GetArrayField(TEXT("meshes"))) for (auto& Pr : Me->AsObject()->GetArrayField(TEXT("primitives"))) { auto P = Pr->AsObject(); At(P->GetObjectField(TEXT("attributes"))->GetIntegerField(TEXT("POSITION")), C, T); AllV += C; At(P->GetIntegerField(TEXT("indices")), C, T); AllT += C / 3; }
	D.ReserveNewVertices(AllV); D.ReserveNewVertexInstances(AllV); D.ReserveNewTriangles(AllT); D.ReserveNewEdges(AllT * 3 / 2); TMap<FName, FPolygonGroupID> Groups;
	for (auto& Me : G->GetArrayField(TEXT("meshes"))) for (auto& Pr : Me->AsObject()->GetArrayField(TEXT("primitives")))
	{
		auto P = Pr->AsObject(); auto Q = P->GetObjectField(TEXT("attributes")); int32 N, NI, X; const float* V = (const float*)At(Q->GetIntegerField(TEXT("POSITION")), N, X); const float* Nm = (const float*)At(Q->GetIntegerField(TEXT("NORMAL")), C, X); int32 K; const float* U = Q->TryGetNumberField(TEXT("TEXCOORD_0"), K) ? (const float*)At(K, C, X) : nullptr; const uint8* W = Q->TryGetNumberField(TEXT("COLOR_0"), K) ? At(K, C, X) : nullptr; int32 IT; const uint8* I = At(P->GetIntegerField(TEXT("indices")), NI, IT);
		const FName Name(*Mats[P->GetIntegerField(TEXT("material"))]->AsObject()->GetStringField(TEXT("name"))); FPolygonGroupID Gr; if (auto* Old = Groups.Find(Name)) Gr = *Old; else { Gr = D.CreatePolygonGroup(); Slot[Gr] = Name; Groups.Add(Name, Gr); Names.Add(Name); }
		TArray<FVertexInstanceID> Inst; Inst.SetNumUninitialized(N);
		for (int32 J = 0; J < N; J++) { const FVertexID Vx = D.CreateVertex(); Pos[Vx] = FVector3f(V[J * 3] * 100, V[J * 3 + 2] * 100, V[J * 3 + 1] * 100); const FVertexInstanceID In = Inst[J] = D.CreateVertexInstance(Vx); Nor[In] = FVector3f(Nm[J * 3], Nm[J * 3 + 2], Nm[J * 3 + 1]).GetSafeNormal(); if (U) Uv.Set(In, 0, FVector2f(U[J * 2], U[J * 2 + 1])); Col[In] = W ? FVector4f(FLinearColor::FromSRGBColor(FColor(W[J * 4], W[J * 4 + 1], W[J * 4 + 2], W[J * 4 + 3]))) : FVector4f(1, 1, 1, 1); }
		auto Ix = [&](int32 J) { return IT == 5125 ? (int32)((const uint32*)I)[J] : (int32)((const uint16*)I)[J]; };
		for (int32 J = 0; J + 2 < NI; J += 3) { const int32 A = Ix(J), E = Ix(J + 1), F = Ix(J + 2); if (A == E || E == F || A == F) continue; const FVector3f PA(V[A * 3], V[A * 3 + 1], V[A * 3 + 2]), PE(V[E * 3], V[E * 3 + 1], V[E * 3 + 2]), PF(V[F * 3], V[F * 3 + 1], V[F * 3 + 2]); if (FVector3f::CrossProduct(PE - PA, PF - PA).SizeSquared() < 1e-10f) continue; const FVertexInstanceID R[] = { Inst[A], Inst[E], Inst[F] }; D.CreateTriangle(Gr, R); }
	}
	return D.Triangles().Num() > 0;
}
#endif

int32 UBakuMaker::Make(const FString& File, const FString& Far, const FString& Package, const TMap<FName, UMaterialInterface*>& Surfaces, bool bCollide)
{
#if WITH_EDITOR
	FMeshDescription D[4]; TArray<FName> Names, FarNames[3]; if (!Read(File, D[0], Names)) return 0; TArray<FString> Fars; Far.ParseIntoArray(Fars, TEXT("|")); int32 Levels = 1; for (const FString& Q : Fars) if (Levels < 4 && Read(Q, D[Levels], FarNames[Levels - 1])) Levels++; const bool bCar = Package.Contains(TEXT("/Autos/"));
	UPackage* P = CreatePackage(*Package); P->FullyLoad(); const FName Name(*FPackageName::GetShortName(Package)); UStaticMesh* M = FindObject<UStaticMesh>(P, *Name.ToString()); if (!M) M = NewObject<UStaticMesh>(P, Name, RF_Public | RF_Standalone); else M->PreEditChange(nullptr);
	M->SetNumSourceModels(0); TArray<FStaticMaterial> Mats; for (const auto& L : { Names, FarNames[0], FarNames[1], FarNames[2] }) for (FName N : L) if (!Mats.ContainsByPredicate([&](const FStaticMaterial& S) { return S.MaterialSlotName == N; })) { auto* const* S = Surfaces.Find(N); if (!S || !*S) UE_LOG(LogTemp, Warning, TEXT("BAKU no surface %s for %s"), *N.ToString(), *Package); Mats.Add(FStaticMaterial(S ? *S : nullptr, N, N)); }
	M->SetStaticMaterials(Mats); M->GetSectionInfoMap().Clear(); M->bAutoComputeLODScreenSize = false; M->SetLightMapCoordinateIndex(0); M->bGenerateMeshDistanceField = false;
	for (int32 L = 0; L < Levels; L++)
	{
		FStaticMeshSourceModel& S = M->AddSourceModel(); auto& B = S.BuildSettings; B.bRecomputeNormals = false; B.bRecomputeTangents = L == 0; B.bUseMikkTSpace = false; B.bRemoveDegenerates = false; B.bGenerateLightmapUVs = false; B.bUseFullPrecisionUVs = true; B.bBuildReversedIndexBuffer = false; B.DistanceFieldResolutionScale = 0; S.ScreenSize.Default = L == 0 ? 1.f : !bCar ? .42f : L == 1 ? (Levels > 2 ? .24f : .1f) : .07f; S.ReductionSettings.PercentTriangles = 1;
		M->CreateMeshDescription(L, MoveTemp(D[L])); M->CommitMeshDescription(L); const auto& Used = L ? FarNames[L - 1] : Names; for (int32 I = 0; I < Used.Num(); I++) { FMeshSectionInfo Info(Mats.IndexOfByPredicate([&](const FStaticMaterial& F) { return F.MaterialSlotName == Used[I]; })); Info.bEnableCollision = L == 0 && bCollide; M->GetSectionInfoMap().Set(L, I, Info); }
	}
	FMeshNaniteSettings N = M->GetNaniteSettings(); N.bEnabled = false; M->SetNaniteSettings(N); M->CreateBodySetup(); auto* Body = M->GetBodySetup(); Body->CollisionTraceFlag = bCollide ? CTF_UseComplexAsSimple : CTF_UseDefault; Body->bDoubleSidedGeometry = true; Body->InvalidatePhysicsData();
	M->Build(true); if (bCollide) Body->CreatePhysicsMeshes(); M->MarkPackageDirty(); FSavePackageArgs A; A.TopLevelFlags = RF_Public | RF_Standalone; A.SaveFlags = SAVE_NoError; const FString Out = FPackageName::LongPackageNameToFilename(Package, FPackageName::GetAssetPackageExtension()); if (!UPackage::SavePackage(P, M, *Out, A)) return 0; const int32 Made = M->GetRenderData() ? M->GetNumTriangles(0) : 0;
	// saved: nothing here needs it any more, so the next clean-up may free it
	M->ClearFlags(RF_Standalone | RF_Public); if (Body) Body->ClearFlags(RF_Standalone); P->ClearFlags(RF_Standalone); P->SetDirtyFlag(false); static int32 Count = 0; if (++Count % 20 == 0) Clean(); return Made;
#else
	return 0;
#endif
}

void UBakuMaker::Clean() { FlushRenderingCommands(); CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true); FlushRenderingCommands(); FMemory::Trim(); }

FString UBakuMaker::Look(UStaticMesh* Mesh)
{
	FString O; if (!Mesh || !Mesh->GetRenderData()) return TEXT("none");
	for (int32 L = 0; L < Mesh->GetNumLODs(); L++)
	{
		const auto& R = Mesh->GetRenderData()->LODResources[L]; const auto I = R.IndexBuffer.GetArrayView(); double Hash = 0, Area = 0, Same = 0; FVector4d Col(0, 0, 0, 0); FVector2d Uv(0, 0); for (int32 T = 0; T + 2 < I.Num(); T += 3) { const FVector3f A = R.VertexBuffers.PositionVertexBuffer.VertexPosition(I[T]), B = R.VertexBuffers.PositionVertexBuffer.VertexPosition(I[T + 1]), C = R.VertexBuffers.PositionVertexBuffer.VertexPosition(I[T + 2]), X = FVector3f::CrossProduct(C - A, B - A); const float S = X.Size() / 2; Area += S; Hash += S * (A.X + A.Y * 2 + A.Z * 3) / 1e6; Same += S * FMath::Sign(FVector3f::DotProduct(X, FVector3f(R.VertexBuffers.StaticMeshVertexBuffer.VertexTangentZ(I[T])))); if (R.VertexBuffers.ColorVertexBuffer.GetNumVertices()) { const FColor Q = R.VertexBuffers.ColorVertexBuffer.VertexColor(I[T]); Col += FVector4d(Q.R, Q.G, Q.B, Q.A) * S; } Uv += FVector2d(R.VertexBuffers.StaticMeshVertexBuffer.GetVertexUV(I[T], 0)) * S; }
		O += FString::Printf(TEXT("LOD%d: %d triangles, %d points, %d sections, area %.0f m2, facing %.3f, colour %.1f %.1f %.1f %.1f, uv %.3f %.3f, screen %.2f; "), L, I.Num() / 3, R.GetNumVertices(), R.Sections.Num(), Area / 1e4, Same / Area, Col.X / Area, Col.Y / Area, Col.Z / Area, Col.W / Area, Uv.X / Area, Uv.Y / Area, Mesh->GetRenderData()->ScreenSize[L].Default);
	}
	return O + Mesh->GetBoundingBox().ToString();
}
