// Cosmetic only. All timings follow the local simulation, including co-op snapshots.
struct FWaterfront {
 using Shop=Halic::Shop;
 using Mesh=UProceduralMeshComponent;
 using Shape=Halic::PropMesh;
 struct Lamp {UPointLightComponent* Light;FVector Position;};
 struct Boat {
  TWeakObjectPtr<AActor> Vessel;
  FVector Last,Direction;
  double Speed=0;
  TArray<FVector> Track;
 };
 TArray<Lamp> Lamps;
 TArray<Boat> Boats;
 TWeakObjectPtr<UExponentialHeightFogComponent> Mist;
 AActor* Root=nullptr;
 UPointLightComponent* Display=nullptr;
 UDirectionalLightComponent* SkylightFill=nullptr;
 UMaterialInterface* Material=nullptr;
 Mesh *Sea=nullptr,*Foam=nullptr,*Steam=nullptr;
 TArray<FVector> Grid;
 TArray<int32> Faces;
 double Last=-1,Lit=0;
 int Plumes=0,WakeFaces=0;
 static double Bank(double X){
  double Y=X*.01;
  return Y<80?-4700-1500*FMath::Sin(Y/63)-.14*FMath::Square(Y-12):-7300+900*FMath::Sin(Y/48);
 }
 Mesh* NewMesh(bool Cast=false){
  auto* M=Halic::ServingStation::Part<Mesh>(Root);
  M->SetCastShadow(Cast);M->SetMaterial(0,Material);
  return M;
 }
#include "Skyline.inl"
#include "CoastalAssets.inl"
#include "SquareLife.inl"
#include "Eminonu.inl"
#include "PlaneTrees.inl"
 void Init(Shop& G){
  auto* W=G.World.Get();
  Root=W->SpawnActor<AActor>();
  auto* Base=NewObject<USceneComponent>(Root);
  Root->SetRootComponent(Base);Base->RegisterComponent();
  Material=G.Station.Bag->GetMaterial(0);
  for(TActorIterator<AExponentialHeightFog> It(W);It;++It)Mist=It->FindComponentByClass<UExponentialHeightFogComponent>();
  for(TActorIterator<AStaticMeshActor> It(W);It;++It){
   UStaticMesh* Model=It->GetStaticMeshComponent()->GetStaticMesh();
   if(!Model||Model->GetFName()!=TEXT("Vapur"))continue;
   Boat& B=Boats.AddDefaulted_GetRef();
   B.Vessel=*It;B.Last=It->GetActorLocation();B.Direction=-It->GetActorForwardVector();
  }
  BuildSkyline();Eminonu(G);PlaneTrees(W);ShoreRocks();SquareLife();
  Sea=NewMesh();Foam=NewMesh();Steam=NewMesh();
  if(G.Pane)Steam->SetMaterial(0,G.Pane->GetMaterial(0));
  // Interpolate the same 5 m quay segments as the city mesh.
  constexpr int Columns=148;
  for(int I=0;I<=225;I++){
   double X=-10000+100*I,Start=X-100*(I%5),T=(X-Start)/500.;
   double Left=FMath::Lerp(Bank(Start),Bank(Start+500),T)+35;
   double Right=9050+1200*FMath::Sin(X/5000);
   for(int J=0;J<=Columns;J++){
    int N=Grid.Add({X,FMath::Lerp(Left,Right,J/double(Columns)),0});
    if(I&&J)Faces.Append({N-Columns-2,N-Columns-1,N,N-Columns-2,N,N-1});
   }
  }
  Display=NewObject<UPointLightComponent>(Root);Display->SetupAttachment(Base);
  Display->SetMobility(EComponentMobility::Movable);Display->SetCastShadows(false);Display->SetSourceRadius(22);
  Display->SetLightColor(FLinearColor(1,.65,.32));Display->SetAttenuationRadius(280);Display->SetIntensity(0);Display->RegisterComponent();
  SkylightFill=NewObject<UDirectionalLightComponent>(Root);SkylightFill->SetupAttachment(Base);
  SkylightFill->SetMobility(EComponentMobility::Movable);SkylightFill->SetCastShadows(false);
  SkylightFill->SetAtmosphereSunLight(false);SkylightFill->SetSpecularScale(0);
  SkylightFill->SetLightColor(FLinearColor(.63,.78,1));SkylightFill->SetIntensity(0);
  SkylightFill->RegisterComponent();SkylightFill->SetWorldRotation(FRotator(-32,18,0));
  Shape Iron;
  FColor Dark(30,51,56),Brass(197,143,70),Ivory(255,223,156);
  FCollisionQueryParams Q(SCENE_QUERY_STAT(QuayLight),false,W->GetFirstPlayerController()->GetPawn());
  auto Add=[&](double X,double Y){
   FVector P(X,Y,180);
   if(W->OverlapBlockingTestByChannel(P+FVector(0,0,212),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(50,50,195)),Q))return;
   FHitResult Hit;
   if(!W->LineTraceSingleByChannel(Hit,P+FVector(0,0,66),P-FVector(0,0,25),ECC_Pawn,Q)||!Shop::PavingHeight(Hit.ImpactPoint.Z))return;
   auto Block=[&](double Z,double Wd,double H,FColor C){Iron.Block(P+FVector(0,0,Z),{Wd,Wd,H},C,45);};
   Block(8,38,16,Dark);Block(34,25,39,Dark);Block(55,27,5,Brass);
   Block(176,10,240,Dark);Block(291,17,6,Brass);Block(307,24,21,Dark);
   Block(320,43,5,Brass);Block(350,21,47,Ivory);
   // Inward-facing glass normals catch the bulb at the centre.
   for(int J=0;J<4;J++){
    auto Edge=[&](int K,double Z){double A=K*UE_DOUBLE_PI/2;return P+FVector(22*FMath::Cos(A),22*FMath::Sin(A),Z);};
    Iron.Face(Edge(J,323),Edge(J,378),Edge(J+1,378),Edge(J+1,323),Ivory);
   }Block(381,52,7,Dark);
   Block(387,38,6,Dark);Block(393,23,7,Brass);Block(403,8,16,Dark);
   for(int K=0;K<4;K++){
    double A=K*UE_DOUBLE_PI/2;
    Iron.Block(P+FVector(23*FMath::Sin(A),23*FMath::Cos(A),350),{3,3,57},Dark);
   }
   auto* Post=Halic::ServingStation::Part<UBoxComponent>(Root);
   Post->SetBoxExtent({9,9,159});Post->SetWorldLocation(P+FVector(0,0,159));
   Post->SetCollisionResponseToAllChannels(ECR_Ignore);Post->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
   Post->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   auto* L=NewObject<UPointLightComponent>(Root);
   L->SetupAttachment(Root->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
   L->SetCastShadows(false);L->SetAttenuationRadius(810);L->SetLightColor(FLinearColor(1,.53,.19));
   L->SetSourceRadius(21);L->SetIntensity(0);L->RegisterComponent();
   L->SetWorldLocation(P+FVector(0,0,350));
   Lamps.Add({L,P});
  };
  for(int X=-9050;X<5500;X+=1180)Add(X,Bank(X)-220);
  for(int X=-8490;X<4400;X+=1520)Add(X,Bank(X)-1340);
  Add(-6090,-4050);Add(-4810,-3940);Add(-6420,-3090);Add(-4770,-5250);
  Iron.Build(NewMesh(true),Material);
 }
 static double Height(double X,double Y,double T,FVector* Normal=nullptr,double* Shine=nullptr){
  // Long swells cross shorter wind ripples. Vary their phase along each crest.
  double Bend=1.6*FMath::Sin(.0029*X+.0038*Y+T*.33)+.9*FMath::Sin(.008*X-.002*Y-T*.5);
  double A=.0031*X+.011*Y-1.58*T+Bend,B=.0056*X-.0167*Y+2.24*T+.5*Bend;
  double C=.0018*X+.025*Y-2.86*T-Bend;
  double U=FMath::Cos(A),V=FMath::Cos(B),R=FMath::Cos(C);
  if(Normal)*Normal=FVector(-.016*U-.014*V-.003*R,-.045*U+.039*V-.036*R,1).GetSafeNormal();
  if(Shine)*Shine=.5+.22*U-.15*V+.13*R;
  return 10+4.6*FMath::Sin(A)+2.55*FMath::Sin(B)+1.5*FMath::Sin(C);
 }
 void Waves(double T,double Dusk){
  TArray<FVector> Normals;TArray<FColor> Colors;
  Normals.Reserve(Grid.Num());Colors.Reserve(Grid.Num());
  for(auto& P:Grid){
   double L;FVector N;
   P.Z=Height(P.X,P.Y,T,&N,&L);Normals.Add(N);
   double Glint=FMath::Pow(L,12.)*78;
   Colors.Add(FColor(5+9*L+Glint,40+23*L+Glint*.8,65+25*L+Glint*(.67-.3*Dusk)));
  }
  if(!Sea->GetNumSections())Sea->CreateMeshSection(0,Grid,Faces,Normals,{},Colors,{},false);
  else Sea->UpdateMeshSection(0,Grid,Normals,{},Colors,{});
 }
 void Wakes(double T,double Dt){
  Shape M;
  for(auto& B:Boats){
   if(!B.Vessel.IsValid())continue;
   FVector P=B.Vessel->GetActorLocation();P.Z=0;
   FVector Step=P-B.Last;Step.Z=0;
   double Length=Step.Size();B.Last=P;
   if(Length>700){B.Track.Reset();B.Speed=0;continue;}
   B.Speed=FMath::FInterpTo(B.Speed,Length/FMath::Max(.001,Dt),Dt,4.);
   if(Length>.5)B.Direction=Step/Length;
   FVector Tail=P-B.Direction*540;
   if(B.Track.IsEmpty()||FVector::DistSquared(Tail,B.Track[0])>2500){
    B.Track.Insert(Tail,0);if(B.Track.Num()>48)B.Track.Pop();
   }
   if(B.Speed<18)continue;
   for(int K=-16;K<B.Track.Num()-1;K++){
    double Age=K/48.;
    FVector Center=K<0?Tail-B.Direction*(50.*K):B.Track[K];
    FVector Dir=K<0?B.Direction:(Center-B.Track[K+1]).GetSafeNormal();
    FVector Side(-Dir.Y,Dir.X,0);
    for(int S:{-1,1})for(int J=0;J<3;J++){
     double R=FMath::Sin(K*15.5+J*43.+S*3.3+T*3.);
     double Spread=(K<0?214+K*2.2:190+Age*445)+R*(K<0?13:42)+FMath::Sin(K*133.+J*37.)*24;
     if(J==2)Spread*=.48;
     if(K<0&&J==2)continue;
     FVector At=Center+Side*(S*(Spread+J*24))+Dir*(R*22);
     At.Z=Height(At.X,At.Y,T)+6+J;
     double Width=(J==0?37:20)*(1-Age)*FMath::Min(1.,B.Speed/230.);
     // Taper each turbulent crest into the water with a broken fringe of bubbles.
     FVector U=Dir*(42+14*R),V=Side*Width;
     const double Power=FMath::Clamp((.86-.55*Age+.13*R)*(J==0?1.:.68),.15,1.);
     const FColor Crest(44+160*Power,121+119*Power,138+108*Power);
     const FColor Edge(23,79,103);
     auto Ripple=[&](FVector A,FVector B,FVector C,FVector D){
      if(FVector::CrossProduct(B-A,C-A).Z<0)M.Face(B,A,D,C,Crest);else M.Face(A,B,C,D,Crest);
      int N=M.Colors.Num();
      M.Colors[N-1]=Edge;M.Colors[N-2]=Edge;
     };
     FVector Front=At+U,Back=At-U;
     FVector Middle=At+V*(R*.4);
     for(double Sign:{-1.,1.}){
      FVector Lip=Middle+V*Sign*(.85+.32*R);
      Ripple(Back,Middle,Lip,Back+V*(Sign*.13));
      Ripple(Middle,Front,Front+V*(Sign*.1),Lip);
      if(J==0){
       FVector Dot=Lip+V*(Sign*(.42+.32*R))+U*.38;
       M.Face(Dot-U*.28,Dot-V*.17,Dot+U*.28,Dot+V*.17,Crest);
      }
     }
    }
   }
  }
  WakeFaces=M.Indices.Num()/3;
  if(WakeFaces)M.Build(Foam,Material);else Foam->ClearAllMeshSections();
 }

