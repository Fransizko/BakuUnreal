namespace CenterDetail
{
#include "CenterSurvey.inl"
// Əsas yol dirəkləri əvvəlki mövqelərində qalır.
static void Lanterns(AActor* Owner,TArray<FTransform>& Poles,TArray<TWeakObjectPtr<UPrimitiveComponent>>& Parts)
{
    static constexpr double Detail[][8]={
#include "CoreLantern.inl"
    };
    TArray<FTransform> Local;
    for (const auto& T : Poles)
        if (Baku::CoreLamp(T.GetLocation())) Local.Add(T);
    if(Local.IsEmpty()) return;
    const TCHAR* Shapes[]={TEXT("Cylinder"),TEXT("Sphere"),TEXT("Cube"),TEXT("Cube"),TEXT("Cone")};
    UStaticMesh* Assets[5];
    for(int K=0;K<5;++K)
    {
        Assets[K]=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Shapes[K],Shapes[K]));
        if(!Assets[K]) return;
    }
    auto* Iron=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/MI_trim.MI_trim"));
    auto* Light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/MI_lampHead.MI_lampHead"));
    if(!Iron || !Light) return;
    Poles.RemoveAll([](const FTransform& T){return Baku::CoreLamp(T.GetLocation());});
    for(int K=0;K<5;++K)
    {
        TArray<FTransform> Instances;
        for(const auto& V:Detail)
        {
            if(int(V[0])!=K)continue;
            const FTransform Piece(FRotator(V[7],0,0),FVector(V[1],V[2],V[3]),FVector(V[4],V[5],V[6])*.01);
            for(const auto& T:Local) Instances.Add(Piece*T);
        }
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetStaticMesh(Assets[K]);
        Mesh->SetMaterial(0,K==3 ? Light : Iron);
        Mesh->SetCollisionEnabled(K==0 ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(K==0 || K==2);
        Mesh->SetCullDistances(0,K==0||K==3 ? 49000 : 29500);
        Mesh->AddInstances(Instances,false,true,false);
        Mesh->RegisterComponent();
        Parts.Add(Mesh);
    }
    UE_LOG(LogTemp,Display,TEXT("BAKU merkez fener %d"),Local.Num());
}


// Oturacaqlar, dayanacaqlar və əsas yol işıqları ilkin modelin çevrilməsini saxlayır.
static void Furniture(AActor* Owner,const FString& Name,const TArray<FTransform>& Props,TArray<TWeakObjectPtr<UPrimitiveComponent>>& Parts)
{
    const int Kind=Name==TEXT("bench")?0:Name==TEXT("shelter")?1:Name==TEXT("lamp")?2:-1;
    if(Kind<0 || Props.IsEmpty()) return;
    static constexpr double Pieces[][8]={
#include "UrbanFurniture.inl"
    };
    TArray<FTransform> Batch[3];
    for(const auto& T:Props)
    {
        if(!Baku::Urban(T.GetLocation())) continue;
        for(const auto& R:Pieces)
        {
            if(int(R[0])!=Kind) continue;
            const FTransform Local(FQuat::Identity,FVector(R[2],R[3],R[4]),FVector(R[5],R[6],R[7])*.01);
            Batch[int(R[1])].Add(Local*T);
        }
    }
    static const TCHAR* Names[]={TEXT("trim"),TEXT("wood"),TEXT("white")};
    for(int K=0;K<3;++K)
    {
        if(Batch[K].IsEmpty()) continue;
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/MI_%s.MI_%s"),Names[K],Names[K]));
        if(!Cube || !Mat) continue;
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetMaterial(0,Mat);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCullDistances(0,Kind==0?6600:11500);
        Mesh->AddInstances(Batch[K],false,true,false);
        Mesh->RegisterComponent();
        Parts.Add(Mesh);
    }
}

