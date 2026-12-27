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
static FVector2D OnMap(const FVector& W) { const FVector G = Baku::ToGame(W); return FVector2D((G.X - Area.Min.X) / (Area.Max.X - Area.Min.X), 1 - (G.Z - Area.Min.Y) / (Area.Max.Y - Area.Min.Y)); }
FVector2D ABakuHUD::FView2::At(const FVector& W) const { const double X = -(W.X - Eye.X) / 100 * Scale, Y = -(W.Y - Eye.Y) / 100 * Scale, C = FMath::Cos(Turn), S = FMath::Sin(Turn); return Mid + FVector2D(X * C - Y * S, X * S + Y * C); }
void ABakuHUD::BeginPlay()
{
	Super::BeginPlay(); { FString S; TSharedPtr<FJsonObject> J; if (FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/extent.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) && J) Area = FBox2D(FVector2D(J->GetNumberField(TEXT("x0")), J->GetNumberField(TEXT("z0"))), FVector2D(J->GetNumberField(TEXT("x1")), J->GetNumberField(TEXT("z1")))); } Map = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Textures/T_mapFull.T_mapFull")); Small = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this, UCanvasRenderTarget2D::StaticClass(), 512, 512); Small->ClearColor = FLinearColor(.012f, .016f, .022f); Small->OnCanvasRenderTargetUpdate.AddDynamic(this, &ABakuHUD::PaintSmall);
	const auto& C = Baku::City(); for (int32 I = 0; I < C.Edges.Num(); I++) if (C.Edges[I].W >= 10.5f && (C.Edges[I].One || C.Edges[I].A < C.Edges[I].B)) Big.Add(I);
}
float ABakuHUD::Text(UCanvas* C, const FString& T, FVector2D At, int32 Px, const FLinearColor& K, bool bCentre, bool bBold) { FCanvasTextItem I(At, FText::FromString(T), ABakuGuide::Letters(bBold, FMath::Max(6, FMath::RoundToInt(Px * .75f))), K); I.EnableShadow(FLinearColor(0, 0, 0, .85f), FVector2D(1.5, 1.5)); I.bCentreX = bCentre; C->DrawItem(I); return I.DrawnSize.X; }
void ABakuHUD::Say(const FString& T, float X, float Y, int32 Size, const FLinearColor& C, bool bCentre, bool bBold) { const float K = Canvas->ClipY / 1080; Text(Canvas, T, FVector2D(X * K, Y * K), FMath::RoundToInt(Size * K), C, bCentre, bBold); }
void ABakuHUD::Arrow(UCanvas* C, FVector2D M, float A, float S, const FLinearColor& K) { const FVector2D F(FMath::Sin(A), -FMath::Cos(A)), Q(-F.Y, F.X); auto Tri = [&](float Z, const FLinearColor& L) { const FVector2D P[4] = { M + F * 1.25 * Z, M - F * .85 * Z + Q * .85 * Z, M - F * .4 * Z, M - F * .85 * Z - Q * .85 * Z }; for (int32 I = 0; I < 2; I++) { FCanvasTriangleItem T(P[0], P[I ? 2 : 1], P[I ? 3 : 2], GWhiteTexture); T.SetColor(L); C->DrawItem(T); } }; Tri(S * 1.35f, FLinearColor(0, 0, 0)); Tri(S, K); }
static void Line(TArray<FCanvasUVTri>& L, FVector2D A, FVector2D B, float W, const FLinearColor& C)
{
	FVector2D D = B - A; const double N = D.Size(); if (N < .01) return; D /= N; const FVector2D Q(-D.Y * W / 2, D.X * W / 2), E = D * W * .32; A -= E; B += E; const FVector2D P[4] = { A + Q, B + Q, B - Q, A - Q }; for (int32 I = 0; I < 2; I++) { FCanvasUVTri T; T.V0_Pos = P[0]; T.V1_Pos = P[I ? 2 : 1]; T.V2_Pos = P[I ? 3 : 2]; T.V0_Color = T.V1_Color = T.V2_Color = C; T.V0_UV = T.V1_UV = T.V2_UV = FVector2D::ZeroVector; L.Add(T); }
}
static void Flush(UCanvas* C, TArray<FCanvasUVTri>& L) { if (!L.Num()) return; FCanvasTriangleItem T(L, GWhiteTexture); T.BlendMode = SE_BLEND_Translucent; C->DrawItem(T); L.Reset(); }
void ABakuHUD::Streets(UCanvas* C, const FView2& V, float W, float H, float Metres, bool bNames)
{
	const auto& G = Baku::City(); auto* Guide = ABakuGuide::Get(this); TArray<int32> L; TSet<int32> Seen; const double R = FMath::Sqrt(double(W) * W + H * H) / 2 / V.Scale * 100;
	if (Metres > 5200) L = Big; else { const FIntPoint A(FMath::FloorToInt32((V.Eye.X - R) / 6000), FMath::FloorToInt32((V.Eye.Y - R) / 6000)), B(FMath::FloorToInt32((V.Eye.X + R) / 6000), FMath::FloorToInt32((V.Eye.Y + R) / 6000)); for (int32 X = A.X; X <= B.X; X++) for (int32 Y = A.Y; Y <= B.Y; Y++) if (const auto* Q = G.EdgeGrid.Find(FIntPoint(X, Y))) for (int32 I : *Q) { const auto& E = G.Edges[I]; if ((E.One || E.A < E.B) && (Metres < 2600 || E.W >= 6)) { bool b; Seen.Add(I, &b); if (!b) L.Add(I); } } }
	TArray<FCanvasUVTri> Dark, Light, Main; struct FName2 { FString N; FVector2D P; float S; }; TArray<FName2> Names; const float Thin = Metres > 9000 ? .55f : 1;
	for (int32 I : L)
	{
		const auto& E = G.Edges[I]; const FVector2D A = V.At(G.Nodes[E.A]), B = V.At(G.Nodes[E.B]); if (FMath::Max(A.X, B.X) < -20 || FMath::Max(A.Y, B.Y) < -20 || FMath::Min(A.X, B.X) > W + 20 || FMath::Min(A.Y, B.Y) > H + 20) continue; const bool bMain = E.W >= 10.5f; const float T = FMath::Max((bMain ? 3.2f : 1.7f) * Thin, E.W * V.Scale); Line(Dark, A, B, T + 2.2f, FLinearColor(.01f, .012f, .016f)); Line(bMain ? Main : Light, A, B, T, bMain ? FLinearColor(.72f, .56f, .26f) : FLinearColor(.33f, .37f, .43f));
		if (bNames && !E.Name.IsEmpty()) { const FVector2D M = (A + B) / 2; if (M.X > 40 && M.Y > 20 && M.X < W - 40 && M.Y < H - 20) Names.Add({ E.Name, M, (float)(B - A).Size() + E.W * 6 }); }
	}
	Flush(C, Dark); Flush(C, Light); Flush(C, Main);
	if (Guide && Guide->Route.Num() > 1) { TArray<FCanvasUVTri> Way; const APawn* P = GetOwningPawn(); FVector Last = P ? P->GetActorLocation() : Guide->Route[0]; for (const FVector& Q : Guide->Route) { const FVector2D A = V.At(Last), B = V.At(Q); if (!(FMath::Max(A.X, B.X) < 0 || FMath::Max(A.Y, B.Y) < 0 || FMath::Min(A.X, B.X) > W || FMath::Min(A.Y, B.Y) > H)) Line(Way, A, B, FMath::Max(5.f, 7 * V.Scale), FLinearColor(.55f, .12f, .95f)); Last = Q; } Flush(C, Way); }
	const int32 Px = FMath::RoundToInt(H / 46); if (Guide) for (const auto& S : Guide->Stations) { const FVector2D P = V.At(S.At); if (P.X < 0 || P.Y < 0 || P.X > W || P.Y > H) continue; const float Z = FMath::Clamp(H / 50, 9.f, 17.f); FCanvasTileItem T(P - FVector2D(Z, Z), FVector2D(Z * 2, Z * 2), Guide->Lines[S.Line].Color); C->DrawItem(T); Text(C, TEXT("M"), P - FVector2D(0, Z * .95), Z * 1.6f, FLinearColor::White, true); if (bNames && Metres < 16000) Text(C, S.Name, P + FVector2D(0, Z * 1.1), Px, FLinearColor(1, .86f, .86f), true); }
	if (!bNames) return; Names.Sort([](const FName2& A, const FName2& B) { return A.S > B.S; }); TArray<FBox2D> Used; TMap<FString, FVector2D> Put; int32 Count = 0; for (const auto& N : Names) { if (Count > 70) break; const FVector2D* O = Put.Find(N.N); if (O && FVector2D::Distance(*O, N.P) < H * .45) continue; const FVector2D Half(N.N.Len() * Px * .27, Px * .7); const FBox2D B(N.P - Half, N.P + Half); if (Used.ContainsByPredicate([&](const FBox2D& U) { return U.Intersect(B); })) continue; Used.Add(B); Put.Add(N.N, N.P); Text(C, N.N, N.P - FVector2D(0, Px * .6), Px, FLinearColor(.93f, .95f, 1), true, false); Count++; }
	if (Guide && Metres > 1500) for (const auto& A : Guide->Areas) { if (A.Kind == 2 && Metres > 7000) continue; const FVector2D P = V.At(A.At); if (P.X > 0 && P.Y > 0 && P.X < W && P.Y < H) Text(C, A.Name, P, Px * 5 / 4, FLinearColor(.55f, .85f, 1), true); }
}
void ABakuHUD::PaintSmall(UCanvas* C, int32 W, int32 H)
{
	FView2 V; V.Scale = W / SmallWide; V.Turn = -SmallYaw; V.Mid = FVector2D(W / 2, H * .62); V.Eye = SmallAt; if (Map) { const FVector2D U = OnMap(SmallAt); const float R = SmallWide * 1.5f; const FVector2D Q(R / (Area.Max.X - Area.Min.X), R / (Area.Max.Y - Area.Min.Y)), S(R * V.Scale, R * V.Scale); const FVector2D A = U - Q / 2, F0(FMath::Clamp(-A.X / Q.X, 0., 1.), FMath::Clamp(-A.Y / Q.Y, 0., 1.)), F1(FMath::Clamp((1 - A.X) / Q.X, 0., 1.), FMath::Clamp((1 - A.Y) / Q.Y, 0., 1.)); if (F1.X > F0.X && F1.Y > F0.Y) { FCanvasTileItem T(V.Mid - S / 2 + F0 * S, Map->GetResource(), (F1 - F0) * S, A + F0 * Q, A + F1 * Q, FLinearColor(.16f, .19f, .23f)); T.Rotation = FRotator(0, FMath::RadiansToDegrees(V.Turn), 0); T.PivotPoint = (FVector2D(.5, .5) - F0) / (F1 - F0); C->DrawItem(T); } }
	Streets(C, V, W, H, SmallWide, false); if (auto* G = ABakuGuide::Get(this); G && G->bGoal) { FVector2D P = V.At(G->Goal); P.X = FMath::Clamp(P.X, 16., W - 16.); P.Y = FMath::Clamp(P.Y, 16., H - 16.); FCanvasTileItem T(P - FVector2D(9, 9), FVector2D(18, 18), FLinearColor(.75f, .2f, 1)); C->DrawItem(T); } Arrow(C, V.Mid, 0, 15, FLinearColor(1, .8f, .1f));
	const FVector2D N = FVector2D(W / 2, H / 2) + FVector2D(FMath::Sin(V.Turn), -FMath::Cos(V.Turn)) * W * .43; Text(C, TEXT("Ş"), N - FVector2D(0, 15), 30, FLinearColor(1, .35f, .3f), true);
}
void ABakuHUD::Mini(const FVector& At, float Yaw)
{
	const float K = Canvas->ClipY / 1080, S = 270 * K, X = 28 * K, Y = Canvas->ClipY - S - 84 * K; const float Now = GetWorld()->GetRealTimeSeconds(); if (Now > SmallNext) { SmallNext = Now + .05f; const auto* Car = Cast<ABakuCar>(GetOwningPawn()); const float Want = Car ? 300 + FMath::Abs(Car->SpeedKmh()) * 3.2f : 220; SmallWide = FMath::FInterpTo(SmallWide, Want, .05f, 1.5f); SmallAt = At; const FVector D = FRotator(0, Yaw, 0).Vector(); SmallYaw = FMath::Atan2(-D.X, D.Y); Small->UpdateResource(); }
	DrawRect(FLinearColor(0, 0, 0, .75f), X - 4 * K, Y - 4 * K, S + 8 * K, S + 66 * K); FCanvasTileItem T(FVector2D(X, Y), Small->GetResource(), FVector2D(S, S), FLinearColor::White); T.BlendMode = SE_BLEND_Opaque; Canvas->DrawItem(T);
	auto* G = ABakuGuide::Get(this); if (!G) return; const float KK = 1 / K; Text(Canvas, G->Street.IsEmpty() ? G->District : G->Street, FVector2D(X + 6 * K, Y + S + 4 * K), FMath::RoundToInt((G->Street.Len() > 26 ? 17 : 21) * K), FLinearColor::White, false); if (!G->Street.IsEmpty()) Text(Canvas, G->District, FVector2D(X + 6 * K, Y + S + 32 * K), FMath::RoundToInt(17 * K), FLinearColor(.55f, .8f, 1), false, false);
	if (G->bGoal) { const float W = 520 * K, PX = Canvas->ClipX / 2 - W / 2, PY = 34 * K; DrawRect(FLinearColor(.02f, .02f, .04f, .8f), PX, PY, W, 84 * K); TurnSign(PX + 44 * K, PY + 42 * K, 26 * K, G->Turn); Text(Canvas, G->Hint, FVector2D(PX + 92 * K, PY + 10 * K), FMath::RoundToInt((G->Hint.Len() > 34 ? 19 : 25) * K), FLinearColor::White, false); Text(Canvas, FString::Printf(TEXT("%s    %s"), *G->GoalName, G->Left > 1000 ? *FString::Printf(TEXT("%.1f km"), G->Left / 1000) : *FString::Printf(TEXT("%d m"), FMath::RoundToInt(G->Left))), FVector2D(PX + 92 * K, PY + 48 * K), FMath::RoundToInt(18 * K), FLinearColor(.8f, .6f, 1), false, false); }
	else if (G->Arrived > 0) Say(TEXT("Çatdın"), Canvas->ClipX * KK / 2, 50, 34, FLinearColor(.6f, 1, .6f, FMath::Min(1.f, G->Arrived)), true);
}
void ABakuHUD::TurnSign(float X, float Y, float S, int32 Turn)
{
	TArray<FCanvasUVTri> L; const FLinearColor C(.75f, .4f, 1); const FVector2D M(X, Y); if (Turn == 0) { Line(L, M + FVector2D(0, S), M - FVector2D(0, S * .3), S * .3f, C); Flush(Canvas, L); Arrow(Canvas, M - FVector2D(0, S * .5), 0, S * .5f, C); return; } if (Turn == 2) { Line(L, M + FVector2D(S * .6, S), M + FVector2D(S * .6, -S * .7), S * .3f, C); Line(L, M + FVector2D(S * .6, -S * .7), M + FVector2D(-S * .5, -S * .7), S * .3f, C); Line(L, M + FVector2D(-S * .5, -S * .7), M + FVector2D(-S * .5, S * .2), S * .3f, C); Flush(Canvas, L); Arrow(Canvas, M + FVector2D(-S * .5, S * .4), UE_PI, S * .5f, C); return; }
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
void ABakuHUD::Full(const FVector& At, float Yaw)
{
	Bound(); const float K = Canvas->ClipY / 1080, W = Canvas->ClipX, H = Canvas->ClipY; FView2 V; V.Scale = W / Wide; V.Mid = FVector2D(W / 2, H / 2); V.Eye = Centre; DrawRect(FLinearColor(.004f, .005f, .008f), 0, 0, W, H);
	{
		const FVector2D U = OnMap(Centre), R(Wide / (Area.Max.X - Area.Min.X), Wide * H / W / (Area.Max.Y - Area.Min.Y)), A = U - R / 2, U0(FMath::Clamp(A.X, 0., 1.), FMath::Clamp(A.Y, 0., 1.)), U1(FMath::Clamp(A.X + R.X, 0., 1.), FMath::Clamp(A.Y + R.Y, 0., 1.)); auto Px = [&](const FVector2D& Q) { return FVector2D((Q.X - A.X) / R.X * W, (Q.Y - A.Y) / R.Y * H); }; const FVector2D P0 = Px(U0), P1 = Px(U1);
		if (Map && P1.X > P0.X && P1.Y > P0.Y) { FCanvasTileItem T(P0, Map->GetResource(), P1 - P0, U0, U1, FLinearColor(.34f, .38f, .44f)); T.BlendMode = SE_BLEND_Opaque; Canvas->DrawItem(T); }
	}
	Streets(Canvas, V, W, H, Wide, true);
	{
		// xəritənin çərçivəsi: haradan başlayıb harada bitdiyi görünür
		const FVector2D L0 = V.At(Baku::ToWorld(Area.Min.X, 0, Area.Max.Y)), L1 = V.At(Baku::ToWorld(Area.Max.X, 0, Area.Min.Y)), S0(FMath::Clamp(L0.X, 0., (double)W), FMath::Clamp(L0.Y, 0., (double)H)), S1(FMath::Clamp(L1.X, 0., (double)W), FMath::Clamp(L1.Y, 0., (double)H)); const FLinearColor Edge(.95f, .72f, .2f); const float Thick = 4 * K; const int32 Small2 = FMath::RoundToInt(13 * K); const FString End = TEXT("Xəritənin sonu");
		if (L0.X >= 0) { DrawRect(Edge, L0.X - Thick, S0.Y - Thick, Thick, S1.Y - S0.Y + 2 * Thick); Text(Canvas, End, FVector2D(L0.X - 50 * K, (S0.Y + S1.Y) / 2 - 9 * K), Small2, Edge, true, false); } if (L1.X <= W) { DrawRect(Edge, L1.X, S0.Y - Thick, Thick, S1.Y - S0.Y + 2 * Thick); Text(Canvas, End, FVector2D(L1.X + 50 * K, (S0.Y + S1.Y) / 2 - 9 * K), Small2, Edge, true, false); }
		if (L0.Y >= 0) { DrawRect(Edge, S0.X, L0.Y - Thick, S1.X - S0.X, Thick); Text(Canvas, End, FVector2D((S0.X + S1.X) / 2, L0.Y - 28 * K), Small2, Edge, true, false); } if (L1.Y <= H) { DrawRect(Edge, S0.X, L1.Y, S1.X - S0.X, Thick); Text(Canvas, End, FVector2D((S0.X + S1.X) / 2, L1.Y + 8 * K), Small2, Edge, true, false); }
	}
	auto Spot = [&](const FVector& P, const FLinearColor& Q, float S) { const FVector2D A = V.At(P); if (A.X > 0 && A.Y > 0 && A.X < W && A.Y < H) DrawRect(Q, A.X - S * K / 2, A.Y - S * K / 2, S * K, S * K); }; if (Wide < 5200) for (const auto& F : Baku::City().Fronts) { if (F.bHome) break; const bool bBig = F.Brand == TEXT("bravo"); if (!F.Brand.IsEmpty() || F.Kind == TEXT("hotel")) { Spot(F.At, bBig ? FLinearColor(.05f, .7f, .15f) : F.Kind == TEXT("hotel") ? FLinearColor(.95f, .65f, .2f) : FLinearColor(.95f, .3f, .25f), bBig ? 9 : 6); if (Wide < 900) Text(Canvas, F.Text, V.At(F.At) + FVector2D(0, 5 * K), FMath::RoundToInt(15 * K), FLinearColor(1, .85f, .7f), true, false); } }
	for (const auto& P : Baku::City().Places) if (Wide > 700 && Wide < 20000) { Spot(P.At, FLinearColor(1, .85f, .3f), 9); if (Wide < 9000) Text(Canvas, P.Name, V.At(P.At) + FVector2D(0, 7 * K), FMath::RoundToInt(17 * K), FLinearColor(1, .85f, .4f), true); }
	auto* G = ABakuGuide::Get(this); if (G && G->bGoal) Spot(G->Goal, FLinearColor(.8f, .25f, 1), 20); { const FVector D = FRotator(0, Yaw, 0).Vector(); Arrow(Canvas, V.At(At), FMath::Atan2(-D.X, D.Y), 14 * K, FLinearColor(1, .82f, .1f)); }
	DrawRect(FLinearColor(0, 0, 0, .78f), 0, H - 52 * K, W, 52 * K); Say(TEXT("Sol düymə: yol çək    Sağ düymə: yolu sil    Təkər: yaxın / uzaq    Sürüşdür və ya WASD    F: axtar    C: mənim yerim    M: bağla"), W / K / 2, 1038, 19, FLinearColor(.9f, .9f, .9f), true, false); if (G && !G->Street.IsEmpty()) { DrawRect(FLinearColor(0, 0, 0, .7f), 24 * K, 22 * K, 620 * K, 74 * K); Say(G->Street, 40, 28, 26, FLinearColor::White); Say(G->District, 40, 62, 19, FLinearColor(.55f, .8f, 1), false, false); }
	if (bSearch) { const float SX = W / 2 - 360 * K, SY = 120 * K; DrawRect(FLinearColor(.02f, .025f, .04f, .95f), SX, SY, 720 * K, (72 + 42 * FMath::Max(1, Hits.Num())) * K); Say(Typed + (FMath::Fmod(FApp::GetCurrentTime(), 1.) < .5 ? TEXT("|") : TEXT("")), (SX + 20 * K) / K, 132, 30, FLinearColor(1, .85f, .3f)); if (!Hits.Num()) Say(Typed.Len() < 2 ? TEXT("Küçə, metro, rayon və ya mağaza yaz: nizami, genclik, bravo") : TEXT("Tapılmadı"), (SX + 20 * K) / K, 188, 21, FLinearColor(.7f, .7f, .7f), false, false); for (int32 I = 0; I < Hits.Num(); I++) { Say(Hits[I].Name, (SX + 20 * K) / K, 186 + I * 42, 24, I == Pick ? FLinearColor(1, .8f, .15f) : FLinearColor::White, false, I == Pick); Say(FString::Printf(TEXT("%s  %.1f km"), *Hits[I].Kind, FVector::Dist2D(Hits[I].At, At) / 1e5), (SX + 520 * K) / K, 190 + I * 42, 18, FLinearColor(.6f, .7f, .8f), false, false); } }
}
// Spidometr: xarici şkala sürət, daxili zolaq mühərrikin dövrləri. Hamısı kətanda çəkilir, tekstura tələb etmir.
void ABakuHUD::Dial(const ABakuCar& Car, float X, float Y)
{
	const float K = Canvas->ClipY / 1080, Kmh = FMath::Abs(Car.SpeedKmh()), Top = 240, R = 148; const FVector2D M(X * K, Y * K);
	auto At = [&](float Share, float Far) { const float A = FMath::DegreesToRadians(135 + 270 * Share); return M + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Far * K; }; auto Stroke = [&](FVector2D A, FVector2D B, const FLinearColor& C, float Thick) { FCanvasLineItem L(A, B); L.SetColor(C); L.LineThickness = Thick * K; L.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(L); };
	auto Arc = [&](float From, float To, float Far, const FLinearColor& C, float Thick) { const int32 N = FMath::Max(2, FMath::CeilToInt((To - From) * 54)); for (int32 I = 0; I < N; I++) Stroke(At(FMath::Lerp(From, To, I / float(N)), Far), At(FMath::Lerp(From, To, (I + 1) / float(N)), Far), C, Thick); };
	// qaranlıq arxa fon: yazı işıqlı küçədə də oxunur
	for (int32 I = 0; I < 40; I++) { const float A = I * UE_TWO_PI / 40, B = (I + 1) * UE_TWO_PI / 40; FCanvasTriangleItem T(M, M + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (R + 16) * K, M + FVector2D(FMath::Cos(B), FMath::Sin(B)) * (R + 16) * K, GWhiteTexture); T.SetColor(FLinearColor(.006f, .008f, .014f, .62f)); T.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(T); }
	Arc(0, 1, R, FLinearColor(1, 1, 1, .22f), 2); for (int32 V = 0; V <= int32(Top); V += 10) { const bool bBig = V % 40 == 0; const float S = V / Top; Stroke(At(S, R), At(S, R - (bBig ? 17 : 8)), V <= Kmh ? FLinearColor(1, .82f, .3f) : FLinearColor(.8f, .84f, .9f, .75f), bBig ? 3 : 1.6f); if (bBig) { const FVector2D P = At(S, R - 34) / K; Say(FString::FromInt(V), P.X, P.Y - 10, 15, FLinearColor(.85f, .88f, .93f), true, false); } }
	const float Rev = FMath::Clamp(Car.RpmNow() / 6500, 0.f, 1.f); Arc(0, 1, 88, FLinearColor(1, 1, 1, .12f), 7); Arc(.88f, 1, 88, FLinearColor(.9f, .1f, .08f, .5f), 7); if (Rev > .01f) Arc(0, Rev, 88, Rev > .88f ? FLinearColor(1, .16f, .1f) : FLinearColor(.25f, .72f, 1), 7);
	const float S = FMath::Clamp(Kmh / Top, 0.f, 1.02f); Stroke(At(S, 98), At(S, R - 3), FLinearColor(1, .2f, .12f), 4.5f);
	Say(FString::FromInt(FMath::RoundToInt(Kmh)), X, Y - 50, 58, FLinearColor::White, true); Say(TEXT("km/saat"), X, Y + 14, 15, FLinearColor(.75f, .78f, .84f), true, false); Say(Car.GearNow() ? FString::FromInt(Car.GearNow()) : TEXT("R"), X, Y + 38, 34, FLinearColor(1, .8f, .35f), true);
	if (Car.Handbrake()) Say(TEXT("(P)"), X - 46, Y + 92, 20, FLinearColor(1, .2f, .15f), true); if (Car.Abs()) Say(TEXT("ABS"), X + 46, Y + 94, 17, FLinearColor(1, .7f, .1f), true); Say(Car.ModelName(), X, Y + 120, 17, FLinearColor(.85f, .88f, .93f), true, false);
}
void ABakuHUD::DrawHUD()
{
	Super::DrawHUD(); APlayerController* PC = GetOwningPlayerController(); APawn* P = PC ? PC->GetPawn() : nullptr; if (!P || (PC->GetViewTarget()->IsA(ACameraActor::StaticClass()) && !FParse::Param(FCommandLine::Get(), TEXT("BakuShowMap")))) return; const float K = Canvas->ClipY / 1080, W = Canvas->ClipX / K; const FVector At = P->GetActorLocation(); const auto* Walker = Cast<ABakuWalker>(P); const auto* Car = Cast<ABakuCar>(P); const float Yaw = Car ? Car->GetActorRotation().Yaw : PC->GetControlRotation().Yaw;
	if (auto* B = Cast<ABakuController>(PC); B && B->bMenu) { DrawRect(FLinearColor(0, 0, 0, .72f), 0, 0, Canvas->ClipX, Canvas->ClipY); Say(TEXT("BAKI"), 140, 70, 72, FLinearColor::White); const auto L = B->Rows(); const int32 First = FMath::Clamp(B->Row - 12, 0, FMath::Max(0, L.Num() - 22)); for (int32 I = First; I < FMath::Min(L.Num(), First + 22); I++) Say(L[I], 150, 190 + (I - First) * 37, 25, I == B->Row ? FLinearColor(1, .8f, .15f) : FLinearColor(.86f, .86f, .86f), false, I == B->Row); Say(TEXT("Oxlar: seçim    Enter: təsdiq    Esc: davam"), 150, 1030, 18, FLinearColor(.7f, .7f, .7f), false, false); Say(TEXT("Xəritə © OpenStreetMap contributors (ODbL). Bina hündürlükləri: 3D-GloBFP, CC BY 4.0. Maşınlar: CC BY 4.0, VehicleCredits.txt. İnsanlar: Microsoft Rocketbox, MIT."), W / 2 + 120, 1050, 13, FLinearColor(.55f, .55f, .55f), true, false); return; }
	// -BakuMapTest: presses M like a finger does, twice, and says what happened
	{ static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("BakuMapTest")); static double T0 = 0; static int32 Nth = 0; if (bTest) { const double T = FApp::GetCurrentTime(); if (!T0) T0 = T; const double S = T - T0; auto Key = [PC](EInputEvent E) { FInputKeyEventArgs A = FInputKeyEventArgs::CreateSimulated(EKeys::M, E, E == IE_Pressed ? 1.f : 0.f); PC->InputKey(A); }; const double At2[] = { 10, 10.12, 11, 11.5, 11.62, 12.5 }; if (Nth < 6 && S > At2[Nth]) { if (Nth == 0 || Nth == 3) Key(IE_Pressed); else if (Nth == 1 || Nth == 4) Key(IE_Released); else UE_LOG(LogTemp, Display, TEXT("BAKU M key: map is %s, game %s"), bMap ? TEXT("OPEN") : TEXT("closed"), GetWorld()->IsPaused() ? TEXT("paused") : TEXT("running")); if (++Nth == 6) FPlatformMisc::RequestExit(false); } } }
	if (bMap) { Keys(At); if (bMap) { Full(At, Yaw); return; } } Mini(At, Yaw);
	if (Walker && At.Z < 60000) if (auto* Bus = ABakuBuses::Get(this)) { static float Ask2 = 0; static FString Stop; static TArray<TPair<FString, int32>> Next; static bool bAt = false; const float T = GetWorld()->GetRealTimeSeconds(); if (T > Ask2 || T < Ask2 - 2) { Ask2 = T + .5f; bAt = Bus->Arrivals(At, Stop, Next); }
		if (bAt) { const int32 N = FMath::Min(8, Next.Num()); const float X = W - 560, Y = 90; DrawRect(FLinearColor(.01f, .015f, .03f, .82f), X * K, Y * K, 530 * K, (84 + 34 * FMath::Max(1, N)) * K); const int32 C = int32(Bus->Clock()); Say(Stop, X + 18, Y + 10, 22, FLinearColor::White); Say(FString::Printf(TEXT("Avtobus dayanacağı   %02d:%02d"), C / 3600, C / 60 % 60), X + 18, Y + 42, 16, FLinearColor(.55f, .8f, 1), false, false); if (!N) Say(TEXT("Bu saatda avtobus yoxdur"), X + 18, Y + 78, 18, FLinearColor(.8f, .8f, .8f), false, false); for (int32 I = 0; I < N; I++) { Say(Next[I].Key, X + 18, Y + 76 + I * 34, 19, FLinearColor(1, .62f, .1f), false); Say(Next[I].Value < 45 ? FString(TEXT("gəlir")) : FString::Printf(TEXT("%d dəq"), FMath::Max(1, FMath::RoundToInt(Next[I].Value / 60.f))), X + 440, Y + 76 + I * 34, 19, FLinearColor::White, false); } } }
	if (const auto* Mt = ABakuMetro::Get(this); Mt && !Mt->News.IsEmpty()) { DrawRect(FLinearColor(0, 0, 0, .55f), Canvas->ClipX / 2 - 420 * K, 168 * K, 840 * K, 62 * K); Say(Mt->News, W / 2, 178, 32, FLinearColor::White, true); }
	if (Walker && !Walker->Prompt.IsEmpty()) Say(Walker->Prompt, W / 2, 900, 26, FLinearColor::White, true); if (Car) Dial(*Car, W - 178, 884);
	Hello -= GetWorld()->GetDeltaSeconds(); if (Hello > 0) Say(TEXT("WASD hərəkət    Shift qaçış    E maşın / qapı    V görünüş    N gecə    M xəritə və GPS    R yola qayıt   H siqnal    Esc menyu"), W / 2, 134, 20, FLinearColor(1, 1, 1, FMath::Clamp(Hello, 0.f, 1.f)), true, false);
}
