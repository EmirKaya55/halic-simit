// Product 0 is the existing simit service. Indices 1..5 are optional extras.
struct Product {
 const TCHAR* Name;
 int Buy,Price;
 FColor Color;
};
const Product& Item(int Id)const{
 static const Product Menu[]={
  {TEXT("Simit"),10,15,{210,135,52}},
  {TEXT("Poğaça"),12,20,{224,143,42}},
  {TEXT("Ayran"),8,15,{65,149,215}},
  {TEXT("Su"),4,10,{54,189,189}},
  {TEXT("Meyve suyu"),12,20,{243,130,38}},
  {TEXT("Kola"),15,25,{208,52,48}}
 };
 return Menu[Id];
}
struct ShopGoods {
 int32 Points=0,Progress=0,Unlocked=0,Delivery=0,Extra=0;
 int32 Units[6]{},Today[6]{};
};
ShopGoods Goods;
#include "Ledger.inl"
static constexpr int PackSize=6;
bool Has(int Id)const{return (Goods.Unlocked&(1<<Id))!=0;}
int Extra()const{return Waiting>=0?Goods.Extra:0;}
int AddOnPrice()const{return Extra()?Book.QuotePrice[Extra()]:0;}
FString Basket()const{
 FString S=FString::Printf(TEXT("%d simit"),Requested());
 if(Extra())S+=FString(TEXT(" + "))+Item(Extra()).Name;
 return S;
}
int ExtraTotal(bool Cost)const{
 int Total=0;
 for(int I=1;I<=5;++I)Total+=Goods.Today[I]*(Cost?Item(I).Buy:Item(I).Price);
 return Total;
}
void Earn(int Revenue){
 Goods.Progress+=Revenue;
 Goods.Points+=Goods.Progress/500;
 Goods.Progress%=500;
}
void ChooseExtra(){
 for(int I=0;I<6;I++)Book.QuotePrice[I]=Book.Price[I];
 Goods.Extra=0;
 if(NoSave||FMath::RandRange(1,100)>65)return;
 int Options[5],N=0;
 for(int I=1;I<=5;++I)if(Goods.Units[I]>0)Options[N++]=I;
 if(N)Goods.Extra=Options[FMath::RandRange(0,N-1)];
}
void Unlock(int Id){
 if(Has(Id))return Say(TEXT("Bu ürün zaten açık"));
 if(!Goods.Points)return Say(TEXT("Önce 1 seviye puanı kazan"));
 --Goods.Points;Goods.Unlocked|=1<<Id;
 Say(FString(Item(Id).Name)+TEXT(" açıldı · Sipariş verebilirsin"));Save();
}
void OrderGoods(int Id){
 if(!Has(Id))return Say(TEXT("Önce Geliştirme ekranından aç"));
 if(Stocking||State!=Job::Idle)return Say(TEXT("Önce mevcut teslimatı tamamla"));
 if(Goods.Units[Id]>PackSize)return Say(TEXT("Rafta yeterli boş yer yok"));
 int Price=Item(Id).Buy*PackSize;
 if(Cash<Price)return Say(TEXT("Yetersiz bakiye"));
 if(Cash-Price+Stock*Book.Price[0]<240)return Say(TEXT("Simit siparişi için 240 TL ayır"));
 Goods.Delivery=Id;Cash-=Price;Book.Purchases+=Price;
 Dispatch();
 Say(FString::Printf(TEXT("%d %s sipariş edildi   -%d TL"),PackSize,Item(Id).Name,Price));Save();
}
UProceduralMeshComponent *Rack=nullptr,*Merch[6][12]{},*Takeaway[6]{};
int ServedTo[6]={-1,-1,-1,-1,-1,-1};
void BuildGoods(){
 auto* Owner=Station.Bag->GetOwner();
 auto Make=[&](PropMesh& M){
  auto* Part=ServingStation::Part<UProceduralMeshComponent>(Owner);
  M.Build(Part,Station.Bag->GetMaterial(0));Part->SetVisibility(false);
  return Part;
 };
 PropMesh Shelf;
 const FColor White(246,240,213),Dark(35,62,70),Gold(232,172,70),Wine(132,37,47),Blue(28,98,176);
 Shelf.Block({0,0,-1.2},{52,171,2.4},Wine);
 for(int J=1;J<4;++J){
  Shelf.Block({-19.+12*J,0,3.*J},{12,170,6.*J},Wine);
  Shelf.Block({-19.+12*J,0,6.*J},{12,170,.5},Gold);
 }
 for(int J:{-1,1}){
  Shelf.Block({4,85.*J,-3.7},{58,2.5,3},Gold);
  Shelf.Block({31,85.*J,-7.5},{4,3,10},Wine);
 }
 Shelf.Block({0,-68,1.4},{51,33,2.8},White);
 Shelf.Block({-26,0,-.3},{1,172,1.5},Gold);
 for(int J=0;J<=5;++J)Shelf.Block({0,-85.+34*J,1},{51,.65,2},Gold);
 for(int J=1;J<4;J++)Shelf.Block({-19.+12*J,-68,6.*J+1.4},{12,33,2.8},White);
 Rack=Make(Shelf);
 for(int Id=1;Id<=5;++Id){
  PropMesh M;
  const FColor Color=Item(Id).Color;
  auto Band=[&](double Z,double R,double Top,double Radius,FColor Tint){
   auto Point=[](int I,double H,double Size){
    const double A=UE_DOUBLE_PI*I/8.;
    return FVector(Size*FMath::Cos(A),Size*FMath::Sin(A),H);
   };
   for(int I=0;I<16;++I)
    M.Face(Point(I,Z,R),Point(I+1,Z,R),Point(I+1,Top,Radius),Point(I,Top,Radius),Tint);
  };
  if(Id==1){
   Band(0,4,1,5,{151,68,20});Band(1,5,2.5,4.7,Color);
   Band(2.5,4.7,3.8,3.1,{190,91,23});Band(3.8,3.1,4.4,0,Color);
   for(int J=0;J<14;++J){
    double A=2.4*J,R=FMath::Sqrt(double(J))*.78;
    M.Block({R*FMath::Cos(A),R*FMath::Sin(A),4.45-R*.19},{.62,.24,.17},White,J*47.);
   }
  }else if(Id==2){
   Band(0,2.8,2,3,Blue);Band(2,3,7,3.7,White);
   Band(7,3.7,9,4,Blue);Band(9,4,9.4,4.5,White);
   Band(9.4,4.5,9.7,4.5,Blue);Band(9.7,4.5,9.7,0,Blue);
   M.Block({-3.42,0,4.9},{.55,3,1},Blue);M.Block({-3.42,0,4.9},{.55,1,3},Blue);
   M.Block({0,0,9.8},{1,5,.2},White,25);
  }else if(Id==3){
   FColor Clear(156,223,237);
   Band(0,2.85,1,3.2,Color);
   for(int J=0;J<4;++J){Band(1+J,3.2,1.5+J,3,Clear);Band(1.5+J,3,2+J,3.2,Clear);}
   Band(5,3.2,9,3.2,Color);Band(9,3.2,12,3.1,Clear);
   Band(12,3.1,14,1.45,Clear);Band(14,1.45,15,1.45,Clear);
   Band(15,1.65,16.5,1.65,Blue);Band(16.5,1.65,16.5,0,Blue);
   M.Block({-3.2,0,7},{.3,3,1},White);
  }else if(Id==4){
   M.Block({0,0,5.7},{6,7,11.4},Color);
   M.Block({0,0,11.6},{6.1,7.1,.7},White);
   M.Block({0,0,12.4},{4,7,1},Gold);
   M.Block({0,0,13.2},{1,7,.9},White);
   M.Block({-3.1,0,5},{.3,4,4},Gold,0);
   M.Block({-3.3,.9,7.4},{.3,2,1},{68,137,46});
   M.Block({-3.3,-2.8,6},{.4,.45,9},White);
  }else{
   FColor Metal(194,205,204);
   Band(0,2.8,.9,3.3,Metal);Band(.9,3.3,11.2,3.3,Color);
   Band(11.2,3.3,12,2.9,Wine);Band(12,3,12.4,3,Metal);Band(12.4,3,12.4,0,Metal);
   M.Block({0,0,12.56},{2,1,.22},Dark);
   for(int J=-3;J<=3;++J)M.Block({-3.4+.085*J*J,J*.68,6.+.38*J},{.35,.78,1.4},White);
  }
  if(Id==1){
   for(auto& V:M.Points)V.Z=V.Z*1.4+2.8;

  }
  for(auto& P:Merch[Id])P=Make(M);
  Takeaway[Id]=Make(M);
 }
}
void DisplayGoods(){
 const FVector Center=FVector(-5879,Cart,387)+FVector(CartOffset,0);
 Rack->SetVisibility(Goods.Unlocked!=0);Rack->SetWorldLocation(Center);
 for(int Id=1;Id<=5;Id++){
  const bool Handed=Paying()&&Extra()==Id;
  const int Count=Goods.Units[Id]-int(Handed);
  for(int N=0;N<12;N++){
   auto* P=Merch[Id][N];
   P->SetVisibility(N<Count);
   if(N<Count)P->SetWorldLocation(Center+FVector(-19+12.*(N/3),(Id-3)*34.+(N%3-1)*10.8,6.*(N/3)));
  }
  if(Handed)ServedTo[Id]=Waiting;
  const int Buyer=ServedTo[Id];
  const bool Carry=Buyer>=0&&Holding[Buyer]>Clock&&Station.Parcels[Buyer]->IsVisible();
  if(!Carry)ServedTo[Id]=-1;
  auto* P=Takeaway[Id];P->SetVisibility(Carry);
  if(Carry)P->SetWorldLocation(Station.Parcels[Buyer]->GetComponentLocation()+FVector(0,0,19));
 }
}