 void WarmBread(Shop& G,double T,FVector Eye){
  Shape Wisps;Plumes=0;
  FVector Right=(Eye-FVector(-5800,Halic::Cart,260)-FVector(G.CartOffset,0)).GetSafeNormal2D();
  Right=FVector(-Right.Y,Right.X,0);
  if(G.Stock&&FVector::Dist2D(Eye,FVector(-5800,Halic::Cart,260)+FVector(G.CartOffset,0))<920){
   int Count=FMath::Min(9,G.Stock);
   for(int J=0;J<Count;J++){
    auto* Ring=G.Rings[J*G.Stock/Count];
    if(Ring->IsHidden())continue;
    const auto Bounds=Ring->GetComponentsBoundingBox(true);
    FVector Start=Bounds.GetCenter()+FVector(0,0,Bounds.GetExtent().Z+1);
    ++Plumes;
    for(int K=0;K<2;K++){
     double Seed=J*9.72+K*3.3;
     double Age=FMath::Fmod(T*.49+Seed,1.);
     double Width=1.85*FMath::Sin(Age*UE_DOUBLE_PI);
     FVector A=Start,B=Start;
     for(int L=0;L<=10;L++){
      double U=L*.1,H=U*.48+Age*.52;
      double Sway=2*FMath::Sin(U*5+Seed+T*2.1)+2*FMath::Sin(T*1.3+Seed);
      FVector Point=Start+Right*(Sway+K*4-2)+FVector(H*H*4,0,H*26);
      FVector Span=Right*(Width*FMath::Sin(U*UE_DOUBLE_PI));
      if(L)Wisps.Face(A,B,Point+Span,Point-Span,FColor(247,244,229));
      A=Point-Span;B=Point+Span;
     }
    }
   }
  }
  if(Plumes)Wisps.Build(Steam,Steam->GetMaterial(0));else if(Steam->GetNumSections())Steam->ClearAllMeshSections();
 }
 void Update(Shop& G,APlayerController* PC,double T,int FX){
  if(!Root||T-Last<.055)return;
  double Dt=T-Last;Last=T;
  double Hour=7.+G.Elapsed/20.;
  double Dusk=FMath::SmoothStep(15.8,19.,Hour);
  Lit=FMath::SmoothStep(17.35,18.15,Hour);
  FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
  UpdateSquare(G,T,Eye,FX);
  Display->SetWorldLocation(FVector(-5880,Halic::Cart,327)+FVector(G.CartOffset,0));
  Display->SetIntensity(115+230*Dusk);
  SkylightFill->SetIntensity(1.48*Dusk-1.15*FMath::SmoothStep(18.,19.,Hour));
  for(const auto& L:Lamps){
   double Range=FVector::DistSquared(Eye,L.Position);
   float Gain=Lit*(1.-FMath::SmoothStep(5000.*5000.,7200.*7200.,Range));
   L.Light->SetIntensity(6700.f*Gain+(Range<3500.*3500.&&ShopLights.Contains(L.Light)?880.f:0.f));
  }
  if(Mist.IsValid()){
   const float Dawn=1-FMath::SmoothStep(7.,10.,Hour);
   float Cloud=G.Weather(int(Hour))*.5f;
   Mist->SetFogDensity(.014f+.009f*Dawn+.006f*Cloud+.006f*Dusk);
   Mist->SetFogMaxOpacity(.58f+.08f*Dawn);
   Mist->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.42,.63,.81),FLinearColor(.68,.52,.55),float(Dusk)));
  }
  Waves(T,Dusk);Wakes(T,Dt);WarmBread(G,T,Eye);
 }
};
