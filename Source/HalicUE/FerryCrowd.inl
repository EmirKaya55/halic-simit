// Each passenger has a stable model for the whole trip. Reuse the same
// eleven animated body parts for later calls instead of spawning every loop.
struct FerryCrowd {
 using Shop=Halic::Shop;
 using Trip=Shop::Sailing;
 struct Person {
  AStaticMeshActor* Parts[11]{};
  UProceduralMeshComponent* Torso=nullptr;
  int Model=-1;
  bool Used=false;
  void Hide(){
   if(Used)for(auto* A:Parts)if(A)A->SetActorHiddenInGame(true);
   Used=false;
  }
  void Draw(Shop& G,int Id,FVector Feet,FVector2D Dir,double Travel,bool Walking){
   int A=Walking?int(Travel/10.)%648:648;
   auto Sample=[&](int J){
    const float* V=reinterpret_cast<const float*>(G.Steps.GetData())+((Id*649+A)*11+J)*9;
    return FTransform(FRotator(V[4],V[5],V[3]),FVector(V[0],V[1],V[2]),FVector(V[6],V[7],V[8]));
   };
   const FTransform Base=Sample(0);
   FQuat Turn=FVector(Dir,0).Rotation().Quaternion()*Base.GetRotation().Inverse();
   for(int J=0;J<11;J++){
    auto*& Actor=Parts[J];
    auto* Source=G.Walkers[Id].Part[J];
    if(!Actor)Actor=G.StockingProp(Source);
    if(!Actor)continue;
    if(Model!=Id&&Model>=0){
     auto* Src=Source->FindComponentByClass<UStaticMeshComponent>();
     auto* Mesh=Actor->GetStaticMeshComponent();
     Mesh->SetStaticMesh(Src->GetStaticMesh());
     for(int M=0;M<Src->GetNumMaterials();M++)Mesh->SetMaterial(M,Src->GetMaterial(M));
    }
    if(!J&&Model!=Id){
     auto* Body=Source->FindComponentByClass<UProceduralMeshComponent>();
     if(Body&&Body->GetProcMeshSection(0)){
      if(!Torso)Torso=Halic::ServingStation::Part<UProceduralMeshComponent>(Actor);
      Torso->SetProcMeshSection(0,*Body->GetProcMeshSection(0));
      Torso->SetMaterial(0,Body->GetMaterial(0));
      Actor->GetStaticMeshComponent()->SetVisibility(false,false);
     }
    }
    auto Pose=Sample(J);
    Pose.SetLocation(Feet+Turn.RotateVector(Pose.GetLocation()-Base.GetLocation()));
    Pose.SetRotation(Turn*Pose.GetRotation());
    Actor->SetActorTransform(Pose,false,nullptr,ETeleportType::TeleportPhysics);
    if(!Used)Actor->SetActorHiddenInGame(false);
   }
   Used=true;Model=Id;
  }
 };
 struct Lane {
  Shop::FootPath Path;
  int Layout=-1;
  FVector2D Offset=FVector2D::ZeroVector;
  FVector2D Along(Shop& G,int Port,int J,bool Leaving,double Distance,FVector2D& Dir,bool& Done){
   const auto Start=Shop::Pier(Port).Quay+FVector2D(Leaving?Trip::Turn:Trip::Queue,-200);
   int Flags=G.Firm.Open+8*int(G.News==Shop::Street::Rival)+16*G.CartLevel;
   if(Layout!=Flags||!Offset.Equals(G.CartOffset,20)){
    Layout=Flags;Offset=G.CartOffset;
    if(!Port){
     const FVector2D End=Leaving?FVector2D(-5310+J*52.,-3050-(J%3)*95.):FVector2D(-6440+J*36.,-3400-(J%3)*80.);
     G.PlanFeet(Path,Start,End);
    }else{
     // Follow the waterfront promenade, away from the road.
     Path.Points.Reset();Path.Points.Add(Start);
     for(int K=1;K<=5;K++){
      const double X=Start.X+(Leaving?1:-1)*K*230;
      Path.Points.Add({X,FWaterfront::Bank(X)-365.-J*49.});
     }
    }
   }
   for(int I=1;I<Path.Points.Num();I++){
    FVector2D V=Path.Points[I]-Path.Points[I-1];
    if(Distance<=V.Size()){
     Dir=V.GetSafeNormal()*(Leaving?1.:-1.);
     return Path.Points[I-1]+V.GetSafeNormal()*Distance;
    }
    Distance-=V.Size();
   }
   Done=true;return Start;
  }
 };
 Lane Paths[6][2][8];
 TArray<Person> Pool;
 int Visible=0,Exiting=0,Boarding=0,Waiting=0;
 void Update(Shop& G,APlayerController* PC,double Time){
  if(G.Steps.IsEmpty()||!G.Goods.Units[0])return;
  FVector Cam;FRotator Look;PC->GetPlayerViewPoint(Cam,Look);
  const FVector2D Eye(Cam);
  Visible=Exiting=Boarding=Waiting=0;
  for(int I=0;I<6;I++){
   const auto& Port=Shop::Pier(I);
   if((Port.Quay-Eye).Size()>10500.)continue;
   const auto S=G.SailingAt(I,Time);
   if(S.Age< -20||S.Age>28)continue;
   for(int Mode=0;Mode<2;Mode++)for(int J=0;J<(Mode?S.On:S.Off);J++){
    const bool Leaving=Mode==0;
    int Id=(S.Model+J+(Leaving?0:6))%12;
    FVector2D Pos,Dir(0,1);
    double Walk=0,Z=180;
    bool Moving=true,Done=false;
    if(Leaving){
     if(S.Age<S.OffStart(J)||(!I&&!J&&G.MetFerry&&S.Age>=S.AtSquare(0)))continue;
     if(S.Age<S.Ashore(J)){
      double D=(S.Age-S.OffStart(J))*S.Speed;
      Pos=Port.Quay+FVector2D(Trip::Door-D,770);Dir={-1,0};Walk=D;++Exiting;
      Z=FMath::Lerp(164.,180.,FMath::SmoothStep(0.,195.,D));
     }else{
      double D=(S.Age-S.Ashore(J))*164.;Walk=Trip::Door-Trip::Turn+D;Dir={0,-1};
      if(D<=970)Pos=Port.Quay+FVector2D(Trip::Turn,770-D);
      else Pos=Paths[I][Mode][J].Along(G,I,J,true,D-970,Dir,Done);
     }
    }else{
     if(S.Age>=S.Aboard(J))continue;
     double Advance=FMath::Max(0.,S.Age-S.BoardAt)*S.Speed;
     double ToFront=J*Trip::Gap-Advance;
     if(ToFront<=0&&S.Age>=S.BoardAt){
      Pos=Port.Quay+FVector2D(Trip::Queue-ToFront,770);Dir={1,0};Walk=970-ToFront;++Boarding;
      Z=FMath::Lerp(180.,164.,FMath::SmoothStep(0.,180.,Pos.X-Port.Quay.X-79.));
     }else{
      double Out=ToFront+FMath::Max(0.,-2.2-S.Age)*159.;
      Moving=S.Age< -2.2||Advance>0;
      if(!Moving){Dir={1,0};++Waiting;}
      if(Out<=970)Pos=Port.Quay+FVector2D(Trip::Queue,770-Out);
      else Pos=Paths[I][Mode][J].Along(G,I,J,false,Out-970,Dir,Done);
      Walk=4000-Out;
     }
    }
    if(Done)continue;
    if(Visible==Pool.Num())Pool.AddDefaulted();
    Pool[Visible++].Draw(G,Id,FVector(Pos,Z),Dir,FMath::Abs(Walk)+J*87.,Moving);
   }
  }
  for(int I=Visible;I<Pool.Num();I++)Pool[I].Hide();
 }
};
