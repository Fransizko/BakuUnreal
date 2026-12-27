// Yalnız yaxınlıqdakı hüceyrələri yaddaşa alır. Ölçülər metrlə, bucaqlar radianladır.
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"

struct FBakuStreetDetail
{
    struct FRange { int32 Offset, Count; };
    struct FRecord { float East, North, Base; int16 Angle; uint16 Width; int16 Height; uint16 Kind; };
    static_assert(sizeof(FRecord)==20);
    using FParts = TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>;
    TMap<FIntPoint,FRange> Index;
    TMap<FIntPoint,FParts> Live;
    TUniquePtr<FArchive> File;

    FBakuStreetDetail()
    {
        File.Reset(IFileManager::Get().CreateFileReader(*(FPaths::ProjectContentDir()/TEXT("BakuData/streetDetail.bin"))));
        if (!File || File->TotalSize()<8) return;
        uint32 Magic=0, Count=0;
        *File << Magic << Count;
        const int64 Start=8+16LL*Count;
        if ((Magic!=0x31444b42 && Magic!=0x32444b42) || Count>500000 || Start>File->TotalSize()) return;
        Index.Reserve(Count);
        for (uint32 I=0; I<Count; ++I)
        {
            FIntPoint Key{};
            FRange R{};
            *File << Key.X << Key.Y << R.Offset << R.Count;
            if (File->IsError() || R.Count<=0 || R.Count>100000 || R.Offset<Start ||
                R.Offset+20LL*R.Count>File->TotalSize()) { Index.Reset(); return; }
            Index.Add(Key,R);
        }
        UE_LOG(LogTemp,Display,TEXT("BAKU street detail cells %d"),Index.Num());
    }

