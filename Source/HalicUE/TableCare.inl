// The diner and tabletop have separate lifetimes: clearing can overlap checkout.
struct TableProps {
 UProceduralMeshComponent *Cup=nullptr,*Plate=nullptr,*Rag=nullptr,*Spots[5]{};
} UsedDishes[MaxTables];
uint8 WipeRequests[MaxTables]{};
bool HoldingCloth(APlayerController* PC)const{
 return !PhoneOpen&&!TillOpen&&!DeskOpen&&!Pushing&&!Closed&&PC->IsInputKeyDown(EKeys::C);
}
bool CanClear(int I,FVector2D P,int Player)const{
 if(Closed||AtTitle||!CafeActive()||!InCafeRoom(P)||Tray(Player)>=0)return false;
 if(CafeBuyer()>=0&&CurrentBill().Desk()&&CurrentBill().Carrier==Player+1)return false;
 return (P-DiningSpot(I)).Size()<151;
}
void RequestWipe(int Player,FVector2D P){
 for(int I=0;I<TableCount();I++){
  if(Surfaces[I].State==SurfaceState::Crumbs&&CanClear(I,P,Player))
   WipeRequests[I]|=1<<Player;
 }
}
void UpdateSurfaces(double Dt){
 for(int I=0;I<TableCount();I++){
  auto& S=Surfaces[I];
  const uint8 Wipers=WipeRequests[I];
  WipeRequests[I]=0;
  if(!Wipers||Closed||S.State!=SurfaceState::Crumbs){S.Stop();continue;}
  if(!S.Cleaner||!(Wipers&(1<<(S.Cleaner-1)))){
   S.Stop();
   for(int J=0;J<4;J++)if(Wipers&(1<<J)){S.Cleaner=J+1;break;}
  }
  S.Progress+=float(Dt/1.65);
  if(S.Progress>=1){
   S.State=SurfaceState::Clean;S.Stop();Save();
  }
 }
}
void BuildSurface(AActor* A,int I){
 auto& Set=UsedDishes[I];
 auto Make=[&](const PropMesh& M){
  auto* C=ServingStation::Part<UProceduralMeshComponent>(A);
  M.Build(C,Station.Bag->GetMaterial(0));C->SetVisibility(false);return C;
 };
 const FColor Cream(250,242,221),Blue(36,118,134),Rim(177,216,221),Tea(112,49,26);
 for(int J=0;J<2;J++){
  PropMesh Dish;
  auto Ring=[&](double R,double H,double R2,double H2,FColor Color){
   for(int K=0;K<20;K++){
    double U=UE_DOUBLE_PI*K/20,V=UE_DOUBLE_PI*(K+1)/20;
    FVector P(FMath::Cos(U),FMath::Sin(U),0),Q(FMath::Cos(V),FMath::Sin(V),0);
    Dish.Face(P*R+FVector(0,0,H),Q*R+FVector(0,0,H),Q*R2+FVector(0,0,H2),P*R2+FVector(0,0,H2),Color,true);
   }
  };
  double Size=J?13.:8.;
  Dish.Block({0,0,.6},{Size*1.38,Size*1.38,1},Cream);
  Ring(Size*.65,.1,Size,1.8,Cream);Ring(Size,1.8,Size,2.4,Blue);
  Ring(Size,2.4,Size*.68,1.1,Cream);
  if(!J){
   Ring(3,1,4,4,Rim);Ring(4,4,3,8,Rim);Ring(3,8,4.6,14,Rim);
   Ring(4.6,14,4,14,Cream);Ring(4,14,2.7,8,Blue);Ring(2.7,8,3.5,4,Rim);
   Dish.Block({0,0,3.7},{5,5,.5},Tea);
   Dish.Block({-5,0,2},{1,12,.55},Rim,8);
   Set.Cup=Make(Dish);
  }else{
   for(int K=0;K<6;K++)Dish.Block({K*2.-5,4*FMath::Sin(K*2.),1.6},{1.6,1.2,.7},FColor(202,122,51),K*24.);
   Set.Plate=Make(Dish);
  }
 }
 PropMesh Rag;
 Rag.Block({0,0,1},{17,20,2},Blue);
 for(double Y:{-7.,-5.,7.})Rag.Block({0,Y,2.1},{17,1,.4},Cream);
 Set.Rag=Make(Rag);
 for(int K=0;K<5;K++){
  PropMesh Crumbs;
  for(int J=0;J<6;J++)Crumbs.Block({J*2.-5,4*FMath::Sin(J*2.+K),.4},{1.8,1.3,.65},J%2?Tea:FColor(245,177,83),J*39.);
  Set.Spots[K]=Make(Crumbs);
 }
}
FVector RagAt(int I)const{
 double T=Surfaces[I].Progress;
 return CafeBase()+FVector(TableX(I)-28+10*FMath::Sin(T*UE_DOUBLE_PI*4), (I%2?300.:-300.)-35+70*T,80);
}
void DrawSurface(int I){
 const auto& S=Surfaces[I];
 auto& Set=UsedDishes[I];
 const double Y=I%2?300.:-300.;
 auto Show=[](UProceduralMeshComponent* M,bool Visible,FVector At){
  M->SetVisibility(Visible);
  if(Visible)M->SetWorldLocation(At);
 };
 const auto PlateAt=CafeBase()+FVector(TableX(I)-36,Y+16,79.6);
 Show(Set.Cup,S.State==SurfaceState::Glass,PlateAt);
 Show(Set.Plate,S.State==SurfaceState::Plate,PlateAt);
 for(int K=0;K<5;K++)
  Show(Set.Spots[K],S.State!=SurfaceState::Clean&&S.Progress<(K+1)*.19,CafeBase()+FVector(TableX(I)-28+7*FMath::Sin(K*3.8),Y-32+16*K,79.7));
 Show(Set.Rag,S.Cleaner!=0,RagAt(I));
}
