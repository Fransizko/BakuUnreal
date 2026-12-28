#include "BakuCity.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Baku
{
	static TSharedPtr<FJsonObject> Load(const TCHAR* Name)
	{
		FString S; TSharedPtr<FJsonObject> O; const FString F = FPaths::ProjectContentDir() / TEXT("BakuData") / Name;
		if (!FFileHelper::LoadFileToString(S, *F) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), O) || !O) { UE_LOG(LogTemp, Error, TEXT("BAKU data missing: %s"), *F); return MakeShared<FJsonObject>(); }
		return O;
	}
	static FIntPoint Key(const FVector& W, float Cell) { return FIntPoint(FMath::FloorToInt32(W.X / Cell), FMath::FloorToInt32(W.Y / Cell)); }

	static void Fill(FCity& C)
	{
		const double T0 = FPlatformTime::Seconds(); TArray<uint8> Raw; const FString File = FPaths::ProjectContentDir() / TEXT("BakuData/world.bin"); if (!FFileHelper::LoadFileToArray(Raw, *File)) { UE_LOG(LogTemp, Error, TEXT("BAKU data missing: %s"), *File); return; }
		const uint8* P = Raw.GetData(); auto I = [&P]() { const int32 V = *(const int32*)P; P += 4; return V; }; auto Fl = [&P]() { const float V = *(const float*)P; P += 4; return V; }; auto Str = [&]() { const int32 N = I(); FString S(FUTF8ToTCHAR((const ANSICHAR*)P, N)); S.LeftInline(FUTF8ToTCHAR((const ANSICHAR*)P, N).Length()); P += (N + 3) / 4 * 4; return S; }; auto Pt = [&]() { const float X = Fl(), Y = Fl(), Z = Fl(); return ToWorld(X, Y, Z); };
		if (I() != 0x554b4157 || I() != 3) { UE_LOG(LogTemp, Error, TEXT("BAKU world.bin has another format")); return; } TArray<FString> Words; for (int32 N = I(); N > 0; N--) Words.Add(Str()); for (int32 N = I(); N > 0; N--) C.Kinds.Add(Str()); for (int32 N = I(); N > 0; N--) C.Regions.Add(Str());
		C.Nodes.SetNumUninitialized(I()); for (auto& V : C.Nodes) V = Pt(); C.Out.SetNum(C.Nodes.Num());
		{ const int32 N = I(); const int32* A = (const int32*)P; const float* B = (const float*)(P + N * 24); P += N * 32; C.Edges.Reserve(N); for (int32 K = 0; K < N; K++, A += 6, B += 2) { FStreet E; E.A = A[0]; E.B = A[1]; E.One = A[2] == 1; E.Lanes = A[3]; E.Direction = A[4]; E.Name = Words[A[5]]; E.W = B[0]; E.Speed = B[1]; C.Edges.Add(E); C.Out[E.A].Add(K); const FVector QA = C.Nodes[E.A], QB = C.Nodes[E.B]; const int32 M = FMath::Max(1, FMath::CeilToInt32(FVector::Dist2D(QA, QB) / 4000)); FIntPoint Was(MAX_int32, 0); for (int32 J = 0; J <= M; J++) { const FIntPoint G = Key(FMath::Lerp(QA, QB, double(J) / M), 6000); if (G != Was) { C.EdgeGrid.FindOrAdd(G).AddUnique(K); Was = G; } } } }
		{ const int32 N = I(); const int32* A = (const int32*)P; const float* B = (const float*)(P + N * 12); P += N * 32; for (int32 K = 0; K < N; K++, A += 3, B += 5) { FSignal S; S.Edge = A[0]; S.Group = A[1]; S.Phase = A[2]; S.Back = B[0]; S.At = ToWorld(B[1], B[2], B[3]); S.Heading = B[4]; C.SignalsOf.FindOrAdd(S.Edge).Add(C.Signals.Add(S)); } }
		for (int32 N = I(); N > 0; N--) { const float X = Fl(), Z = Fl(), Yaw = Fl(); const FVector W = ToWorld(X, 0, Z); C.Lots.Add(FVector(W.X, W.Y, Yaw)); } for (int32 N = I(); N > 0; N--) C.Lanterns.Add(Pt()); for (int32 N = I(); N > 0; N--) { const FVector V = Pt(); C.Jets.Add(FVector4(V, Fl())); } for (int32 N = I(); N > 0; N--) { const int32 S = I(); C.Places.Add({ Words[S], Pt() }); }
		C.Paths.SetNumUninitialized(I()); for (int32 K = 0; K < C.Paths.Num(); K++) { C.Paths[K] = Pt(); C.PathGrid.FindOrAdd(Key(C.Paths[K], 4000)).Add(K); } C.Links.SetNum(C.Paths.Num()); for (int32 N = I(); N > 0; N--) { const int32 A = I(), B = I(); C.Links[A].Add(B); C.Links[B].Add(A); }
		const int32 Lamp = C.Kinds.IndexOfByKey(TEXT("lamp")); C.Blocks.SetNum(I()); for (int32 K = 0; K < C.Blocks.Num(); K++)
		{
			FBlock& B = C.Blocks[K]; B.Key.X = I(); B.Key.Y = I(); I(); C.BlockAt.Add(B.Key, K); for (int32 N = I(); N > 0; N--) B.Far.Add(I()); for (auto* L : { &B.Tiles, &B.Fine }) for (int32 N = I(); N > 0; N--) { const int32 X = I(), Y = I(), Z = I(); L->Add(FIntVector(X, Y, Z)); }
			for (int32 N = I(); N > 0; N--) { FThing& T = B.Things.AddDefaulted_GetRef(); T.Kind = I(); const int32 M = I(); T.At.Reserve(M); T.SizeYaw.Reserve(M); for (int32 J = 0; J < M; J++) { const float X = Fl(), Y = Fl(), Z = Fl(), S = Fl(), Yaw = Fl(); T.At.Add(FVector3f(X, Y, Z)); T.SizeYaw.Add(FVector2f(S, Yaw)); if (T.Kind == Lamp)
                {
                    const FVector Base=ToWorld(X,Y,Z);
                    const FRotator Facing(0,FMath::RadiansToDegrees(Yaw),0);
                    if (CoreLamp(Base))
                        for(double Side : {-105.,105.}) B.Posts.Add(Base+Facing.RotateVector(FVector(Side,0,684))*S);
                    else B.Posts.Add(Base+Facing.RotateVector(FVector(0,150,750))*S);
                } } }
		}
		auto In = [&C](const FVector& W) -> FBlock* { const int32* K = C.BlockAt.Find(BlockOf(W)); return K ? &C.Blocks[*K] : nullptr; }; for (int32 K = 0; K < C.Edges.Num(); K++) if (auto* B = In((C.Nodes[C.Edges[K].A] + C.Nodes[C.Edges[K].B]) / 2)) B->Streets.Add(K); for (int32 K = 0; K < C.Lots.Num(); K++) if (auto* B = In(C.Lots[K])) B->Lots.Add(K); for (int32 K = 0; K < C.Signals.Num(); K++) if (auto* B = In(C.Signals[K].At)) B->Signals.Add(K); for (const FVector& V : C.Lanterns) if (auto* B = In(V)) B->Posts.Add(V);
		const TArray<TSharedPtr<FJsonValue>>* Q; auto CarFile = Load(TEXT("cars.json")); if (CarFile->TryGetArrayField(TEXT("cars"), Q)) for (auto& V : *Q) { auto O = V->AsObject(); FCarModel M; M.Id = O->GetStringField(TEXT("id")); M.Name = O->GetStringField(TEXT("name")); M.Length = O->GetNumberField(TEXT("length")); M.Width = O->GetNumberField(TEXT("width")); M.Height = O->GetNumberField(TEXT("height")); M.AxleF = O->GetNumberField(TEXT("axleF")); M.AxleR = O->GetNumberField(TEXT("axleR")); M.Radius = O->GetNumberField(TEXT("radius")); M.Track = O->GetNumberField(TEXT("track")); M.Weight = O->GetNumberField(TEXT("weight")); M.Colors = O->GetStringField(TEXT("colors"))[0]; M.Fine = O->GetBoolField(TEXT("fine")); O->TryGetNumberField(TEXT("power"), M.Power); O->TryGetNumberField(TEXT("mass"), M.Mass); O->TryGetBoolField(TEXT("room"), M.Room); O->TryGetStringField(TEXT("kind"), M.Kind); C.Cars.Add(M); }
		FString S; TArray<TSharedPtr<FJsonValue>> F; if (FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/fronts.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), F)) for (auto& V : F) { auto O = V->AsObject(); FFront R; R.Id = O->GetStringField(TEXT("id")); R.Text = O->GetStringField(TEXT("t")); R.Kind = O->GetStringField(TEXT("kind")); O->TryGetStringField(TEXT("brand"), R.Brand); const double Y = O->GetNumberField(TEXT("y")); R.At = ToWorld(O->GetNumberField(TEXT("x")), Y, O->GetNumberField(TEXT("z"))); R.Normal = FVector(-O->GetNumberField(TEXT("nx")), O->GetNumberField(TEXT("nz")), 0); auto D = O->GetArrayField(TEXT("door")); R.Door = ToWorld(D[0]->AsNumber(), Y, D[1]->AsNumber()); R.Width = O->GetNumberField(TEXT("W")); R.Cat = O->GetIntegerField(TEXT("cat")); R.Color = FLinearColor(FColor::FromHex(O->GetStringField(TEXT("bg")))); C.FrontGrid.FindOrAdd(Key(R.Door, 2000)).Add(C.Fronts.Add(R)); }
		// doors of flats, houses, schools, clinics, offices and mosques (doors.js): six numbers each, kept small because there are hundreds of thousands
		{ TArray<uint8> Bin; if (FFileHelper::LoadFileToArray(Bin, *(FPaths::ProjectContentDir() / TEXT("BakuData/homes.bin")))) { const float* V = reinterpret_cast<const float*>(Bin.GetData()); const int32 N = Bin.Num() / 24; C.Homes.Reserve(N); for (int32 K = 0; K < N; K++, V += 6) { const FVector D = ToWorld(V[0], V[1], V[2]); C.HomeGrid.FindOrAdd(Key(D, 4000)).Add(C.Homes.Add({ FVector3f(D), FVector2f(-V[3], V[4]), uint8(V[5]) })); } UE_LOG(LogTemp, Display, TEXT("BAKU doors %d"), N); } }
		{ static const TPair<const TCHAR*, FVector> More[] = { { TEXT("bravo"), FVector(-46, 0, -2412) }, { TEXT("starbucks"), FVector(-250, 0, 500) } }; static const TCHAR* Names[] = { TEXT("Bravo, Bayıl"), TEXT("Starbucks, mərkəz") }; for (int32 K = 0; K < 2; K++) { const FFront* B = nullptr; double BD = 1e18; const FVector At = ToWorld(More[K].Value); for (const auto& R : C.Fronts) if (R.Brand == More[K].Key) { const double D = FVector::DistSquared2D(R.At, At); if (D < BD) { BD = D; B = &R; } } if (B) C.Places.Insert({ Names[K], B->Door }, 0); } C.Places.Insert({ TEXT("Əbədi Məşəl"), ToWorld(-838, 0, -1157) }, 0); C.Places.Insert({ TEXT("Nizami heykəli"), ToWorld(-366, 0, 398) }, 0); C.Places.Insert({ TEXT("Funikulyor"), ToWorld(-544, 0, -638) }, 0); C.Places.Insert({ TEXT("Mirvari kafe"), ToWorld(239, 0, 186) }, 0); }
		{ static const TPair<const TCHAR*, FVector> Far[] = { { TEXT("Sea Breeze"), FVector(12400, 0, 25050) }, { TEXT("Sea Breeze: marina"), FVector(9080, 0, 24345) }, { TEXT("Sea Breeze: Nikki Beach"), FVector(9975, 0, 24880) }, { TEXT("Sea Breeze: Luna Park"), FVector(8390, 0, 23480) }, { TEXT("Nardaran"), FVector(13236, 0, 22457) }, { TEXT("Bilgəh"), FVector(16630, 0, 22292) }, { TEXT("Buzovna"), FVector(22342, 0, 17363) }, { TEXT("Mərdəkan"), FVector(26136, 0, 13953) }, { TEXT("Şüvəlan"), FVector(29217, 0, 13418) }, { TEXT("Maştağa"), FVector(13785, 0, 18942) }, { TEXT("Xırdalan"), FVector(-7976, 0, 9688) }, { TEXT("Pirallahı"), FVector(41941, 0, 10355) }, { TEXT("Novxanı"), FVector(-4847, 0, 18525) }, { TEXT("Pirşağı"), FVector(4058, 0, 21422) }, { TEXT("Lökbatan"), FVector(-9217, 0, -4526) }, { TEXT("Atəşgah"), FVector(14330, 0, 5500) }, { TEXT("Heydər Məscidi"), FVector(-1294, 0, 7017) }, { TEXT("Hava limanı"), FVector(17980, 0, 10950) }, { TEXT("Hövsan"), FVector(20600, 0, 800) }, { TEXT("Günəşli"), FVector(14040, 0, 1000) }, { TEXT("Əhmədli"), FVector(9800, 0, 2220) }, { TEXT("Bakıxanov"), FVector(10700, 0, 6300) }, { TEXT("Koroğlu"), FVector(6660, 0, 6000) }, { TEXT("Olimpiya Stadionu"), FVector(6600, 0, 6985) }, { TEXT("Xətai"), FVector(2757, 0, 1945) }, { TEXT("Binəqədi"), FVector(-1400, 0, 10440) }, { TEXT("20 Yanvar"), FVector(-2672, 0, 4278) }, { TEXT("Gənclik"), FVector(1040, 0, 3790) }, { TEXT("Kiçik Venesiya"), FVector(-372, 0, -430) }, { TEXT("Heydər Əliyev Mərkəzi"), FVector(2330, 0, 3235) } }; for (const auto& Pl : Far) C.Places.Insert({ Pl.Key, ToWorld(Pl.Value) }, 0); }
		UE_LOG(LogTemp, Display, TEXT("BAKU city data: %d blocks, %d junctions, %d streets, %d signals, %d pavement points, %d cars, %d shops, %.2f s"), C.Blocks.Num(), C.Nodes.Num(), C.Edges.Num(), C.Signals.Num(), C.Paths.Num(), C.Cars.Num(), C.Fronts.Num(), FPlatformTime::Seconds() - T0);
	}
	const FCity& City() { static FCity C; static bool bReady = false; if (!bReady) { bReady = true; Fill(C); } return C; }

	int32 FCity::PathNear(const FVector& W, float Min, float Max) const
	{
		for (int32 T = 0; T < 12; T++) { const float A = FMath::FRand() * UE_TWO_PI, R = FMath::FRandRange(Min, Max); const TArray<int32>* L = PathGrid.Find(Key(W + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0), 4000)); if (!L) continue; const int32 I = (*L)[FMath::RandHelper(L->Num())]; const float D = FVector::Dist2D(Paths[I], W); if (D > Min && D < Max && Links[I].Num()) return I; }
		return -1;
	}
	const FStreet* FCity::StreetAt(const FVector& W, float Reach) const
	{
		const FStreet* Best = nullptr; float BD = Reach; const TArray<int32>* L = EdgeGrid.Find(Key(W, 6000)); if (!L) return nullptr;
		for (int32 I : *L) { const FStreet& E = Edges[I]; if (E.Name.IsEmpty()) continue; const float D = FMath::PointDistToSegment(FVector(W.X, W.Y, 0), FVector(Nodes[E.A].X, Nodes[E.A].Y, 0), FVector(Nodes[E.B].X, Nodes[E.B].Y, 0)); if (D < BD) { BD = D; Best = &E; } }
		return Best;
	}
	const FFront* FCity::ShopNear(const FVector& W, float Reach) const { const FFront* B = nullptr; double BD = Reach * Reach; const FIntPoint K = Key(W, 2000); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* L = FrontGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *L) { const double D = FVector::DistSquared(Fronts[I].Door, W); if (D < BD) { BD = D; B = &Fronts[I]; } } return B; }
	const FFront* FCity::FrontNear(const FVector& W, float Reach, bool bShops) const
	{
		const FFront* Shop = ShopNear(W, Reach); if (bShops) return Shop; double BD = Shop ? FVector::DistSquared(Shop->Door, W) : Reach * Reach; int32 B = -1; const FIntPoint K = Key(W, 4000); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* L = HomeGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *L) { const double D = FVector::DistSquared(FVector(Homes[I].Door), W); if (D < BD) { BD = D; B = I; } }
		return B < 0 ? Shop : HomeFront(B);
	}
	const FFront* FCity::HomeFront(int32 I) const
	{
		static TMap<int32, TUniquePtr<FFront>> Made; auto& P = Made.FindOrAdd(I); if (!P) { static const TCHAR* Say[] = { TEXT("Otel"), TEXT("Mənzil"), TEXT("Həyət evi"), TEXT("Məktəb"), TEXT("Klinika"), TEXT("Ofis"), TEXT("Məscid") }; const auto& H = Homes[I]; P = MakeUnique<FFront>(); P->Cat = H.Cat; P->Id = FString::Printf(TEXT("h%d"), I); P->Text = Say[FMath::Clamp(int32(H.Cat) - 13, 0, 6)]; P->Kind = FString::Printf(TEXT("home%d"), P->Cat); P->At = P->Door = FVector(H.Door); P->Normal = FVector(H.Normal.X, H.Normal.Y, 0); P->Width = 1.5f; P->Color = FLinearColor(.12f, .25f, .4f); P->bHome = true; } return P.Get();
	}

	FLinearColor PaintFor(TCHAR Set, FRandomStream& R)
	{
		static const TMap<TCHAR, TArray<uint32>> Sets = { { 'c', { 0xdcdcda, 0xdcdcda, 0xdcdcda, 0x0c0c0e, 0x0c0c0e, 0xa9adb2, 0x55585c, 0x1c2c4c, 0x7a1518, 0xc8bfa8 } }, { 'l', { 0xd8d6cc, 0xd8d6cc, 0xd8c79c, 0x5a1418, 0x24402c, 0x2a4a78, 0x7c8288 } }, { 'd', { 0x0b0b0d, 0x0b0b0d, 0xa4a7aa, 0xdcdcda, 0x151f38, 0x3c4044 } }, { 'e', { 0xdcdcda, 0x8f959b, 0x0d0e10, 0x2f5a63, 0x20304e } }, { 't', { 0x3a1650, 0x3a1650, 0xa01820 } }, { 'v', { 0xdadad8, 0xdadad8, 0xa9adb2 } }, { 'b', { 0xa3141f, 0xa3141f, 0x5a2a7a } }, { 'r', { 0xb01010 } }, { 'w', { 0xe6e6e4 } }, { 'g', { 0x3c4a2c, 0x5a6470, 0xb06a1c } } };
		const TArray<uint32>* S = Sets.Find(Set); const uint32 H = S ? (*S)[R.RandHelper(S->Num())] : 0xa9adb2; return FLinearColor(FColor(H >> 16 & 255, H >> 8 & 255, H & 255));
	}
	int32 SignalState(const FSignal& S, double Time) { const float T = FMath::Fmod(Time + S.Group * 7.3 + (S.Phase == 1 ? 20 : 0), 40.0); return T < 15 ? 0 : T < 18 ? 1 : 2; }
}