    void Place(AActor* Owner, FRange Range, FParts& Parts)
    {
        TArray<FRecord> Rows;
        Rows.SetNumUninitialized(Range.Count);
        File->Seek(Range.Offset);
        File->Serialize(Rows.GetData(),20LL*Range.Count);
        if (Live.Num()==1) UE_LOG(LogTemp,Display,TEXT("BAKU street first cell %d"),Range.Count);
        if (File->IsError()) return;
        enum { Frame, Stone, Curb, Count };
        TArray<FTransform> Items[Count];
        const FVector Up(0,0,1);
        auto Beam=[&](int Mat, FVector Center, FVector Axis, double Depth, double Height)
        {
            Items[Mat].Emplace(Axis.Rotation().Quaternion(),Center,FVector(Axis.Size()*.01,Depth,Height));
        };
        for (const FRecord& R : Rows)
        {
            const FVector Origin=Baku::ToWorld(R.East,R.Base,R.North);
            if (Origin.ContainsNaN() || (R.Kind<16 && (R.Width<300 || R.Width>15000 || R.Kind>2))) continue;
            const double Angle=R.Angle*.0001,W=R.Width*.1,H=R.Height*.1;
            const FVector Dir(FMath::Cos(Angle),FMath::Sin(Angle),0);
            if (R.Kind>=16)
            {
                // Divarın yuxarı kənarı və UV sütunları evdən evə dəyişir.
                const int Style=R.Kind&15, Bays=R.Kind>>9, Column=(R.Kind>>5)&3, Row=(R.Kind>>7)&3;
                if(Style>=12 || Bays<1 || Bays>5 || R.Height<190 || R.Width<145 || R.Width>2550) continue;
                const double Pitch=double(R.Width)/Bays;
                const FVector Along(Dir.Y,-Dir.X,0);
                const FQuat Rotation=FRotator(0,Angle*180./UE_PI,0).Quaternion();
                auto Post=[&](int Material,FVector Center,double Depth,double Width,double Height)
                {
                    Items[Material].Emplace(Rotation,Center,FVector(Depth*.01,Width*.01,Height*.01));
                };
                const bool Urban=Baku::Urban(Origin);
                const bool Old=Style==1 || Style==5 || Style==6;
                const bool Tower=Style>=7 && Style<=9;
                const int Wall=Old ? Stone : Curb;
                const FVector Span=Along*R.Width;
                Beam(Wall,Origin+Dir*7.-Up*8.,Span,.19,.13);
                if(Old) Beam(Stone,Origin+Dir*11.-Up*2.,Span,.25,.045);
                if(Style==11)
                {
                    for(int J=0; J<Bays*2; ++J)
                        Post(Frame,Origin+Along*(J*Pitch*.5-R.Width*.5)+Dir*3.-Up*(R.Height*.5),8,5,R.Height);
                    for(int Y=0; Y<R.Height; Y+=330)
                        Beam(Frame,Origin+Dir*4.-Up*Y,Span,.085,.065);
                    continue;
                }
                // Pəncərənin eni, alt və üst xətti textures.js ölçülərinə uyğundur.
                static constexpr double Profile[][3]={
                    {115,100,225},{115,85,270},{150,90,240},{140,90,235},
                    {145,90,240},{125,85,245},{110,70,265},{170,55,270},
                    {250,40,285},{160,70,260},{225,85,275}
                };
                if(Tower || Style==10)
                    for(int J=0;J<Bays;J++)
                        Post(Wall,Origin+Along*(J*Pitch-R.Width*.5)+Dir*4.-Up*(R.Height*.5),10,12,R.Height);
                for(int Floor=0; Floor*330+100<R.Height; ++Floor)
                {
                    const int Level=(Row+3-Floor)&3;
                    const FVector Base=Origin-Up*((Floor+1)*330.);
                    if((Old || Tower || Style==4) && Floor*330+330<=R.Height)
                        Beam(Wall,Base+Dir*4.+Up*8.,Span,.12,Old?.13:.075);
                    for(int J=0; J<Bays; ++J)
                    {
                        const int Pattern=((Column+J)&3)+Level*3;
                        const bool Loggia=(Style==2 && (Pattern%5==1 || Pattern%5==3)) || (Style==4 && Pattern%3==2);
                        const bool Arch=(Style==1 && (Level==0 || Level==3)) || (Style==6 && Level==1);
                        double Width=Profile[Style][0], Lo=Profile[Style][1], Hi=Profile[Style][2];
                        if(Loggia) { Width=Style==2?270:250; Lo=108; Hi=Style==2?285:280; }
                        if(Style==7 && Pattern%4==1) { Width=230; Lo=25; Hi=285; }
                        if(Style==7 && Pattern%4==3) { Width=120; Lo=70; }
                        if(Style==9 && Pattern%2) { Width=220; Lo=30; Hi=280; }
                        if(Style==6 && Arch) Hi=280;
                        if((Floor+1)*330-Lo>R.Height+1) continue;
                        Width*=Pitch/320.;
                        const FVector P=Base+Along*((J+.5)*Pitch-R.Width*.5);
                        const double Half=Width*.5;
                        Beam(Wall,P+Up*(Lo-3.)+Dir*7.,Along*(Width+14.),.18,.068);
                        if(Old && Urban && Lo>=65 && (Floor+1)*330-Lo+27<R.Height)
                        {
                            // Altlığın iki tərəfində pilləli daş konsollar.
                            for(int Sign : {-1,1})
                            {
                                const FVector Foot=P+Along*(Sign*Half*.78)+Up*Lo;
                                Post(Stone,Foot+Dir*8.-Up*9.,19,17,7);
                                Post(Stone,Foot+Dir*5.-Up*18.,12,11,13);
                            }
                            if(!Arch && Hi<285)
                                Beam(Stone,P+Dir*7.+Up*(Hi+11.),Along*(Width+30.),.19,.06);
                        }
                        if(Loggia)
                        {
                            Beam(Curb,P+Up*18.+Dir*18.,Along*(Width+12.),.4,.12);
                            Beam(Curb,P+Up*63.+Dir*32.,Along*(Width+8.),.09,.8);
                            Beam(Frame,P+Up*105.+Dir*32.,Along*(Width+10.),.125,.05);
                            for(int Sign : {-1,1})
                                Post(Curb,P+Along*(Sign*Half)+Up*62.+Dir*16.,32,8,82);
                        }
                        if(Urban && !Loggia && (Tower || Style==2 || Style==4))
                        {
                            // Şüşə arakəsmələr və üst haşiyə UV ölçülərindən hesablanır.
                            if(Width>125.)
                                Post(Frame,P+Dir*4.+Up*((Lo+Hi)*.5),6,4,Hi-Lo);
                            Beam(Frame,P+Dir*4.+Up*(Hi-1.),Along*Width,.067,.045);
                            if(Tower && Width>190.)
                                Beam(Frame,P+Dir*4.+Up*(Hi-46.),Along*Width,.058,.037);
                        }
                        if(Urban && Loggia)
                        {
                            Post(Frame,P+Dir*36.+Up*78.,5,5,52);
                            Beam(Frame,P+Dir*36.+Up*57.,Along*Width,.05,.037);
                        }
                        if(Old || Style==0 || Style==3 || Style==10)
                        {
                            const double End=Arch?Hi-Width*.5:Hi;
                            for(int Sign : {-1,1})
                                Post(Wall,P+Along*(Sign*(Half+4.))+Dir*3.+Up*((Lo+End)*.5),8,9,End-Lo);
                            if(Arch)
                            {
                                auto ArchPoint=[&](int K)
                                {
                                    const double T=UE_PI*K/10.;
                                    return P+Dir*4.+Up*(End+(Half+4.)*FMath::Sin(T))+Along*((Half+4.)*FMath::Cos(T));
                                };
                                for(int K=0; K<10; ++K) Beam(Stone,(ArchPoint(K)+ArchPoint(K+1))*.5,ArchPoint(K+1)-ArchPoint(K),.1,.093);
                            }
                            else Beam(Wall,P+Up*(Hi+4.)+Dir*4.,Along*(Width+19.),.11,.095);
                        }
                    }
                }
                continue;
            }
            if (R.Kind==0)
            {
                const FVector Side(-Dir.Y,Dir.X,0), Face=Origin+Dir*3.5;
                // Daş altlıq, yan çərçivələr, şüşə bölücüləri və üst açılan hissə.
                Beam(Stone,Face+Dir*4.-Up*1.5,Side*(W+13.),.195,.061);
                Beam(Frame,Face+Up*(H-2.),Side*W,.055,.043);
                const int Panes=W>236 ? 3 : W>112 ? 2 : 1;
                for(int J=0; J<=Panes; ++J)
                {
                    const double Thickness=(J==0 || J==Panes) ? .048 : .035;
                    Items[Frame].Emplace(FRotator(0,Angle*180./UE_PI,0).Quaternion(),
                        Face+Up*(H*.5)+Side*(W*(double(J)/Panes-.5)),FVector(.055,Thickness,H*.01));
                }
                if(H>143) Beam(Frame,Face+Up*(H*.735),Side*W,.052,.035);
                if(H>125 && W>75 && Baku::Urban(Origin))
                {
                    Beam(Stone,Face+Dir*3.-Up*6.,Side*(W+8.),.15,.036);
                    for(int Edge : {-1,1})
                        Items[Frame].Emplace(FRotator(0,Angle*180./UE_PI,0).Quaternion(),Face+Side*(Edge*(W*.5+3.))+Up*(H*.5),FVector(.083,.046,H*.01));
                }
                if(H>175) Beam(Stone,Face+Up*(H+4.),Side*(W+16.),.14,.084);
            }
            else
            {
                const bool Sea=R.Kind==2;
                const int N=FMath::Max(1,FMath::RoundToInt(W/(Sea?183.:118.)));
                const FVector Step=(Dir*W+Up*H)/N;
                const FVector Axis=Step-Step.GetSafeNormal()*(Sea?1.6:.85);
                for(int K=0; K<N; ++K)
                {
                    const FVector Point=Origin+Step*(K+.5-N*.5);
                    Beam(Curb,Point-Up*(Sea?0.:6.),Axis,Sea?.61:.165,Sea?.205:.137);
                    if(Sea) Beam(Stone,Point+Up*12.,Axis,.65,.054);
                }
            }
        }
        const TCHAR* Names[]={TEXT("trim"),TEXT("sandstone"),TEXT("concrete")};
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if(!Cube) return;
        for(int M=0; M<Count; ++M)
        {
            if(!Items[M].Num()) continue;
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Materials/MI_%s.MI_%s"),Names[M],Names[M]));
            if(!Mat) continue;
            auto* Mesh=NewObject<UInstancedStaticMeshComponent>(Owner);
            Mesh->SetupAttachment(Owner->GetRootComponent());
            Mesh->SetMobility(EComponentMobility::Static);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetStaticMesh(Cube);
            Mesh->SetMaterial(0,Mat);
            Mesh->SetCastShadow(false);
            Mesh->SetCullDistances(0,M==Frame?7800:10800);
            Mesh->AddInstances(Items[M],false,true,false);
            Mesh->RegisterComponent();
            Parts.Add(Mesh);
        }
    }
    void Update(AActor* Owner,const FVector& At)
    {
        if(!Index.Num()) return;
        const FVector P=Baku::ToGame(At);
        const FIntPoint Cell(FMath::FloorToInt32(P.X/80.),FMath::FloorToInt32(P.Z/80.));
        auto Distance=[&](FIntPoint K)
        {
            const double X=FMath::Max(0.,FMath::Abs(P.X-(K.X*80.+40.))-40.);
            const double Z=FMath::Max(0.,FMath::Abs(P.Z-(K.Y*80.+40.))-40.);
            return X*X+Z*Z;
        };
        for(auto It=Live.CreateIterator(); It; ++It)
        {
            if(Distance(It.Key())<=175.*175.) continue;
            for(auto& Mesh:It.Value()) if(Mesh.IsValid()) Mesh->DestroyComponent();
            It.RemoveCurrent();
        }
        TArray<TPair<double,FIntPoint>> Pending;
        for(int I=-2; I<=2; ++I) for(int J=-2; J<=2; ++J)
        {
            const FIntPoint Key=Cell+FIntPoint(I,J);
            const double D=Distance(Key);
            if(D<136.*136. && !Live.Contains(Key) && Index.Contains(Key)) Pending.Emplace(D,Key);
        }
        Pending.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
        const double End=FPlatformTime::Seconds()+.002;
        for(const auto& Pair:Pending)
        {
            Place(Owner,Index.FindChecked(Pair.Value),Live.Add(Pair.Value));
            if(FPlatformTime::Seconds()>End) break;
        }
    }
};
