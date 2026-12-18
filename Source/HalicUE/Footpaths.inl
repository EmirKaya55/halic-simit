// The baked animation supplies the gait. Plan the root path between fixed
// phase markers so the host and guests reach the counter at the same time.
struct FootPath {
 int Segment=-1,Layout=-1;
 FVector2D Offset=FVector2D::ZeroVector;
 TArray<FVector2D> Points;
 double Length=0;
};
FootPath Paths[12];
bool WalkClear(FVector2D A,FVector2D B,double Margin=12.)const{
 const FVector2D Center=FVector2D(-5800,Cart)+CartOffset;
 // Include the non-colliding tray, cooler and side table.
 const FVector2D Low=Center-FVector2D(110+Margin,214+Wing()+Margin),High=Center+FVector2D(98+Margin,150+Wing()+Margin);
 double Lo=0,Hi=1;
 for(int K=0;K<2;K++){
  const double D=B[K]-A[K];
  if(FMath::Abs(D)<.00001){if(A[K]<Low[K]||A[K]>High[K]){Lo=2;break;}}
  else{
   double L=(Low[K]-A[K])/D,H=(High[K]-A[K])/D;
   Lo=FMath::Max(Lo,FMath::Min(L,H));Hi=FMath::Min(Hi,FMath::Max(L,H));
  }
 }
 if(Lo<=Hi)return false;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(HalicWalk),false,World->GetFirstPlayerController()->GetPawn());
 // Pedestrians cross the opening only as part of the separate café animation.
 const FVector Start(A,276),End(B,276);
 return !World->SweepTestByChannel(Start,End+FVector(0,0,.01),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(37+Margin,83),Q);
}
bool WalkSpot(FVector2D P)const{
 if(!WalkClear(P,P))return false;
 FHitResult Hit;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(HalicFloor),false,World->GetFirstPlayerController()->GetPawn());
 return World->LineTraceSingleByChannel(Hit,FVector(P,224),FVector(P,149),ECC_Pawn,Q)&&PavingHeight(Hit.ImpactPoint.Z);
}
FVector2D OpenSpot(FVector2D P)const{
 if(WalkSpot(P))return P;
 for(int R=40;R<=800;R+=40)for(int I=0;I<16;I++){
  const double A=I*UE_DOUBLE_PI/8;
  const FVector2D V=P+FVector2D(FMath::Cos(A),FMath::Sin(A))*R;
  if(WalkSpot(V))return V;
 }
 return {-6250,Cart};
}
void PlanFeet(FootPath& Path,FVector2D Start,FVector2D End)const{
 Path.Points.Reset();Path.Length=0;
 Start=OpenSpot(Start);End=OpenSpot(End);
 Path.Points.Add(Start);
 if(!WalkClear(Start,End)){
  // A* is only run on blocked legs. Trace each edge, not just its endpoints.
  struct Node {FIntPoint Cell;double Cost,Score;bool operator<(const Node& Other)const{return Score<Other.Score;}};
  TArray<Node> Open;
  TMap<FIntPoint,double> Best;
  TMap<FIntPoint,FIntPoint> Before;
  const FIntPoint Origin(0,0);
  auto PosAt=[&](FIntPoint K){return Start+FVector2D(K.X*56.,K.Y*56.);};
  Open.HeapPush(Node{Origin,0,0});Best.Add(Origin,0);
  bool Found=false;
  for(int Budget=0;Budget<640&&Open.Num();Budget++){
   Node Here;Open.HeapPop(Here,EAllowShrinking::No);
   if(Here.Cost>Best.FindChecked(Here.Cell))continue;
   const FVector2D A=PosAt(Here.Cell);
   if(WalkClear(A,End)){
    TArray<FVector2D> Back;
    for(FIntPoint J=Here.Cell;J!=Origin;J=Before.FindChecked(J))Back.Add(PosAt(J));
    for(int J=Back.Num()-1;J>=0;--J){
     while(J>0&&WalkClear(Path.Points.Last(),Back[J-1]))--J;
     Path.Points.Add(Back[J]);
    }
    Found=true;break;
   }
   for(int X=-1;X<=1;X++)for(int Y=-1;Y<=1;Y++){
    if(!X&&!Y)continue;
    FIntPoint K=Here.Cell+FIntPoint(X,Y);
    double Cost=Here.Cost+((X&&Y)?79.2:56.);
    if(auto* Old=Best.Find(K);Old&&*Old<=Cost)continue;
    FVector2D B=PosAt(K);
    if(!WalkClear(A,B)||!WalkSpot(B))continue;
    Best.Add(K,Cost);Before.Add(K,Here.Cell);
    Open.HeapPush(Node{K,Cost,Cost+(End-B).Size()});
   }
  }
  if(!Found)return;
 }
 Path.Points.Add(End);
 for(int J=1;J<Path.Points.Num();J++)Path.Length+=(Path.Points[J]-Path.Points[J-1]).Size();
}
FVector2D FootPosition(int I,double T,bool VisitingCart,FVector2D& Forward){
 auto& Path=Paths[I];
 constexpr int Marks[]={-27,-23,-19,-15,-11,-8,-3,0,4,8,12,16,20,24,27};
 int Seg=0;while(Seg<13&&T>=Marks[Seg+1])Seg++;
 auto Target=[&](int Second){
  if(I==FerryBuyer&&Second<0){
   if(Second==-11)return Pier(0).Quay+FVector2D(Sailing::Turn,-200);
   if(Second==-8)return FVector2D(-6100,-2510);
   if(Second==-3)return FVector2D(-6100,-3230);
  }
  if(!Second)return VisitingCart?SalesCounter+CartOffset:SalesCounter-FVector2D(330,0);
  const int FrameId=(Second<0?54+Second:Second)*12;
  const float* V=reinterpret_cast<const float*>(Steps.GetData())+((I*649+FrameId)*11)*9;
  return FVector2D(V[0],V[1]);
 };
 int Layout=Firm.Open|(int(News==Street::Rival)<<3)|(CartLevel<<4)|(int(VisitingCart)<<6)|(int(I==FerryBuyer)<<7);
 // While the cart is rolling, only replan legs near the cart or the service point.
 bool Moved=!Path.Offset.Equals(CartOffset,.01);
 if(Moved&&Path.Segment==Seg&&Path.Layout==Layout&&!(VisitingCart&&(Seg==6||Seg==7))){
  const FVector2D Center=FVector2D(-5800,Cart)+CartOffset;
  Moved=false;
  for(int J=1;J<Path.Points.Num();J++){
   auto A=Path.Points[J-1]-Center,B=Path.Points[J]-Center;
   if(FMath::Min(A.X,B.X)<=160&&FMath::Max(A.X,B.X)>=-160&&
      FMath::Min(A.Y,B.Y)<=275&&FMath::Max(A.Y,B.Y)>=-275){Moved=true;break;}
  }
 }
 if(Path.Segment!=Seg||Path.Layout!=Layout||Moved){
  Path.Segment=Seg;Path.Layout=Layout;Path.Offset=CartOffset;
  PlanFeet(Path,Target(Marks[Seg]),Target(Marks[Seg+1]));
 }
 double D=Path.Length*FMath::Clamp((T-Marks[Seg])/(Marks[Seg+1]-Marks[Seg]),0.,1.);
 for(int J=1;J<Path.Points.Num();J++){
  FVector2D V=Path.Points[J]-Path.Points[J-1];
  double L=V.Size();
  if(D<=L||J+1==Path.Points.Num()){
   const auto Dir=V.GetSafeNormal();
   Forward=Dir;
   if(J+1<Path.Points.Num()&&L-D<38.){
    auto NextDir=(Path.Points[J+1]-Path.Points[J]).GetSafeNormal();
    Forward=FMath::Lerp(Dir,NextDir,.5*FMath::SmoothStep(0.,38.,38.-L+D));
   }else if(J>1&&D<38.){
    auto PrevDir=(Path.Points[J-1]-Path.Points[J-2]).GetSafeNormal();
    Forward=FMath::Lerp(Dir,PrevDir,.5*FMath::SmoothStep(0.,38.,38.-D));
   }
   return Path.Points[J-1]+Dir*FMath::Min(L,D);
  }
  D-=L;
 }
 return Path.Points.Last();
}
