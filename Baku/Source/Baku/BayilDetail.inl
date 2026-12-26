// Included by BakuWorld.cpp. Detail components share the lifetime of the local trim.
namespace BayilDetail
{
#include "BayilSurvey.inl"

static void Place(AActor* Owner, FIntPoint Block, TArray<TWeakObjectPtr<UPrimitiveComponent>>& Parts)
{
    if (Block.X < -3 || Block.X > 1 || Block.Y < -9 || Block.Y > -4) return;
    enum { Limestone, Coping, Bronze, Metal, Count };
    TArray<FTransform> Batch[Count];
    auto Beam = [&](int Material, FVector A, FVector B, double Width, double Height)
    {
        const FVector D = B-A;
        Batch[Material].Emplace(D.Rotation().Quaternion(), (A+B)*.5, FVector(D.Size()*.01, Width, Height));
    };
    for (const auto& E : Edges)
    {
        const FVector A = Baku::ToWorld(E[1], E[3], E[2]), B = Baku::ToWorld(E[4], E[6], E[5]);
        if (Baku::BlockOf((A+B)*.5) != Block) continue;
        const bool Sea = E[0] > 0;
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
    }
    for (const auto& F : Fronts)
    {
        const int Id = int(F[0]);
        const FVector O = Baku::ToWorld(F[3],0,F[4]), D = Baku::ToWorld(F[1],0,F[2])-O;
        if (Baku::BlockOf(O+D*.5) != Block) continue;
        const double L = D.Size()*.01;
        const FVector U = D.GetSafeNormal(), V(-U.Y,U.X,0);
        auto Point = [&](double X,double Depth,double H) { return O+100.*(X*U+Depth*V+FVector(0,0,H)); };
        auto Sash = [&](double X,double H,double W,double Top,double Face,int Seed)
        {
            // Joinery sits beyond the glazing but inside the original stone reveals.
            const int Panes = W>2.65 ? 3 : 2;
            for(int J=0; J<Panes; ++J)
            {
                const double A = X-W*.5+W*J/Panes, B = A+W/Panes;
                const double Z = H+(Top-H)*.45;
                Beam(Bronze, Point(A+.045,Face+.111,Z),Point(B-.045,Face+.111,Z),.04,.034);
                if ((Seed+J)%3 == 0)
                {
                    const double End = Top-.54, Start = FMath::Lerp(Z,End,.36);
                    for (int K=0; K<4; ++K)
                    {
                        const double Y = FMath::Lerp(Start,End,K/3.);
                        Beam(Limestone, Point(A+.06,Face+.102,Y),Point(B-.06,Face+.102,Y),.018,.046);
                    }
                }
            }
            Beam(Bronze, Point(X,Face+.118,H+.05),Point(X,Face+.118,Top-.04),.046,.05);
            Beam(Coping,Point(X-W*.5-.18,Face+.307,H-.065),Point(X+W*.5+.18,Face+.307,H-.065),.072,.055);
        };
        const double Storey = (F[6]-F[5]-3.8)/4.;
        if (Id==2 || Id==5)
        {
            for(int Side : {-1,1}) for(int J=0;J<3;++J) for(int K=0;K<4;++K)
            {
                const double X=L*(.5+Side*(.126+(J+.5)*.374/3)), H=F[5]+.57+K*Storey*1.2;
                Sash(X,H,1.84,H+2.35,.22,J+K+Id);
            }
            continue;
        }
        const int N = Id==7 ? 11 : Id==8 ? 5 : Id==9 ? 7 : 9;
        for (int J=0;J<N;++J)
        {
            const double X=L*(J+.5)/N, W=FMath::Min(Id==9 ? 2.77 : 1.83,L*.53/N);
            const bool Curve=Id==8 ? J==0||J==3 : Id==7 ? J==1||J==3||J==8 : J==2||J==4||J==7;
            for(int K=0;K<4;++K)
            {
                const double H=F[5]+3.8+K*Storey;
                Sash(X,H+(Curve && K>0 ? .11 : .36),W,H+Storey-.43,.18,K*7+J+Id);
                if(!Curve || !K || (Id==9 && K!=3)) continue;
                const double Span=W+(Id==9 ? .59 : .38);
                auto Rail = [&](double T,double Y) {
                    return Point(X+Span*(T-.5),(Id==9 ? .75 : .72)+.58*FMath::Sin(UE_DOUBLE_PI*T)-.022,H+.125+Y);
                };
                for(int I=0; I<14; ++I)
                    Beam(Metal,Rail(I/14.,I%2 ? .66 : .29),Rail((I+1)/14.,I%2 ? .29 : .66),.022,.022);
            }
        }
    }
    const TCHAR* Names[] = { TEXT("bayilStone"), TEXT("concrete"), TEXT("bayilBronze"), TEXT("trim") };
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
        Mesh->SetCastShadow(M==Limestone);
        Mesh->SetCullDistances(0,M==Coping ? 22000 : 13500);
        Mesh->AddInstances(Batch[M],false,true,false);
        Mesh->RegisterComponent();
        Parts.Add(Mesh);
    }
}
}