static void Place(AActor* Owner, FIntPoint Block, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Parts)
{
    const bool Survey=Block.X>=-3 && Block.X<=3 && Block.Y>=-2 && Block.Y<=3;
    if (!Survey && (Block.X < -12 || Block.X > 27 || Block.Y < -10 || Block.Y > 16)) return;
    enum { Limestone, Coping, Metal, Ivory, Cloth, Slate, Rib, Mullion, Bronze, Timber, Count };
    TArray<FTransform> Batch[Count];
    auto Beam = [&](int Material, FVector A, FVector B, double Width, double Height)
    {
        const FVector D = B-A;
        Batch[Material].Emplace(D.Rotation().Quaternion(), (A+B)*.5, FVector(D.Size()*.01, Width, Height));
    };
    // Layihədə olan iki ticarət mərkəzinin səthləri ilə üst-üstə düşən profillər.
    if ((Block.X==-1 && Block.Y==-2) || (Block.X>=1 && Block.X<=2 && Block.Y>=0 && Block.Y<=1))
    {
        static constexpr double Profiles[][7]={
#include "UrbanGlazing.inl"
        };
        for(const auto& R:Profiles)
        {
            const FVector A=Baku::ToWorld(R[1],R[3],R[2]), B=Baku::ToWorld(R[4],R[6],R[5]);
            if(Baku::BlockOf((A+B)*.5)!=Block) continue;
            const int Style=int(R[0]);
            const double Width=Style==0?.09:Style==1?.115:.062;
            Beam(Rib+Style,A,B,Width,Width);
        }
    }
    if(Block.X>=-2 && Block.X<=0 && Block.Y>=-1 && Block.Y<=0)
    {
        static constexpr double Roofs[][6]={
#include "UrbanCoping.inl"
        };
        for(const auto& R:Roofs)
        {
            const FVector A=Baku::ToWorld(R[0],R[2],R[1]), B=Baku::ToWorld(R[3],R[5],R[4]);
            if(Baku::BlockOf((A+B)*.5)!=Block) continue;
            Beam(Limestone,A+FVector(0,0,9),B+FVector(0,0,9),.226,.21);
            Beam(Coping,A+FVector(0,0,22),B+FVector(0,0,22),.303,.058);
            Beam(Limestone,A-FVector(0,0,15),B-FVector(0,0,15),.258,.092);
        }
    }
    // Foto ilə tutuşdurulan binalarda kəsiklər yerli torun üçbucaqlarından gəlir.
    if(Survey)
    {
        static constexpr double Details[][13]={
#include "AddressParts.inl"
        };
        for(const auto& D:Details)
        {
            const FVector Base=Baku::ToWorld(D[2],D[4],D[3]);
            if(Baku::BlockOf(Base)!=Block) continue;
            const FVector Out(-D[5],D[6],0), Along(Out.Y,-Out.X,0);
            const double W=D[7]*100., H=D[8]*100., Half=W*.5;
            auto Pt=[&](double X,double Z,double Y){return Base+Along*X+Out*Y+FVector(0,0,Z);};
            auto Rod=[&](int Mat,double X,double Z,double U,double V,double Y,double T)
            {
                Beam(Mat,Pt(X,Z,Y),Pt(U,V,Y),T*.01,T*.01);
            };
            if(D[1]==0)
            {
                const int Frame=(D[0]==2347893 || D[0]==133880999 || D[0]==175963917 || D[0]==176305750)?Ivory:Metal;
                const int Panes=int(D[10]);
                for(int K=1;K<Panes;++K)
                {
                    const double X=W*K/Panes-Half;
                    Rod(Frame,X,0,X,H,3.8,4.8);
                }
                if(D[11]>0)
                    Rod(Frame,-Half,H*(1.-D[11]),Half,H*(1.-D[11]),4,4.6);
                if(D[0]==133880999 && H>245.)
                    for(int K=1;K<9;++K) Rod(Ivory,W*K/9.-Half,0,W*K/9.-Half,H,12,1.7);
            }
            else if(D[1]==1)
            {
                const int Style=int(D[9]);
                const int N=FMath::Max(2,FMath::RoundToInt(W/(Style==2?49.:83.)));
                Rod(Metal,-Half,9,Half,9,2,3.8);
                Rod(Metal,-Half,88,Half,88,2,2.8);
                for(int J=0;J<=N;++J)
                {
                    const double X=W*J/N-Half;
                    Rod(Metal,X,0,X,100,2,3.8);
                    if(!J) continue;
                    const double Pitch=W/N;
                    if(Style==2)
                    {
                        for(int S:{-1,1})
                        {
                            const double Mid=X-Pitch*.5, Tip=Mid+S*Pitch*.44;
                            Rod(Metal,Mid,10,Tip,48,3,1.7);
                            Rod(Metal,Tip,48,Mid,88,3,1.7);
                        }
                    }
                    else if(Style==1)
                        for(int K=1;K<5;++K) Rod(Metal,X-Pitch*K/5.,9,X-Pitch*K/5.,88,2,1.6);
                }
                if(Style==3) for(int J=1;J<=5;++J) Rod(Metal,-Half,10+J*13,Half,10+J*13,3,2.7);
            }
            else
            {
                // Şüşəbəndin ağac panelləri və yuxarı tağları.
                const int Wood=D[12]==3?Ivory:Timber;
                const int N=FMath::Max(2,FMath::RoundToInt(W/79.));
                const double Pitch=(W-8.)/N;
                for(double Z:{7.,81.,93.}) Rod(Wood,-Half,Z,Half,Z,4,6);
                for(int J=0;J<N;++J)
                {
                    const double L=-Half+4+Pitch*J,R=L+Pitch,Mid=(L+R)*.5;
                    for(double X:{L+6.,R-6.}) Rod(Wood,X,15,X,73,3,3);
                    for(double Z:{15.,73.}) Rod(Wood,L+6,Z,R-6,Z,3,3);
                    if(D[0]==2347893)
                    {
                        for(int K=0;K<8;++K)
                        {
                            auto Arch=[&](int A){return Pt(Mid-Pitch*.47*FMath::Cos(UE_PI*A/8.),276.+14.*FMath::Sin(UE_PI*A/8.),6.);};
                            Beam(Wood,Arch(K),Arch(K+1),.038,.038);
                        }
                    }
                }
            }
        }
    }
    const int Cell=(Block.X+3)*6+Block.Y+2;
    for (int I=Survey ? Starts[Cell] : 0, Last=Survey ? Starts[Cell+1] : 0; I<Last; ++I)
    {
        const auto& E=Edges[I];
        const FVector A = Baku::ToWorld(E[1], E[3], E[2]), B = Baku::ToWorld(E[4], E[6], E[5]);
        const bool Sea = E[0] == 2;
        const int N = FMath::Max(1,FMath::RoundToInt((B-A).Size() / (Sea ? 185. : 120.)));
        const FVector Step = (B-A)/N, Gap = Step.GetSafeNormal() * (Sea ? .9 : .45);
        for (int K=0; K<N; ++K)
        {
            const FVector P = A+K*Step, Q = P+Step;
            if (Sea)
            {
                Beam(Coping, P+Gap, Q-Gap, .64, .24);
                const FVector Drip(0,0,13);
                Beam(Limestone, P+Gap+Drip, Q-Gap+Drip, .69, .052);
            }
            else
            {
                const FVector Rise(0,0,-6);
                Beam(Coping, P+Gap+Rise, Q-Gap+Rise, .16, .136);
            }
        }
        if (FMath::Abs(E[0])==1)
        {
            const FVector Axis=(B-A).GetSafeNormal2D();
            const FVector Offset=FVector(-Axis.Y,Axis.X,0)*E[0]*34.;
            const FVector Start=A+Offset, End=B+Offset;
            for (double H : {15.,77.,86.})
                Beam(Metal,Start+FVector(0,0,H),End+FVector(0,0,H),.044,.037);
            const int Panels=FMath::Max(1,FMath::RoundToInt((End-Start).Size()/205.));
            for (int J=0;J<=Panels*9;++J)
            {
                const FVector P=FMath::Lerp(Start,End,double(J)/(Panels*9));
                if (J%9==0)
                {
                    Beam(Metal,P-FVector(0,0,6),P+FVector(0,0,94),.068,.068);
                    Beam(Metal,P+FVector(0,0,89),P+FVector(0,0,92),.104,.104);
                }
                else Beam(Metal,P+FVector(0,0,15),P+FVector(0,0,77),.021,.021);
            }
        }
    }
    // Şüşənin üst xətti boyunca zolaqlı parça və iki yan dayaq.
    static constexpr double Fronts[][6]={
#include "CoreShops.inl"
    };
    for(const auto& R:Fronts)
    {
        const FVector At=Baku::ToWorld(R[0],R[1],R[2]);
        if (Baku::BlockOf(At)!=Block) continue;
        const FVector Out=FVector(-R[3],R[4],0).GetSafeNormal();
        const FVector Side(-Out.Y,Out.X,0), Up(0,0,1);
        const double Width=R[5]*100.;
        const int Sections=FMath::Max(1,FMath::CeilToInt(Width/410.));
        for(int S=0; S<Sections; ++S)
        {
            const double Span=Width/Sections-7.;
            const FVector Root=At+Side*((S+.5)*Width/Sections-Width*.5)-Out*8.;
            const FVector Lip=Root+Out*96.-Up*32.;
            const int Stripes=2*FMath::RoundToInt(Span/72.)+1;
            const double Stripe=Span/Stripes;
            for(int Q=0; Q<Stripes; ++Q)
            {
                const FVector Shift=Side*((Q+.5)*Stripe-Span*.5);
                const bool Historic=Baku::CoreLamp(At);
                const int Fabric=Historic || FMath::FloorToInt(FMath::Abs(R[0]))%3==0 ? Cloth : Slate;
                const int Material=Q%2 && (Historic || Sections==1) ? Ivory : Fabric;
                Beam(Material,Root+Shift,Lip+Shift,Stripe*.01,.035);
                Beam(Material,Lip+Shift-Up*5.-Side*Stripe*.5,Lip+Shift-Up*5.+Side*Stripe*.5,.028,.115);
            }
            for(int End : {-1,1})
            {
                const FVector Shift=Side*(End*(Span*.5-3.));
                Beam(Metal,Root+Shift-Up*46.,Lip+Shift-Up*3.,.028,.035);
            }
            Beam(Metal,Lip-Side*Span*.5-Up*3.,Lip+Side*Span*.5-Up*3.,.044,.035);
        }
    }
    const TCHAR* Names[] = { TEXT("sandstone"), TEXT("concrete"), TEXT("trim"), TEXT("white"), TEXT("roofRed"), TEXT("dark"), TEXT("concrete"), TEXT("metal"), TEXT("copper"), TEXT("wood") };
    for(int M=0; M<Count; ++M)
    {
        if(Batch[M].IsEmpty()) continue;
        UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/MI_%s.MI_%s"),Names[M],Names[M]));
        if(!Cube || !Mat) continue;
        auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetMaterial(0,Mat);
        Mesh->SetCastShadow(M==Limestone || M==Cloth || M==Ivory || M==Slate);
        Mesh->SetCullDistances(0,M>=Rib ? 36000 : M==Coping ? 22000 : 13500);
        Mesh->AddInstances(Batch[M],false,true,false);
        Mesh->RegisterComponent();
        Parts.Add(Mesh);
    }
}
}
