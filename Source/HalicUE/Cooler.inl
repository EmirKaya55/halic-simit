// The box is shared. Only bottles on a shelf may be requested.
// Packed orders reserve one unit until checkout, like the simits in TipOrder.
int BoxDrink=0,BoxLeft=0;
bool CoolerOpen=false;
double Shutter=0;
UProceduralMeshComponent *Slats[8]{},*Latch=nullptr;
bool CoolerReady()const{return CoolerOpen&&Shutter>=.999;}
void ToggleCooler(){
 if(!(Goods.Unlocked&60)||Paying()||Pushing||Stocking||Closed||PhoneOpen)return;
 CoolerOpen=!CoolerOpen;Until=0;Save();
}
void SlideCooler(double Dt){
 Shutter=FMath::Clamp(Shutter+(CoolerOpen?1.:-1.)*Dt/.42,0.,1.);
 const bool Visible=(Goods.Unlocked&60)!=0;
 const double Rise=43.*FMath::SmoothStep(0.,1.,Shutter);
 for(int I=0;I<8;++I){
  const double Height=Rise-19.25+I*5.5;
  Slats[I]->SetVisibility(Visible&&Height<21.);
  Slats[I]->SetWorldLocation(CoolerCenter()+FVector(-13,0,Height));
 }
 Latch->SetVisibility(Visible);
 Latch->SetWorldLocation(CoolerCenter()+FVector(-14,0,-18.+Rise));
}
UProceduralMeshComponent *Cooler=nullptr,*DrinkInHand[6]{};
FVector CoolerCenter()const{return FVector(-5857,Cart,245)+FVector(CartOffset,0);}
FVector BottleSlot(int Id,int N)const{
 return CoolerCenter()+FVector(-6.+10.5*(N/6),(Id%2?34.:-34.)+(N%6-2.5)*10.5,Id<4?-21.:1.);
}
bool NearCooler(FVector2D P)const{
 const auto D=P-FVector2D(CoolerCenter());
 return D.X<0&&D.X>=-185&&FMath::Abs(D.Y)<=145;
}
bool AimCooler(APlayerController* PC)const{
 if(!NearCooler(XY(PC->GetPawn())))return false;
 FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
 const FVector Ray=View.Vector(),D=CoolerCenter()-Eye;
 if(Ray.X<.05)return false;
 const FVector Hit=Ray*((D.X-10)/Ray.X)-D;
 return FMath::Abs(Hit.Y)<80&&FMath::Abs(Hit.Z)<35;
}
bool WantsDrink()const{return Extra()>=2&&BagReady()&&!Tip.Drink;}
bool CoolerAction(FVector2D P,int Id){
 if(!CoolerReady()||!NearCooler(P)||Paying()||Pushing||Stocking||PhoneOpen||Closed)return false;
 if(WantsDrink()&&Extra()==Id&&Goods.Units[Id]>0){
  Tip.Drink=true;Until=0;return true;
 }
 if(Tip.Active()||!BoxLeft||BoxDrink!=Id||Goods.Units[Id]>=12)return false;
 ++Goods.Units[Id];
 if(!--BoxLeft)BoxDrink=0;
 Say(FString::Printf(TEXT("%s   •   Rafta %d   /   Kolide %d"),Item(Id).Name,Goods.Units[Id],BoxLeft));
 Save();return true;
}
void PoseDrink(APlayerController* PC){
 int Id=0;
 if(MyService()&&!PhoneOpen&&!Pushing&&!Closed&&!Paying()){
  if(Tip.Drink)Id=Extra();
  else if(!Tip.Active()&&BoxLeft&&CoolerReady()&&AimCooler(PC))Id=BoxDrink;
 }
 for(int I=2;I<=5;++I)DrinkInHand[I]->SetVisibility(I==Id);
 if(Id<2)return;
 FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
 auto At=[&](FVector V){return Eye+View.RotateVector(V);};
 DrinkInHand[Id]->SetWorldLocationAndRotation(At({38,16,-17}),View);
 for(auto* Jaw:Station.Jaw)Jaw->SetWorldLocation(Station.Tray+FVector(0,-12,3));
 auto* Grip=Station.Grips[1];Grip->SetVisibility(true);
 Grip->SetWorldScale3D(FVector(.8));
 Grip->SetWorldLocationAndRotation(At({37,20,-14}),View.Quaternion()*FRotator(15,90,0).Quaternion());
}
