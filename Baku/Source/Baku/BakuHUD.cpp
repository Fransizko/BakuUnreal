#include "BakuHUD.h"
#include "BakuBuses.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuController.h"
#include "BakuGuide.h"
#include "BakuMetro.h"
#include "BakuWalker.h"
#include "CanvasItem.h"
#include "Camera/CameraActor.h"
#include "Engine/Canvas.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformFileManager.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "TextureResource.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"

// the map picture covers the whole city: game metres of its corners
static FBox2D Area(FVector2D(-12240, -5760), FVector2D(22560, 14160));
// 0xRRGGBB, ekranda göründüyü kimi
static FLinearColor Hue(uint32 H, float A = 1) { FLinearColor C(FColor((H >> 16) & 255, (H >> 8) & 255, H & 255)); C.A = A; return C; }
static const uint32 Night0 = 0x10161F, Blue = 0x2F8FFF, Soft = 0x9FB2C8, Amber = 0xFFC247;
static FVector2D OnMap(const FVector& W) { const FVector G = Baku::ToGame(W); return FVector2D((G.X - Area.Min.X) / (Area.Max.X - Area.Min.X), 1 - (G.Z - Area.Min.Y) / (Area.Max.Y - Area.Min.Y)); }
FVector2D ABakuHUD::FView2::At(const FVector& W) const { const double X = -(W.X - Eye.X) / 100 * Scale, Y = -(W.Y - Eye.Y) / 100 * Scale, C = FMath::Cos(Turn), S = FMath::Sin(Turn); return Mid + FVector2D(X * C - Y * S, X * S + Y * C); }
void ABakuHUD::BeginPlay()
{
	Super::BeginPlay(); { FString S; TSharedPtr<FJsonObject> J; if (FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/extent.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) && J) Area = FBox2D(FVector2D(J->GetNumberField(TEXT("x0")), J->GetNumberField(TEXT("z0"))), FVector2D(J->GetNumberField(TEXT("x1")), J->GetNumberField(TEXT("z1")))); } Ground = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Textures/T_mapUi.T_mapUi")); if (!Ground) Ground = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Textures/T_mapFull.T_mapFull")); for (const TCHAR* N : { TEXT("ui_dial"), TEXT("ui_ring"), TEXT("ui_panel"), TEXT("ui_dot"), TEXT("ui_ringdot"), TEXT("ui_me"), TEXT("ui_pin"), TEXT("ui_limit"), TEXT("ui_glow"), TEXT("ui_line") }) { UTexture2D* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Textures/UI/%s.%s"), N, N)); if (!T) UE_LOG(LogTemp, Error, TEXT("BAKU no picture %s"), N); Art.Add(T ? T : UTexture2D::CreateTransient(4, 4)); }
	Prints.Reset(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*(FPaths::ProjectContentDir() / TEXT("BakuData/prints.bin")))); if (Prints) { int32 Head[5] = {}; Prints->Read((uint8*)Head, sizeof(Head)); if (Head[0] == 0x50524e54) { PX0 = Head[1]; PZ0 = Head[2]; PNX = Head[3]; PNZ = Head[4]; PrintAt.SetNumUninitialized(PNX * PNZ + 1); Prints->Read((uint8*)PrintAt.GetData(), PrintAt.Num() * 4); } else Prints.Reset(); }
	Small = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this, UCanvasRenderTarget2D::StaticClass(), 640, 640); Small->ClearColor = Hue(0x21282F); Small->OnCanvasRenderTargetUpdate.AddDynamic(this, &ABakuHUD::PaintSmall);
	const auto& C = Baku::City(); for (int32 I = 0; I < C.Edges.Num(); I++) if (C.Edges[I].W >= 10.5f && (C.Edges[I].One || C.Edges[I].A < C.Edges[I].B)) Big.Add(I);
}
float ABakuHUD::Text(UCanvas* C, const FString& T, FVector2D At, int32 Px, const FLinearColor& K, bool bCentre, bool bBold) { FCanvasTextItem I(At, FText::FromString(T), ABakuGuide::Letters(bBold, FMath::Max(6, FMath::RoundToInt(Px * .75f))), K); I.EnableShadow(FLinearColor(0, 0, 0, .85f), FVector2D(1.5, 1.5)); I.bCentreX = bCentre; C->DrawItem(I); return I.DrawnSize.X; }
void ABakuHUD::Say(const FString& T, float X, float Y, int32 Size, const FLinearColor& C, bool bCentre, bool bBold) { const float K = Canvas->ClipY / 1080; Text(Canvas, T, FVector2D(X * K, Y * K), FMath::RoundToInt(Size * K), C, bCentre, bBold); }
void ABakuHUD::Arrow(UCanvas* C, FVector2D M, float A, float S, const FLinearColor& K) { const FVector2D F(FMath::Sin(A), -FMath::Cos(A)), Q(-F.Y, F.X); auto Tri = [&](float Z, const FLinearColor& L) { const FVector2D P[4] = { M + F * 1.25 * Z, M - F * .85 * Z + Q * .85 * Z, M - F * .4 * Z, M - F * .85 * Z - Q * .85 * Z }; for (int32 I = 0; I < 2; I++) { FCanvasTriangleItem T(P[0], P[I ? 2 : 1], P[I ? 3 : 2], GWhiteTexture); T.SetColor(L); C->DrawItem(T); } }; if (K.R + K.G + K.B < 2.99f) Tri(S * 1.35f, FLinearColor(0, 0, 0)); Tri(S, K); }
static void Line(TArray<FCanvasUVTri>& L, FVector2D A, FVector2D B, float W, const FLinearColor& C)
{
	W = W * 1.14f + .5f;
	FVector2D D = B - A; const double N = D.Size(); if (N < .01) return; D /= N; const FVector2D Q(-D.Y * W / 2, D.X * W / 2), E = D * W * .32; A -= E; B += E; const FVector2D P[4] = { A + Q, B + Q, B - Q, A - Q }; for (int32 I = 0; I < 2; I++) { FCanvasUVTri T; T.V0_Pos = P[0]; T.V1_Pos = P[I ? 2 : 1]; T.V2_Pos = P[I ? 3 : 2]; T.V0_Color = T.V1_Color = T.V2_Color = C; T.V0_UV = FVector2D(.5, 0); T.V1_UV = FVector2D(.5, I ? 1 : 0); T.V2_UV = FVector2D(.5, 1); L.Add(T); }
}
void ABakuHUD::Flush(UCanvas* C, TArray<FCanvasUVTri>& L) { if (!L.Num()) return; FCanvasTriangleItem T(L, Art[ALine]->GetResource()); T.BlendMode = SE_BLEND_Translucent; C->DrawItem(T); L.Reset(); }
void ABakuHUD::Put(UCanvas* C, int32 I, FVector2D Mid, FVector2D Size, const FLinearColor& K, float Deg) { FCanvasTileItem T(Mid - Size / 2, Art[I]->GetResource(), Size, K); T.BlendMode = SE_BLEND_Translucent; T.Rotation = FRotator(0, Deg, 0); T.PivotPoint = FVector2D(.5, .5); C->DrawItem(T); }
// yumru künclü lövhə: şəklin küncləri dartılmır
void ABakuHUD::Plate(UCanvas* C, float X, float Y, float W, float H, float R, const FLinearColor& K)
{
	R = FMath::Min3(R, W / 2, H / 2); const float P[4] = { 0, R, W - R, W }, Q[4] = { 0, R, H - R, H }, U[4] = { 0, .3f, .7f, 1 }; for (int32 I = 0; I < 3; I++) for (int32 N = 0; N < 3; N++) { if (P[I + 1] - P[I] < .01f || Q[N + 1] - Q[N] < .01f) continue; FCanvasTileItem T(FVector2D(X + P[I], Y + Q[N]), Art[APanel]->GetResource(), FVector2D(P[I + 1] - P[I], Q[N + 1] - Q[N]), FVector2D(U[I], U[N]), FVector2D(U[I + 1], U[N + 1]), K); T.BlendMode = SE_BLEND_Translucent; C->DrawItem(T); }
}
// xəritənin altı: quru, yaşıllıq və su
void ABakuHUD::Backdrop(UCanvas* C, const FView2& V, float W, float H)
{
	if (!Ground) return; const FVector2D U = OnMap(V.Eye); const float R = FMath::Sqrt(W * W + H * H) * 1.2f / V.Scale; const FVector2D Q(R / (Area.Max.X - Area.Min.X), R / (Area.Max.Y - Area.Min.Y)), S(R * V.Scale, R * V.Scale), A = U - Q / 2, F0(FMath::Clamp(-A.X / Q.X, 0., 1.), FMath::Clamp(-A.Y / Q.Y, 0., 1.)), F1(FMath::Clamp((1 - A.X) / Q.X, 0., 1.), FMath::Clamp((1 - A.Y) / Q.Y, 0., 1.)); if (F1.X <= F0.X || F1.Y <= F0.Y) return;
	FCanvasTileItem T(V.Mid - S / 2 + F0 * S, Ground->GetResource(), (F1 - F0) * S, A + F0 * Q, A + F1 * Q, FLinearColor::White); T.BlendMode = SE_BLEND_Opaque; T.Rotation = FRotator(0, FMath::RadiansToDegrees(V.Turn), 0); T.PivotPoint = (FVector2D(.5, .5) - F0) / (F1 - F0); C->DrawItem(T);
}
void ABakuHUD::Houses(UCanvas* C, const FView2& V, float W, float H)
{
	if (!Prints || !PrintAt.Num()) return; const FVector G = Baku::ToGame(V.Eye); const double R = FMath::Sqrt(double(W) * W + H * H) / 2 / V.Scale + FVector2D::Distance(V.Mid, FVector2D(W / 2, H / 2)) / V.Scale, Co = FMath::Cos(V.Turn), Si = FMath::Sin(V.Turn); if (PrintCells.Num() > 260) PrintCells.Reset();
	TArray<FCanvasUVTri> L; const FLinearColor K = Hue(0x3B4759); for (int32 I = FMath::FloorToInt32((G.X - R) / 240) - 1; I <= FMath::FloorToInt32((G.X + R) / 240) + 1; I++) for (int32 N = FMath::FloorToInt32((G.Z - R) / 240) - 1; N <= FMath::FloorToInt32((G.Z + R) / 240) + 1; N++)
	{
		const int32 X = I - PX0, Z = N - PZ0; if (X < 0 || Z < 0 || X >= PNX || Z >= PNZ) continue; const int32 Key = Z * PNX + X, Num = PrintAt[Key + 1] - PrintAt[Key]; if (Num <= 0) continue; TArray<int16>* D = PrintCells.Find(Key); if (!D) { D = &PrintCells.Add(Key); D->SetNumUninitialized(Num * 6); Prints->Seek(20 + PrintAt.Num() * 4ll + PrintAt[Key] * 12ll); if (!Prints->Read((uint8*)D->GetData(), Num * 12ll)) D->Reset(); }
		const double OX = I * 240. - G.X, OZ = N * 240. - G.Z; for (int32 T = 0; T + 5 < D->Num(); T += 6) { FVector2D P[3]; bool bOut[4] = { true, true, true, true }; for (int32 Q = 0; Q < 3; Q++) { const double A = (OX + (*D)[T + Q * 2] * .1) * V.Scale, B = -(OZ + (*D)[T + Q * 2 + 1] * .1) * V.Scale; P[Q] = V.Mid + FVector2D(A * Co - B * Si, A * Si + B * Co); bOut[0] &= P[Q].X < 0; bOut[1] &= P[Q].X > W; bOut[2] &= P[Q].Y < 0; bOut[3] &= P[Q].Y > H; } if (bOut[0] || bOut[1] || bOut[2] || bOut[3]) continue; FCanvasUVTri F; F.V0_Pos = P[0]; F.V1_Pos = P[1]; F.V2_Pos = P[2]; F.V0_Color = F.V1_Color = F.V2_Color = K; F.V0_UV = F.V1_UV = F.V2_UV = FVector2D(.5, .5); L.Add(F); }
	}
	if (L.Num()) { FCanvasTriangleItem T(L, GWhiteTexture); T.BlendMode = SE_BLEND_Opaque; C->DrawItem(T); }
}
void ABakuHUD::Limits(const FVector& At) { const float T = GetWorld()->GetRealTimeSeconds(); if (T < LimitNext && T > LimitNext - 2) return; LimitNext = T + .4f; const auto* S = Baku::City().StreetAt(At, 1400); Limit = S ? FMath::RoundToInt(S->Speed) : 0; }
bool ABakuHUD::Claim(const FVector2D& Mid, const FVector2D& Half)
{
	const FBox2D B(Mid - Half, Mid + Half); if (B.Min.X < 6 || B.Min.Y < 6 || B.Max.X > Room.X - 6 || B.Max.Y > Room.Y - 6 || Taken.ContainsByPredicate([&](const FBox2D& U) { return U.Intersect(B); })) return false; Taken.Add(B); return true;
}
void ABakuHUD::Streets(UCanvas* C, const FView2& V, float W, float H, float Metres, bool bNames)
{
	const auto& G = Baku::City(); auto* Guide = ABakuGuide::Get(this); TArray<int32> L; TSet<int32> Seen; const double R = FMath::Sqrt(double(W) * W + H * H) / 2 / V.Scale * 100;
	if (Metres > 5200) L = Big; else { const FIntPoint A(FMath::FloorToInt32((V.Eye.X - R) / 6000), FMath::FloorToInt32((V.Eye.Y - R) / 6000)), B(FMath::FloorToInt32((V.Eye.X + R) / 6000), FMath::FloorToInt32((V.Eye.Y + R) / 6000)); for (int32 X = A.X; X <= B.X; X++) for (int32 Y = A.Y; Y <= B.Y; Y++) if (const auto* Q = G.EdgeGrid.Find(FIntPoint(X, Y))) for (int32 I : *Q) { const auto& E = G.Edges[I]; if ((E.One || E.A < E.B) && (Metres < 2600 || E.W >= 6)) { bool b; Seen.Add(I, &b); if (!b) L.Add(I); } } }
	TArray<TPair<FVector2D, FVector2D>> Trail; TArray<FCanvasUVTri> Dark, Light, Main; struct FName2 { FString N; FVector2D P; float S; }; TArray<FName2> Names; const float Thin = Metres > 9000 ? .55f : 1;
	for (int32 I : L)
	{
		const auto& E = G.Edges[I]; const FVector2D A = V.At(G.Nodes[E.A]), B = V.At(G.Nodes[E.B]); if (FMath::Max(A.X, B.X) < -20 || FMath::Max(A.Y, B.Y) < -20 || FMath::Min(A.X, B.X) > W + 20 || FMath::Min(A.Y, B.Y) > H + 20) continue; const bool bMain = E.W >= 10.5f; const float T = FMath::Max((bMain ? 3.2f : 1.7f) * Thin, E.W * V.Scale); Line(Dark, A, B, T + FMath::Clamp(T * .3f, 1.6f, 4.f), Hue(0x151B24)); Line(bMain ? Main : Light, A, B, T, bMain ? Hue(0xE9B654) : E.W >= 7 ? Hue(0x94A3B8) : Hue(0x6E7D92));
		if (bNames && !E.Name.IsEmpty()) { const FVector2D M = (A + B) / 2; if (M.X > 40 && M.Y > 20 && M.X < W - 40 && M.Y < H - 20) Names.Add({ E.Name, M, (float)(B - A).Size() + E.W * 6 }); }
	}
	Flush(C, Dark); Flush(C, Light); Flush(C, Main);
	if (Guide && Guide->Route.Num() > 1) { TArray<FCanvasUVTri> Way, Way2; const APawn* P = GetOwningPawn(); Trail.Reset(); FVector Last = P ? P->GetActorLocation() : Guide->Route[0]; for (const FVector& Q : Guide->Route) { const FVector2D A = V.At(Last), B = V.At(Q); if (!(FMath::Max(A.X, B.X) < 0 || FMath::Max(A.Y, B.Y) < 0 || FMath::Min(A.X, B.X) > W || FMath::Min(A.Y, B.Y) > H)) { Line(Way, A, B, FMath::Max(8.f, 9.5f * V.Scale), Hue(0xEAF3FF)); Line(Way2, A, B, FMath::Max(5.f, 6.6f * V.Scale), Hue(Blue)); if (bNames) Trail.Add({ A, B }); } Last = Q; } Flush(C, Way); Flush(C, Way2); }
	const int32 Px = FMath::RoundToInt(H / 46); if (Guide) for (const auto& S : Guide->Stations) { const FVector2D P = V.At(S.At); if (P.X < 0 || P.Y < 0 || P.X > W || P.Y > H) continue; const float Z = FMath::Clamp(H / 50, 9.f, 17.f) * (Metres > 20000 ? .55f : Metres > 9000 ? .75f : 1.f); Put(C, ADot, P, FVector2D(Z * 2.5, Z * 2.5), FLinearColor::White); Put(C, ADot, P, FVector2D(Z * 2.1, Z * 2.1), Guide->Lines[S.Line].Color); Text(C, TEXT("M"), P - FVector2D(0, Z * .92), Z * 1.45f, FLinearColor::White, true); if (bNames && Metres < 16000 && Stops.Contains(S.Name)) Text(C, S.Name, P + FVector2D(0, Z * 1.1), Px, Hue(0xF3F6FB), true); }
	if (!bNames) return; Names.Sort([](const FName2& A, const FName2& B) { return A.S > B.S; }); TMap<FString, TArray<FVector2D>> Said; int32 Count = 0;
	// lövhələr, metro və tanınmış yerlər öz yerini Full-da tutub, burada rayonlar və küçələr qalan yerə yazılır
	if (Guide && Metres > 1500) for (int32 Kind = 0; Kind < 3; Kind++) for (const auto& A : Guide->Areas) { if (A.Kind != Kind || (A.Kind == 2 && Metres > 7000)) continue; const FVector2D P = V.At(A.At); if (P.X < 0 || P.Y < 0 || P.X > W || P.Y > H) continue; const int32 Q = Px * 5 / 4; if (Stops.Contains(A.Name)) continue; if (!Claim(FVector2D(P.X, P.Y + Q * .6), FVector2D(A.Name.Len() * Q * .29 + 6, Q * .75 + 3))) continue; Text(C, A.Name, P, Q, Hue(0x8FC7FF), true); }
	if (Metres > 14000) return;
 for (const auto& N : Names) { if (Count > 70) break; if (const auto* O = Said.Find(N.N); O && O->ContainsByPredicate([&](const FVector2D& Q) { return FVector2D::Distance(Q, N.P) < H * .85; })) continue; const FVector2D Half(N.N.Len() * Px * .27 + 3, Px * .7); if (!Claim(N.P, Half)) continue; { const FBox2D B(N.P - Half, N.P + Half); if (Trail.ContainsByPredicate([&](const TPair<FVector2D, FVector2D>& T) { for (int32 Q = 0; Q <= 24; Q++) if (B.IsInside(FMath::Lerp(T.Key, T.Value, Q / 24.))) return true; return false; })) Plate(C, B.Min.X, B.Min.Y, Half.X * 2, Half.Y * 2, Px * .5f, Hue(Night0, .78f)); } Said.FindOrAdd(N.N).Add(N.P); Text(C, N.N, N.P - FVector2D(0, Px * .6), Px, Hue(0xDCE5F0), true, false); Count++; }
}
void ABakuHUD::PaintSmall(UCanvas* C, int32 W, int32 H)
{
	FView2 V; V.Scale = W / SmallWide; V.Turn = -SmallYaw; V.Mid = FVector2D(W / 2, H * .6); V.Eye = SmallAt; Backdrop(C, V, W, H); Houses(C, V, W, H); Streets(C, V, W, H, SmallWide, false);
	const FVector2D O(W / 2, H / 2); const float R = W * .5f; auto Rim = [&](FVector2D P, float In) { const FVector2D D = P - O; const double L = D.Size(); return L > R - In ? O + D / L * (R - In) : P; };
	if (auto* G = ABakuGuide::Get(this); G && G->bGoal) Put(C, APin, Rim(V.At(G->Goal), 46) - FVector2D(0, 26), FVector2D(46, 57), Hue(Blue));
	Put(C, AMe, V.Mid, FVector2D(50, 50), FLinearColor::White);
}
void ABakuHUD::Mini(const FVector& At, float Yaw)
{
	const float K = Canvas->ClipY / 1080, S = 296 * K, X = 34 * K, Y = Canvas->ClipY - S - 92 * K; const auto* Car = Cast<ABakuCar>(GetOwningPawn()); const float Now = GetWorld()->GetRealTimeSeconds(); if (Now > SmallNext) { SmallNext = Now + .04f; const float Want = Car ? 260 + FMath::Abs(Car->SpeedKmh()) * 2.4f : 190; SmallWide = FMath::FInterpTo(SmallWide, Want, .04f, 1.5f); SmallAt = At; const FVector D = FRotator(0, Yaw, 0).Vector(); SmallYaw = FMath::Atan2(-D.X, D.Y); Small->UpdateResource(); }
	const FVector2D M(X + S / 2, Y + S / 2); { TArray<FCanvasUVTri> L; const int32 N = 72; const float R = S * .463f; for (int32 I = 0; I < N; I++) { const float A = I * UE_TWO_PI / N, B = (I + 1) * UE_TWO_PI / N; const FVector2D P(FMath::Cos(A), FMath::Sin(A)), Q(FMath::Cos(B), FMath::Sin(B)); FCanvasUVTri T; T.V0_Pos = M; T.V1_Pos = M + P * R; T.V2_Pos = M + Q * R; T.V0_UV = FVector2D(.5, .5); T.V1_UV = FVector2D(.5, .5) + P * .5; T.V2_UV = FVector2D(.5, .5) + Q * .5; T.V0_Color = T.V1_Color = T.V2_Color = FLinearColor::White; L.Add(T); } FCanvasTriangleItem T(L, Small->GetResource()); T.BlendMode = SE_BLEND_Opaque; Canvas->DrawItem(T); }
	Put(Canvas, ARing, M, FVector2D(S, S) * 1.012, FLinearColor::White); { const FVector2D N = M + FVector2D(FMath::Sin(-SmallYaw), -FMath::Cos(-SmallYaw)) * S * .458; Put(Canvas, ADot, N, FVector2D(30, 30) * K, Hue(Night0)); Put(Canvas, ADot, N, FVector2D(25, 25) * K, Hue(0xD8323C)); Text(Canvas, TEXT("Ş"), N - FVector2D(0, 11.5 * K), FMath::RoundToInt(17 * K), FLinearColor::White, true); }
	auto* G = ABakuGuide::Get(this); if (!G) return; const float KK = 1 / K; const FString A1 = G->Street.IsEmpty() ? G->District : G->Street, A2 = G->Street.IsEmpty() ? FString() : G->District; const float PW = 312 * K, PX = M.X - PW / 2, PY = Y + S + 10 * K, PH = 62 * K; Plate(Canvas, PX, PY, PW, PH, 18 * K, Hue(Night0, .86f)); Text(Canvas, A1, FVector2D(M.X, PY + (A2.IsEmpty() ? 17 : 6) * K), FMath::RoundToInt((A1.Len() > 30 ? 15 : A1.Len() > 23 ? 18 : 21) * K), FLinearColor::White, true); if (!A2.IsEmpty()) Text(Canvas, A2, FVector2D(M.X, PY + 35 * K), FMath::RoundToInt(16 * K), Hue(Soft), true, false);
	if (Car) { Limits(At); if (Limit > 0) { const bool bOver = FMath::Abs(Car->SpeedKmh()) > Limit + 5; const float Z = (bOver ? 70 + 4 * FMath::Sin(Now * 9) : 64) * K; const FVector2D P(M.X + S * .43, M.Y - S * .4); Put(Canvas, ALimit, P, FVector2D(Z, Z), FLinearColor::White); FCanvasTextItem T(P - FVector2D(0, (Limit > 99 ? 12 : 14) * K), FText::FromString(FString::FromInt(Limit)), ABakuGuide::Letters(true, FMath::RoundToInt((Limit > 99 ? 15 : 18.5f) * K)), Hue(0x14181F)); T.bCentreX = true; Canvas->DrawItem(T); } }
	if (G->bGoal)
	{
		const float W = 560 * K, CX = Canvas->ClipX / 2 - W / 2, CY = 30 * K, H = 98 * K; Plate(Canvas, CX, CY, W, H, 24 * K, Hue(Night0, .88f)); Plate(Canvas, CX + 11 * K, CY + 11 * K, 76 * K, 76 * K, 17 * K, Hue(Blue)); TurnSign(CX + 49 * K, CY + 49 * K, 25 * K, G->Turn);
		Text(Canvas, G->Hint, FVector2D(CX + 106 * K, CY + 13 * K), FMath::RoundToInt((G->Hint.Len() > 36 ? 19 : 26) * K), FLinearColor::White, false); const FString Far = G->Left > 1000 ? FString::Printf(TEXT("%.1f km"), G->Left / 1000) : FString::Printf(TEXT("%d m"), FMath::RoundToInt(G->Left)); const int32 Min = FMath::Max(1, FMath::RoundToInt(G->Left / (Car ? 720 : 85))); Text(Canvas, FString::Printf(TEXT("%s    %d dəq"), *Far, Min), FVector2D(CX + 106 * K, CY + 54 * K), FMath::RoundToInt(20 * K), Hue(0x7DBBFF), false); Text(Canvas, G->GoalName, FVector2D(CX + 290 * K, CY + 55 * K), FMath::RoundToInt((G->GoalName.Len() > 24 ? 15 : 18) * K), Hue(Soft), false, false);
	}
	else if (G->Arrived > 0) { const float Q = FMath::Min(1.f, G->Arrived); Plate(Canvas, Canvas->ClipX / 2 - 130 * K, 34 * K, 260 * K, 62 * K, 22 * K, Hue(0x1E9E57, .9f * Q)); Say(TEXT("Çatdın"), Canvas->ClipX * KK / 2, 44, 32, FLinearColor(1, 1, 1, Q), true); }
}
void ABakuHUD::TurnSign(float X, float Y, float S, int32 Turn)
{
	TArray<FCanvasUVTri> L; const FLinearColor C = FLinearColor::White; const FVector2D M(X, Y); if (Turn == 0) { Line(L, M + FVector2D(0, S), M - FVector2D(0, S * .3), S * .3f, C); Flush(Canvas, L); Arrow(Canvas, M - FVector2D(0, S * .5), 0, S * .5f, C); return; } if (Turn == 2) { Line(L, M + FVector2D(S * .6, S), M + FVector2D(S * .6, -S * .7), S * .3f, C); Line(L, M + FVector2D(S * .6, -S * .7), M + FVector2D(-S * .5, -S * .7), S * .3f, C); Line(L, M + FVector2D(-S * .5, -S * .7), M + FVector2D(-S * .5, S * .2), S * .3f, C); Flush(Canvas, L); Arrow(Canvas, M + FVector2D(-S * .5, S * .4), UE_PI, S * .5f, C); return; }
	const float D = Turn; Line(L, M + FVector2D(-D * S * .5, S), M + FVector2D(-D * S * .5, -S * .2), S * .3f, C); Line(L, M + FVector2D(-D * S * .5, -S * .2), M + FVector2D(D * S * .3, -S * .2), S * .3f, C); Flush(Canvas, L); Arrow(Canvas, M + FVector2D(D * S * .55, -S * .2), D * UE_HALF_PI, S * .5f, C);
}
void ABakuHUD::Open(bool b)
{
	auto* PC = GetOwningPlayerController(); if (!PC || (b && !PC->GetPawn())) return; bMap = b; OpenedAt = FApp::GetCurrentTime(); bSearch = false; Typed.Empty(); Hits.Reset(); if (b) { Centre = PC->GetPawn()->GetActorLocation(); Wide = 2400; } static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("BakuMapTest")); if (!FApp::IsUnattended() || bTest) PC->SetPause(b); PC->SetShowMouseCursor(b); if (b) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); PC->SetInputMode(M); int32 X, Y; PC->GetViewportSize(X, Y); PC->SetMouseLocation(X / 2, Y / 2); } else PC->SetInputMode(FInputModeGameOnly());
}
void ABakuHUD::Keys(const FVector& At)
{
	auto* PC = GetOwningPlayerController(); auto* G = ABakuGuide::Get(this); if (!G) return; auto Hit = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	if (bSearch)
	{
		bool bNew = false; const bool bShift = PC->IsInputKeyDown(EKeys::LeftShift); for (TCHAR C = 'A'; C <= 'Z'; C++) if (Hit(FKey(*FString(1, &C)))) { Typed.AppendChar(FChar::ToLower(C)); bNew = true; } static const TCHAR* Num[] = { TEXT("Zero"), TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four"), TEXT("Five"), TEXT("Six"), TEXT("Seven"), TEXT("Eight"), TEXT("Nine") }; for (int32 I = 0; I < 10; I++) if (Hit(FKey(Num[I]))) { Typed.AppendInt(I); bNew = true; }
		if (Hit(EKeys::SpaceBar)) { Typed.AppendChar(' '); bNew = true; } if (Hit(EKeys::BackSpace) && Typed.Len()) { Typed.LeftChopInline(1); bNew = true; } if (bNew) { Hits.Reset(); for (auto& H : G->Find(Typed, At)) Hits.Add(H); Pick = 0; } if (Hits.Num()) { if (Hit(EKeys::Down)) Pick = (Pick + 1) % Hits.Num(); if (Hit(EKeys::Up)) Pick = (Pick + Hits.Num() - 1) % Hits.Num(); if (Hit(EKeys::Enter)) { G->Aim(Hits[Pick].At, Hits[Pick].Name); Centre = Hits[Pick].At; bSearch = false; } } if (Hit(EKeys::Tab)) bSearch = false; return;
	}
	if (Hit(EKeys::Tab) || Hit(EKeys::F)) { bSearch = true; Typed.Empty(); Hits.Reset(); return; } if ((Hit(EKeys::M) || Hit(EKeys::Gamepad_Special_Left)) && FApp::GetCurrentTime() - OpenedAt > .25) { Open(false); return; } if (Hit(EKeys::C)) Centre = At; if (Hit(EKeys::Delete) || Hit(EKeys::RightMouseButton)) G->Drop();
	const float Dt = FMath::Min(.05f, FApp::GetDeltaTime()); if (Hit(EKeys::MouseScrollUp)) Wide *= .8f; if (Hit(EKeys::MouseScrollDown)) Wide *= 1.25f; if (PC->IsInputKeyDown(EKeys::Q)) Wide *= 1 + 1.4f * Dt; if (PC->IsInputKeyDown(EKeys::E)) Wide /= 1 + 1.4f * Dt; Bound();
	const float S = Canvas->ClipX / Wide; FVector2D Move(0, 0); if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) Move.X--; if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) Move.X++; if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) Move.Y++; if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) Move.Y--; Centre += FVector(-Move.X, Move.Y, 0) * Wide * 62 * Dt;
	float X, Y; if (!PC->GetMousePosition(X, Y)) return; const FVector2D M(X, Y); if (Hit(EKeys::LeftMouseButton)) { Down = Drag = M; bDrag = true; } if (bDrag && PC->IsInputKeyDown(EKeys::LeftMouseButton)) { const FVector2D D = M - Drag; Drag = M; Centre += FVector(D.X, D.Y, 0) / S * 100; }
	if (bDrag && PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)) { bDrag = false; if (FVector2D::Distance(M, Down) < 7) { const FVector W = Centre + FVector(-(X - Canvas->ClipX / 2), -(Y - Canvas->ClipY / 2), 0) / S * 100; const auto* St = Baku::City().StreetAt(W, 6000); const auto* A = G->AreaAt(W); FString N = St ? St->Name : A ? A->Name : TEXT("Seçilən yer"); for (const auto& Q : G->Stations) if (FVector::Dist2D(Q.At, W) < 2600 / FMath::Min(S, 1.f)) { N = Q.Name + TEXT(" metrosu"); G->Aim(Q.Doors[0], N); return; } G->Aim(W, N); } }
}
// ən uzaq görünüş bütün xəritədir; kənarda bir az boş yer qalır ki, xəritənin sonu görünsün
void ABakuHUD::Bound()
{
	const double X = Area.Max.X - Area.Min.X, Z = Area.Max.Y - Area.Min.Y, Shape = Canvas ? Canvas->ClipY / FMath::Max(1.f, Canvas->ClipX) : .5625; Wide = (float)FMath::Clamp((double)Wide, 260., FMath::Max(X, Z / Shape) * 1.1); const double High = Wide * Shape, Rim = Wide * .05; const FVector2D Mid((Area.Min.X + Area.Max.X) / 2, (Area.Min.Y + Area.Max.Y) / 2), Free(FMath::Max(0., X / 2 + Rim - Wide / 2), FMath::Max(0., Z / 2 + Rim - High / 2)); FVector2D P(-Centre.X / 100, Centre.Y / 100);
	P.X = FMath::Clamp(P.X, Mid.X - Free.X, Mid.X + Free.X); P.Y = FMath::Clamp(P.Y, Mid.Y - Free.Y, Mid.Y + Free.Y); Centre.X = -P.X * 100; Centre.Y = P.Y * 100;
}
// Yer tutma sırası: ekrandakı lövhələr, metro, tanınmış yerlər, mağazalar. Rayon və küçə adları (Streets) sonra gəlir.
void ABakuHUD::Reserve(const FView2& V, float W, float H, float K)
{
	Taken.Reset(); Stops.Reset(); Marks.Reset(); Room = FVector2D(W, H); auto Keep = [&](float X, float Y, float X2, float Y2) { Taken.Add(FBox2D(FVector2D(X, Y) * K, FVector2D(X2, Y2) * K)); }; const float WK = W / K; const auto* G = ABakuGuide::Get(this);
	Keep(WK / 2 - 640, 1010, WK / 2 + 640, 1080); Keep(WK - 270, 20, WK, 76); if (G && !(G->Street + G->District).IsEmpty()) { const FString& A1 = G->Street.IsEmpty() ? G->District : G->Street; Keep(28, 26, 28 + FMath::Max(300, A1.Len() * 15 + 60), 108); } if (G && G->bGoal) { const FVector2D P = V.At(G->Goal); Taken.Add(FBox2D(P - FVector2D(24, 58) * K, P + FVector2D(24, 4) * K)); }
	const float Px = H / 46; if (G) { const float Z = Wide > 20000 ? 9 : 17; for (const auto& S : G->Stations) { const FVector2D P = V.At(S.At); Taken.Add(FBox2D(P - FVector2D(Z, Z), P + FVector2D(Z, Z))); } const float D = FMath::Clamp(H / 50, 9.f, 17.f) * (Wide > 9000 ? .75f : 1.f); if (Wide < 16000) for (const auto& S : G->Stations) { const FVector2D P = V.At(S.At); if (P.X < 0 || P.Y < 0 || P.X > W || P.Y > H) continue; const FVector2D Half(S.Name.Len() * Px * .29 + 4, Px * .62); if (Claim(FVector2D(P.X, P.Y + FMath::Max(D * 1.1f + Px * .62f, Z + Px * .62f + 1)), Half)) Stops.Add(S.Name); } }
	auto Mark = [&](const void* Who, const FVector& At, const FString& N, float Size, float Drop) { const FVector2D P = V.At(At); if (P.X < 0 || P.Y < 0 || P.X > W || P.Y > H) return; if (Claim(P + FVector2D(0, Drop * K + Size * K * .6f), FVector2D(N.Len() * Size * K * .29 + 4, Size * K * .62))) Marks.Add(Who); };
	if (Wide > 700 && Wide < 9000) for (const auto& P : Baku::City().Places) Mark(&P, P.At, P.Name, 17, 7); if (Wide < 900) for (const auto& F : Baku::City().Fronts) { if (F.bHome) break; if (!F.Brand.IsEmpty() || F.Kind == TEXT("hotel")) Mark(&F, F.At, F.Text, 15, 5); }
}
void ABakuHUD::Full(const FVector& At, float Yaw)
{
	Bound(); const float K = Canvas->ClipY / 1080, W = Canvas->ClipX, H = Canvas->ClipY; FView2 V; V.Scale = W / Wide; V.Mid = FVector2D(W / 2, H / 2); V.Eye = Centre; DrawRect(Hue(0x0B0F15), 0, 0, W, H);
	Backdrop(Canvas, V, W, H); if (Wide < 2100) Houses(Canvas, V, W, H);
	Reserve(V, W, H, K); Streets(Canvas, V, W, H, Wide, true);
	{
		// xəritənin çərçivəsi: haradan başlayıb harada bitdiyi görünür
		const FVector2D L0 = V.At(Baku::ToWorld(Area.Min.X, 0, Area.Max.Y)), L1 = V.At(Baku::ToWorld(Area.Max.X, 0, Area.Min.Y)), S0(FMath::Clamp(L0.X, 0., (double)W), FMath::Clamp(L0.Y, 0., (double)H)), S1(FMath::Clamp(L1.X, 0., (double)W), FMath::Clamp(L1.Y, 0., (double)H)); const FLinearColor Edge(.95f, .72f, .2f); const float Thick = 4 * K; const int32 Small2 = FMath::RoundToInt(13 * K); const FString End = TEXT("Xəritənin sonu");
		if (L0.X >= 0) { DrawRect(Edge, L0.X - Thick, S0.Y - Thick, Thick, S1.Y - S0.Y + 2 * Thick); Text(Canvas, End, FVector2D(L0.X - 50 * K, (S0.Y + S1.Y) / 2 - 9 * K), Small2, Edge, true, false); } if (L1.X <= W) { DrawRect(Edge, L1.X, S0.Y - Thick, Thick, S1.Y - S0.Y + 2 * Thick); Text(Canvas, End, FVector2D(L1.X + 50 * K, (S0.Y + S1.Y) / 2 - 9 * K), Small2, Edge, true, false); }
		if (L0.Y >= 0) { DrawRect(Edge, S0.X, L0.Y - Thick, S1.X - S0.X, Thick); Text(Canvas, End, FVector2D((S0.X + S1.X) / 2, L0.Y - 28 * K), Small2, Edge, true, false); } if (L1.Y <= H) { DrawRect(Edge, S0.X, L1.Y, S1.X - S0.X, Thick); Text(Canvas, End, FVector2D((S0.X + S1.X) / 2, L1.Y + 8 * K), Small2, Edge, true, false); }
	}
	auto Spot = [&](const FVector& P, const FLinearColor& Q, float S) { const FVector2D A = V.At(P); if (A.X > 0 && A.Y > 0 && A.X < W && A.Y < H) { Put(Canvas, ADot, A, FVector2D(S + 5, S + 5) * K, Hue(Night0)); Put(Canvas, ADot, A, FVector2D(S + 1, S + 1) * K, Q); } }; if (Wide < 5200) for (const auto& F : Baku::City().Fronts) { if (F.bHome) break; const bool bBig = F.Brand == TEXT("bravo"); if (!F.Brand.IsEmpty() || F.Kind == TEXT("hotel")) { Spot(F.At, bBig ? FLinearColor(.05f, .7f, .15f) : F.Kind == TEXT("hotel") ? FLinearColor(.95f, .65f, .2f) : FLinearColor(.95f, .3f, .25f), bBig ? 9 : 6); if (Wide < 900 && Marks.Contains(&F)) Text(Canvas, F.Text, V.At(F.At) + FVector2D(0, 5 * K), FMath::RoundToInt(15 * K), FLinearColor(1, .85f, .7f), true, false); } }
	for (const auto& P : Baku::City().Places) if (Wide > 700 && Wide < 20000) { Spot(P.At, FLinearColor(1, .85f, .3f), 9); if (Wide < 9000 && Marks.Contains(&P)) Text(Canvas, P.Name, V.At(P.At) + FVector2D(0, 7 * K), FMath::RoundToInt(17 * K), FLinearColor(1, .85f, .4f), true); }
	auto* G = ABakuGuide::Get(this); if (G && G->bGoal) Put(Canvas, APin, V.At(G->Goal) - FVector2D(0, 27 * K), FVector2D(48, 60) * K, Hue(Blue)); { const FVector D = FRotator(0, Yaw, 0).Vector(); Put(Canvas, AGlow, V.At(At), FVector2D(110, 110) * K, Hue(Blue, .75f)); Put(Canvas, AMe, V.At(At), FVector2D(44, 44) * K, FLinearColor::White, FMath::RadiansToDegrees(FMath::Atan2(-D.X, D.Y))); }
	{ // düymələr: hər biri öz lövhəsində
		static const TPair<const TCHAR*, const TCHAR*> Keys2[] = { { TEXT("Sol düymə"), TEXT("yol çək") }, { TEXT("Sağ düymə"), TEXT("yolu sil") }, { TEXT("Təkər"), TEXT("yaxın / uzaq") }, { TEXT("WASD"), TEXT("sürüşdür") }, { TEXT("F"), TEXT("axtar") }, { TEXT("C"), TEXT("mənim yerim") }, { TEXT("M"), TEXT("bağla") } }; float Sum = 0; for (const auto& Q : Keys2) Sum += FCString::Strlen(Q.Key) * 10.5f + FCString::Strlen(Q.Value) * 9.2f + 62; Plate(Canvas, W / 2 - (Sum / 2 + 14) * K, H - 66 * K, (Sum + 28) * K, 50 * K, 20 * K, Hue(Night0, .9f)); float X = W / K / 2 - Sum / 2 + 8; for (const auto& Q : Keys2) { const float A = FCString::Strlen(Q.Key) * 10.5f + 22; Plate(Canvas, X * K, H - 57 * K, A * K, 32 * K, 9 * K, Hue(0x2A3646)); Say(Q.Key, X + A / 2, 1080 - 53, 17, FLinearColor::White, true); Say(Q.Value, X + A + 9, 1080 - 53, 17, Hue(Soft), false, false); X += FCString::Strlen(Q.Key) * 10.5f + FCString::Strlen(Q.Value) * 9.2f + 62; }
	}
	if (G && !(G->Street + G->District).IsEmpty()) { const FString& A1 = G->Street.IsEmpty() ? G->District : G->Street; Plate(Canvas, 28 * K, 26 * K, FMath::Max(300, A1.Len() * 15 + 60) * K, 82 * K, 22 * K, Hue(Night0, .9f)); Say(A1, 50, 36, 27, FLinearColor::White); if (!G->Street.IsEmpty()) Say(G->District, 50, 71, 19, Hue(0x7DBBFF), false, false); }
	{ // miqyas
		static const float Sizes[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 }; float Len = 50; for (float Q : Sizes) if (Q * V.Scale < 220 * K) Len = Q; const float X1 = W - 40 * K, X0 = X1 - Len * V.Scale, Y0 = 62 * K; TArray<FCanvasUVTri> L; Line(L, FVector2D(X0, Y0), FVector2D(X1, Y0), 4 * K, FLinearColor::White); Line(L, FVector2D(X0, Y0 - 7 * K), FVector2D(X0, Y0 + 7 * K), 3 * K, FLinearColor::White); Line(L, FVector2D(X1, Y0 - 7 * K), FVector2D(X1, Y0 + 7 * K), 3 * K, FLinearColor::White); Flush(Canvas, L); Text(Canvas, Len >= 1000 ? FString::Printf(TEXT("%d km"), FMath::RoundToInt(Len / 1000)) : FString::Printf(TEXT("%d m"), FMath::RoundToInt(Len)), FVector2D((X0 + X1) / 2, Y0 - 34 * K), FMath::RoundToInt(17 * K), FLinearColor::White, true);
	}
	if (bSearch) { const float SX = W / 2 - 360 * K, SY = 120 * K; Plate(Canvas, SX, SY, 720 * K, (80 + 42 * FMath::Max(1, Hits.Num())) * K, 24 * K, Hue(Night0, .96f)); if (Hits.Num()) Plate(Canvas, SX + 8 * K, SY + (62 + Pick * 42) * K, 704 * K, 40 * K, 12 * K, Hue(0x27405E)); Say(Typed + (FMath::Fmod(FApp::GetCurrentTime(), 1.) < .5 ? TEXT("|") : TEXT("")), (SX + 20 * K) / K, 132, 30, FLinearColor(1, .85f, .3f)); if (!Hits.Num()) Say(Typed.Len() < 2 ? TEXT("Küçə, metro, rayon və ya mağaza yaz: nizami, genclik, bravo") : TEXT("Tapılmadı"), (SX + 20 * K) / K, 188, 21, FLinearColor(.7f, .7f, .7f), false, false); for (int32 I = 0; I < Hits.Num(); I++) { Say(Hits[I].Name, (SX + 20 * K) / K, 186 + I * 42, 24, I == Pick ? FLinearColor(1, .8f, .15f) : FLinearColor::White, false, I == Pick); Say(FString::Printf(TEXT("%s  %.1f km"), *Hits[I].Kind, FVector::Dist2D(Hits[I].At, At) / 1e5), (SX + 520 * K) / K, 190 + I * 42, 18, FLinearColor(.6f, .7f, .8f), false, false); } }
}
// Spidometr: xarici şkala sürət, daxili zolaq mühərrikin dövrləri. Hamısı kətanda çəkilir, tekstura tələb etmir.
void ABakuHUD::Dial(const ABakuCar& Car, float X, float Y)
{
	const float K = Canvas->ClipY / 1080, Kmh = FMath::Abs(Car.SpeedKmh()), Top = 240, Z = 344, U = Z / 640; const FVector2D M(X * K, Y * K); auto At = [&](float Share, float Far) { const float A = FMath::DegreesToRadians(135 + 270 * Share); return M + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Far * U * K; };
	auto Arc = [&](TArray<FCanvasUVTri>& L, float From, float To, float Far, float Thick, const FLinearColor& A, const FLinearColor& B) { const int32 N = FMath::Max(1, FMath::CeilToInt((To - From) * 60)); for (int32 I = 0; I < N; I++) Line(L, At(FMath::Lerp(From, To, I / float(N)), Far), At(FMath::Lerp(From, To, (I + 1) / float(N)), Far), Thick * U * K, FMath::Lerp(A, B, (From + (To - From) * I / N))); };
	Put(Canvas, ADial, M, FVector2D(Z, Z) * K, FLinearColor::White); TArray<FCanvasUVTri> L; const float S = FMath::Clamp(Kmh / Top, 0.f, 1.f), Rev = FMath::Clamp(Car.RpmNow() / 6500, 0.f, 1.f); const bool bOver = Limit > 0 && Kmh > Limit + 5;
	if (S > .004f) Arc(L, 0, S, 262, 15, bOver ? Hue(0xFF6A4D) : Hue(0x39A0FF), bOver ? Hue(0xFF2D2D) : Hue(0xBFE4FF)); Arc(L, 0, 1, 150, 9, Hue(0x2B3645), Hue(0x2B3645)); Arc(L, .88f, 1, 150, 9, Hue(0x7A2A2A), Hue(0x7A2A2A)); if (Rev > .01f) Arc(L, 0, Rev, 150, 9, Rev > .88f ? Hue(0xFF4438) : Hue(Amber), Rev > .88f ? Hue(0xFF4438) : Hue(0xFFE2A0));
	Line(L, At(S, 168), At(S, 246), 7 * U * K, Hue(0xFF4B3A)); Flush(Canvas, L);
	Say(FString::FromInt(FMath::RoundToInt(Kmh)), X, Y - 44, 58, bOver ? Hue(0xFF8A78) : FLinearColor::White, true); Say(TEXT("km/saat"), X, Y + 20, 14, Hue(Soft), true, false);
	Put(Canvas, ADot, FVector2D(X, Y + 63) * K, FVector2D(42, 42) * K, Hue(0x2A3646)); Say(Car.GearNow() ? FString::FromInt(Car.GearNow()) : TEXT("R"), X, Y + 46, 25, Car.GearNow() ? Hue(Amber) : Hue(0xFF6A5A), true);
	if (Car.Handbrake()) { Put(Canvas, ARingDot, FVector2D(X - 52, Y + 98) * K, FVector2D(30, 30) * K, Hue(0xFF4438)); Say(TEXT("P"), X - 52, Y + 87, 16, Hue(0xFF4438), true); } if (Car.Abs()) Say(TEXT("ABS"), X + 52, Y + 88, 16, Hue(Amber), true); Say(Car.ModelName(), X, Y + 112, 17, Hue(0xDCE5F0), true, false);
}
void ABakuHUD::DrawHUD()
{
	Super::DrawHUD(); APlayerController* PC = GetOwningPlayerController(); APawn* P = PC ? PC->GetPawn() : nullptr; if (!P || (PC->GetViewTarget()->IsA(ACameraActor::StaticClass()) && !FParse::Param(FCommandLine::Get(), TEXT("BakuShowMap")))) return; const float K = Canvas->ClipY / 1080, W = Canvas->ClipX / K; const FVector At = P->GetActorLocation(); const auto* Walker = Cast<ABakuWalker>(P); const auto* Car = Cast<ABakuCar>(P); const float Yaw = Car ? Car->GetActorRotation().Yaw : PC->GetControlRotation().Yaw;
	if (auto* B = Cast<ABakuController>(PC); B && B->bMenu) { DrawRect(Hue(0x070A0F, .66f), 0, 0, Canvas->ClipX, Canvas->ClipY); Plate(Canvas, 92 * K, 44 * K, 760 * K, 962 * K, 30 * K, Hue(Night0, .9f)); Plate(Canvas, 140 * K, 160 * K, 96 * K, 5 * K, 2 * K, Hue(Blue)); Say(TEXT("BAKI"), 138, 62, 70, FLinearColor::White); const auto L = B->Rows(); const int32 First = FMath::Clamp(B->Row - 12, 0, FMath::Max(0, L.Num() - 22)); for (int32 I = First; I < FMath::Min(L.Num(), First + 22); I++) { if (I == B->Row) Plate(Canvas, 124 * K, (181 + (I - First) * 37) * K, 696 * K, 37 * K, 11 * K, Hue(Blue)); Say(L[I], 144, 184 + (I - First) * 37, 24, I == B->Row ? FLinearColor::White : Hue(0xC9D4E2), false, I == B->Row); } Say(TEXT("Oxlar: seçim    Enter: təsdiq    Esc: davam"), 150, 1030, 18, FLinearColor(.7f, .7f, .7f), false, false); Say(TEXT("Xəritə © OpenStreetMap contributors (ODbL). Bina hündürlükləri: 3D-GloBFP, CC BY 4.0. Maşınlar: CC BY 4.0, VehicleCredits.txt. İnsanlar: Microsoft Rocketbox, MIT."), W / 2 + 120, 1050, 13, FLinearColor(.55f, .55f, .55f), true, false); return; }
	// -BakuMapTest: presses M like a finger does, twice, and says what happened
	{ static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("BakuMapTest")); static double T0 = 0; static int32 Nth = 0; if (bTest) { const double T = FApp::GetCurrentTime(); if (!T0) T0 = T; const double S = T - T0; auto Key = [PC](EInputEvent E) { FInputKeyEventArgs A = FInputKeyEventArgs::CreateSimulated(EKeys::M, E, E == IE_Pressed ? 1.f : 0.f); PC->InputKey(A); }; const double At2[] = { 10, 10.12, 11, 11.5, 11.62, 12.5 }; if (Nth < 6 && S > At2[Nth]) { if (Nth == 0 || Nth == 3) Key(IE_Pressed); else if (Nth == 1 || Nth == 4) Key(IE_Released); else UE_LOG(LogTemp, Display, TEXT("BAKU M key: map is %s, game %s"), bMap ? TEXT("OPEN") : TEXT("closed"), GetWorld()->IsPaused() ? TEXT("paused") : TEXT("running")); if (++Nth == 6) FPlatformMisc::RequestExit(false); } } }
	if (bMap) { Keys(At); if (bMap) { Full(At, Yaw); return; } } Mini(At, Yaw);
	if (Walker && At.Z < 60000) if (auto* Bus = ABakuBuses::Get(this)) { static float Ask2 = 0; static FString Stop; static TArray<TPair<FString, int32>> Next; static bool bAt = false; const float T = GetWorld()->GetRealTimeSeconds(); if (T > Ask2 || T < Ask2 - 2) { Ask2 = T + .5f; bAt = Bus->Arrivals(At, Stop, Next); }
		if (bAt) { const int32 N = FMath::Min(8, Next.Num()); const float X = W - 560, Y = 90; Plate(Canvas, X * K, Y * K, 530 * K, (92 + 34 * FMath::Max(1, N)) * K, 22 * K, Hue(Night0, .88f)); const int32 C = int32(Bus->Clock()); Say(Stop, X + 18, Y + 10, 22, FLinearColor::White); Say(FString::Printf(TEXT("Avtobus dayanacağı   %02d:%02d"), C / 3600, C / 60 % 60), X + 18, Y + 42, 16, FLinearColor(.55f, .8f, 1), false, false); if (!N) Say(TEXT("Bu saatda avtobus yoxdur"), X + 18, Y + 78, 18, FLinearColor(.8f, .8f, .8f), false, false); for (int32 I = 0; I < N; I++) { Say(Next[I].Key, X + 18, Y + 76 + I * 34, 19, FLinearColor(1, .62f, .1f), false); Say(Next[I].Value < 45 ? FString(TEXT("gəlir")) : FString::Printf(TEXT("%d dəq"), FMath::Max(1, FMath::RoundToInt(Next[I].Value / 60.f))), X + 440, Y + 76 + I * 34, 19, FLinearColor::White, false); } } }
	if (const auto* Mt = ABakuMetro::Get(this); Mt && !Mt->News.IsEmpty()) { Plate(Canvas, Canvas->ClipX / 2 - 420 * K, 168 * K, 840 * K, 62 * K, 20 * K, Hue(Night0, .8f)); Say(Mt->News, W / 2, 178, 32, FLinearColor::White, true); }
	if (Walker && !Walker->Prompt.IsEmpty()) { const float PW = Walker->Prompt.Len() * 14 + 56; Plate(Canvas, (W / 2 - PW / 2) * K, 888 * K, PW * K, 54 * K, 18 * K, Hue(Night0, .8f)); Say(Walker->Prompt, W / 2, 898, 25, FLinearColor::White, true); } if (Car) Dial(*Car, W - 196, 880);
	Hello -= GetWorld()->GetDeltaSeconds(); if (Hello > 0) { const float Q = FMath::Clamp(Hello, 0.f, 1.f); const FString Tip = Car ? TEXT("W qaz    S əyləc / geri    Shift əyləc    Space əl əyləci    B arxaya bax    V kamera    E düş    R yola qayıt    M xəritə    Esc menyu") : TEXT("WASD hərəkət    Shift qaçış    E maşın / qapı    V görünüş    N gecə    M xəritə və GPS    R yola qayıt   H siqnal    Esc menyu"); const float PW = Tip.Len() * 9.4f + 60; Plate(Canvas, (W / 2 - PW / 2) * K, 1010 * K, PW * K, 44 * K, 16 * K, Hue(Night0, .82f * Q)); Say(Tip, W / 2, 1019, 18, FLinearColor(1, 1, 1, Q), true, false); }
}
