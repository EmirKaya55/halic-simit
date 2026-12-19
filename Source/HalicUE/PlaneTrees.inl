// Preserve the bridge and the grove collision when replacing the visible trees.
int TreeCount=0,LeafCount=0;
void PlaneTrees(UWorld* World){
 using Form=Halic::Detail;
 auto* Small=Scenery(TEXT("/Game/Halic/Sahil/Agac/Agac/StaticMeshes/Agac.Agac"));
 auto* Wide=Scenery(TEXT("/Game/Halic/Sahil/Yayvan/Yayvan/StaticMeshes/Yayvan.Yayvan"));
 // Two sets of 2400 signed XYZ centimetre samples from the full-resolution crowns.
 TArray<uint8> Buds;
 constexpr int Samples=2400;
 const bool Replace=Small&&Wide&&FFileHelper::LoadFileToArray(Buds,*(FPaths::ProjectContentDir()/TEXT("Halic/Foliage/Canopies.bin")))&&Buds.Num()==2*Samples*6;
 TArray<FVector> Feet;
 for(int I=-112;I<196;I+=9)Feet.Add({I==-85?-7980.:I*100.,Bank(I*100.)-3100,170});
 for(int X:{-7000,-4600})for(int Y:{-5192,-4392,-3192,-2392})Feet.Add(FVector(X,Y,200));
 for(TActorIterator<AStaticMeshActor> It(World);It;++It){
  auto* Original=It->GetStaticMeshComponent();
  UStaticMesh* Asset=Original->GetStaticMesh();
  if(!Asset||Asset->GetFName()!=TEXT("KopruAgac")||!Asset->bAllowCPUAccess||!Asset->GetRenderData()||Asset->GetRenderData()->LODResources.Num()==0)continue;
  const auto& LOD=Asset->GetRenderData()->LODResources[0];
  const auto Buffer=LOD.IndexBuffer.GetArrayView();
  const auto& V=LOD.VertexBuffers;
  const FTransform WorldPose=Original->GetComponentTransform();
  if(!V.ColorVertexBuffer.GetNumVertices())return;
  Shop::CartSection Keep;
  TArray<int> Crowns;
  Crowns.Init(0,Feet.Num());
  for(int T=0;T+2<Buffer.Num();T+=3){
   int First=Buffer[T];
   if(Replace){
    // A trunk side can start below the planter. Classify using its highest corner.
    for(int J=1;J<3;J++)if(V.PositionVertexBuffer.VertexPosition(Buffer[T+J]).Z>V.PositionVertexBuffer.VertexPosition(First).Z)First=Buffer[T+J];
   }
   auto P=WorldPose.TransformPosition(FVector(V.PositionVertexBuffer.VertexPosition(First)));
   FColor Color=V.ColorVertexBuffer.VertexColor(First);
   int Owner=-1;
   if(P.Z>(Replace?155:345)&&P.Z<1100&&P.Y<0){
    double Nearest=380.*380.;
    for(int I=0;I<Feet.Num();I++){
     double Dist=FVector::DistSquared2D(P,Feet[I]);
     if(Dist<Nearest){Owner=I;Nearest=Dist;}
    }
   }
   if(Replace&&Owner>=0&&P.Z>Feet[Owner].Z+46&&FVector::DistSquared2D(P,Feet[Owner])<100*100)continue;
   if(Replace&&Owner>=0&&Color.R>Color.G&&Color.G>Color.B&&
      (P.Z>345||FVector::DistSquared2D(P,Feet[Owner])<85*85))continue;
   if(P.Z>345&&Owner>=0&&Color.G>Color.B&&Color.G>Color.R*.87){Crowns[Owner]++;continue;}
   for(int J=0;J<3;J++){
    const int Local=Keep.Indices.Num();
    Keep.Add(LOD,Buffer[T+J]);
    if(Owner>=0&&Color.R>Color.G&&Color.G>Color.B)Keep.Colors[Keep.Indices[Local]].A=200;
   }
  }
  if(!Crowns.ContainsByPredicate([](int N){return N>100;}))return;
  auto* Bridge=NewMesh(true);
  Keep.Build(Bridge,0,Original->GetMaterial(0),false);
  Bridge->SetWorldTransform(WorldPose);Original->SetVisibility(false,false);
  for(int I=0;I<Feet.Num();I++){
   if(Crowns[I]<100)continue;
   TreeCount++;
   FRandomStream R(52821+I*139);
   Form Tree;
   FVector Base=Feet[I];
   const double Size=R.FRandRange(.86,1.08);
   const FColor Bark(91,69,51,200);
   const FColor Hues[]={{82,119,48},{112,139,55},{65,114,63},{113,136,65},{73,117,45}};
   auto Radial=[](double Angle){return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0);};
   if(Replace){
    auto* Model=I%3==0?Wide:Small;
    const double Scale=Size*(Model==Wide?835.:745.)/Model->GetBoundingBox().GetSize().Z;
    const FRotator Orientation(0,R.FRandRange(0,360),0);
    PlaceScenery(Model,Base-FVector(0,0,8),Orientation.Yaw,FVector(Scale));
    // Kent includes immovable octagonal trunk cores. Wrap each core in a
    // fluted secondary trunk and fork into the nearest crown clusters.
    if(I>=35){
     const FColor Wood(73,53,39,200);
     Tree.Lathe(FVector::ZeroVector,Wood,{{0,37,36},{42,30,30},{152,25,25,1},{272,21,21,-1},{351,19,19},{361,16,16,1},{376,9,9,8},{386,1,1,13}});
     for(int K=0;K<22;K++){
      auto U=Radial(K*2.39996);
      auto Dye=Form::Shade(Wood,R.FRandRange(.76,1.36));
      Tree.Rod(U*45,U*25+FVector(0,0,155),R.FRandRange(2,5),Dye,5);
      Tree.Rod(U*25+FVector(0,0,150),U*18+FVector(0,0,351),2,Dye,5);
     }
     for(int K=0;K<5;K++){
      const FVector Dir=Radial(K*2.4+I);
      const auto Origin=FVector(0,0,283+K*18);
      const auto Joint=Origin+Dir*48+FVector(0,0,56);
      Tree.Rod(Origin,Joint,10,Wood);
      Tree.Rod(Joint,Joint+Dir*47+FVector(0,0,83),6,Wood);
     }
    }
    // Restore small leaves lost to triangle reduction at their measured positions.
    const FColor Hue=Model==Wide?FColor(73,115,48,80):FColor(95,131,55,80);
    for(int J=0;J<Samples;++J){
     int16 XYZ[3];
     FMemory::Memcpy(XYZ,Buds.GetData()+6*(J+(Model==Wide?Samples:0)),6);
     FVector Bud=Orientation.RotateVector(FVector(XYZ[0],XYZ[1],XYZ[2])*Scale)-FVector(0,0,8);
     const double Tone=R.FRandRange(.59,1.23);
     const FVector Out=(Bud-FVector(0,0,452)).GetSafeNormal();
     for(int L=0;L<5;L++){
      const FVector Axis=Radial(J*1.03+L*2.4);
      const FVector Wing(-Axis.Y,Axis.X,R.FRandRange(-.65,.65));
      const FVector Tip=(Axis+FVector(0,0,R.FRandRange(-.85,.75)))*R.FRandRange(17,32);
      FVector C=Bud+Tip*.54,Side=Wing*R.FRandRange(5,10);
      Tree.Face(Bud,C-Side,Bud+Tip,C+Side,Form::Shade(Hue,Tone*R.FRandRange(.74,1.1)));
      for(int N=0;N<4;N++)Tree.Normals.Last(N)=(Out*.52+FVector(0,0,.79)+Axis*.32).GetSafeNormal();
      ++LeafCount;
     }
    }
    ++ImportedTrees;
   }else{
   // Irregular ridges, roots and peeling patches on the lower trunk.
   for(int J=0;J<26;J++){
    auto U=Radial(J*UE_DOUBLE_PI/13),Side=FVector(-U.Y,U.X,0);
    auto A=U*R.FRandRange(38,51),B=U*30+FVector(0,0,70),C=U*26+FVector(0,0,302);
    Tree.Rod(A,B,R.FRandRange(3,6),Form::Shade(Bark,R.FRandRange(.68,1.22)),5);
    Tree.Rod(B,C,R.FRandRange(1.3,4),Form::Shade(Bark,R.FRandRange(.68,1.12)),5);
    for(int K=0;K<6;K++){
     double H=R.FRandRange(19,261);
     FVector P=FVector(0,0,H)+U*(H<70?46-H*.17:34-H*.016);
     auto S=Side*R.FRandRange(1.2,4.1),Up=FVector(0,0,R.FRandRange(4,15));
     Tree.Face(P-S,P-Up+S*.3,P+S,P+Up,Form::Shade(Bark,R.FRandRange(.67,1.68)));
    }
   }
   for(int Limb=0;Limb<16;Limb++){
    double Angle=2.39996*Limb+I;
    const FVector U=Radial(Angle);
    const double Radius=(Limb<9?R.FRandRange(139,207):R.FRandRange(30,118))*Size;
    const FVector Fork=U*Radius+FVector(0,0,Limb<9?R.FRandRange(340,465):R.FRandRange(497,621));
    const FVector Knee=Fork*.52+FVector(0,0,126);
    Tree.Rod(FVector(0,0,217+Limb*8),Knee,9,Bark);
    Tree.Rod(Knee,Fork,6,Bark);
    for(int Twig=0;Twig<7;Twig++){
     const double A=Angle+Twig*2.4;
     const FVector End=Fork+Radial(A)*R.FRandRange(42,97)+FVector(0,0,R.FRandRange(-24,85));
     Tree.Rod(Fork,End,2.5,Bark,5);
     double Tone=R.FRandRange(.66,1.05)*(Limb<9?.92:1.12);
     for(int Shoot=0;Shoot<5;Shoot++){
      const FVector Out=R.VRand();
      const FVector Stem=Out*R.FRandRange(36,68);
      Tree.Rod(End,End+Stem,.68,Bark,3);
      for(int J=0;J<8;J++){
      const FVector Bud=End+Stem*((J+1.)/8.);
      const FVector Axis=Radial(A+Shoot*1.3+J*2.40+R.FRandRange(-.26,.26));
      const FVector Tip=(Axis+FVector(0,0,R.FRandRange(-.94,.55)))*R.FRandRange(11,19);
      const FVector P=Bud+Tip;
      const FVector Across=FVector(-Axis.Y,Axis.X,R.FRandRange(-.88,.88))*R.FRandRange(6,12);
      FColor Leaf=Form::Shade(Hues[I%5],Tone*R.FRandRange(.70,1.29)*(1.+.17*Out.Z));
      Leaf.A=80;
      Tree.Face(P-Tip,P-Across,P+Tip,P+Across,Leaf);
      for(int N=1;N<=4;N++){
       Tree.Normals.Last(N-1)=(Out*.56+FVector(0,0,.86)+Axis*.27).GetSafeNormal();
       if(N==2)Tree.Colors.Last(N-1)=Form::Shade(Leaf,1.18);
      }
      LeafCount++;
      }
     }
    }
   }
   }
   // Smaller ground foliage breaks up the edge of the original planters.
   if(I>=35)for(int Patch=0;Patch<28;Patch++){
    auto P=Radial(Patch*2.4)*R.FRandRange(82,149);
    for(int K=0;K<37;K++){
     FVector Axis=Radial(K*2.4);
     FVector Side(-Axis.Y*7,Axis.X*7,0);
     auto Start=P+R.VRand()*18;
     auto Tip=Start+Axis*R.FRandRange(16,41)+FVector(0,0,R.FRandRange(24,56));
     auto Mid=(Start+Tip)*.5+FVector(0,0,8);
     Tree.Face(Start,Mid+Side,Tip,Mid-Side,Form::Shade(FColor(61,113,50,80),R.FRandRange(.72,1.31)));
     if(K%8==0)Tree.Oval(Tip,{4.3,4.3,4.6},K%3?FColor(195,56,48):FColor(239,170,78),5);
    }
   }
   if(Tree.Points.IsEmpty())continue;
   auto* Foliage=NewMesh(true);Tree.Build(Foliage,Material);Foliage->SetWorldLocation(Base);
  }
  break;
 }
}
