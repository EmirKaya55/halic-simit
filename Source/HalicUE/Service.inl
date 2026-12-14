int FocusBuyer=-1;
bool CanHandOver=false;
bool NeedNext()const{
 return Waiting>=0&&(!Tip.Active()||Tip.Ready(Clock))&&Tip.Packed(Clock)<Requested();
}
bool Filled()const{
 return Waiting>=0&&Tip.Buyer==Waiting&&Tip.Ready(Clock)&&Tip.Packed(Clock)==Requested();
}
void Sell(int I){
 if(I<0||I!=Waiting||Stock<Requested())return;
 if(Paying()){
  if(Pay!=Payment::Returning)return;
  if(CardOrder()?(Selected!=Due()||TapTime<2.35):(Selected+Due()!=Tender))return;
 }else if(!Filled())return;
 const bool CardPaid=CardOrder();
 const int Count=Requested();
 const int Amount=Paying()?LockedTip:Bonus();
 Pay=Payment::None;Tender=Selected=LockedTip=0;
 Station.Packed[I]=true;Near[I]=true;
 for(int N=0;N<Count;N++)Rings[--Stock]->SetActorHiddenInGame(true);
 const int Revenue=Due(),Before=Goods.Points;
 const FString Receipt=Basket();
 if(Extra()){--Goods.Units[Extra()];++Goods.Today[Extra()];}
 Sold+=Count;Cash+=Revenue+Amount;Earn(Revenue);
 TipTotal+=Amount;
 Holding[I]=Clock+8;
 Hands[I]->SetActorHiddenInGame(false);
 Station.Sack=false;
 Depart(I,true);
 Say(FString::Printf(TEXT("%s   ·   %s  +%d TL   |   Bahşiş +%d TL%s"),CardPaid?TEXT("Kart onaylandı"):TEXT("Nakit"),*Receipt,Revenue,Amount,Goods.Points>Before?TEXT("   ·   +1 seviye puanı"):TEXT("")));
}
bool LookingGlass=false,ByTools=false,ByCart=false;
int ToolTarget=0;
enum class Action {None,Use,Tongs,Bag,Pick,Pack,Give};
void Handle(APlayerController* PC,Action Key,bool AtCart){
 FVector Eye;FRotator View;
 PC->GetPlayerViewPoint(Eye,View);
 const FVector Ray=View.Vector();
 const FVector Local=Eye-FVector(CartOffset,0);
 const double Dist=Ray.X>.05?(-5843.-Local.X)/Ray.X:-1.;
 const FVector Hit=Local+Ray*Dist;
 LookingGlass=Dist>0&&Dist<205&&FMath::Abs(Hit.Y-Cart)<104+Wing()&&Hit.Z>288&&Hit.Z<387;
 ByTools=FVector::Dist(Eye,Station.Tray+FVector(17,0,8))<172;
 ByCart=AtCart;
 ToolTarget=0;
 double Best=.965;
 if(ByTools)for(int I=1;I<=2;I++){
  const FVector Point=I==1?Station.Tray:Station.BagBase+FVector(0,0,12);
  const double Dot=Ray.Dot((Point-Eye).GetSafeNormal());
  if(Dot>Best){Best=Dot;ToolTarget=I;}
 }
 const bool Working=Station.Bread&&!Pushing&&!PhoneOpen&&!Stocking&&Elapsed<Duration;
 if(!Working||(!AtCart&&!ByTools&&!LookingGlass)){
  Station.ResetTools();
  return;
 }
 if(Key==Action::Use){
  if(ToolTarget)Key=ToolTarget==1?Action::Tongs:Action::Bag;
  else if(LookingGlass&&Pane){
   OpenGlass=!OpenGlass;
   if(Notice==TEXT("Ön camı aç")||Notice==TEXT("Ön cama bak"))Until=0;
  }
 }
 if(ByTools&&!Tip.Active()){
  if(Key==Action::Tongs)Station.Tongs=!Station.Tongs;
  if(Key==Action::Bag)Station.Sack=!Station.Sack;
 }
 if(Key==Action::Pick&&AtCart&&NeedNext()&&Stock>=Requested()&&Station.Sack&&Station.Tongs){
  if(!LookingGlass)Say(TEXT("Ön cama bak"));
  else if(!OpenGlass||Lift<.99)Say(TEXT("Ön camı aç"));
  else {Until=0;Tip.Start(Waiting,Clock,Requests[Waiting].TipUntil);}
 }
 if(Tip.Active()&&!Tip.Bagging&&Key==Action::Pack){
  Tip.Bagging=true;Tip.ReadyAt=FMath::Max(Clock,Tip.PickedAt+.34)+TipOrder::WrapSeconds;
 }
 if(Key==Action::Give&&CanHandOver){
  if((NoSave&&!TillTest)||Test!=0)Sell(Waiting);
  else OfferPayment();
 }
}
void Serve(APlayerController* PC,bool AtCart,bool Simulate){
 if(!Paying()){
 const bool Available=(AtCart||Simulate)&&!Stocking&&!PhoneOpen&&Stock>0&&Waiting>=0&&Elapsed<Duration;
 if(!Available&&Tip.Active()&&!TeamBag){Tip={};ShowInventory();Say(TEXT("Teslim edilmedi · Simit stokta kaldı"));}
 CanHandOver=Available&&Filled()&&(Simulate||(XY(PC->GetPawn())-XY(Buyers[Waiting])).Size()<=100.+ServiceRadius());
 FocusBuyer=Available?Waiting:-1;
 Action Key=Action::None;
 if(PC->WasInputKeyJustPressed(EKeys::One))Key=Action::Tongs;
 else if(PC->WasInputKeyJustPressed(EKeys::Two))Key=Action::Bag;
 else if(PC->WasInputKeyJustPressed(EKeys::E))Key=Action::Use;
 else if(PC->WasInputKeyJustPressed(EKeys::F))Key=Action::Pick;
 else if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))Key=Action::Pack;
 else if(PC->WasInputKeyJustPressed(EKeys::R))Key=Action::Give;
 if(Simulate&&Available){
  if(NeedNext()){Station.Tongs=Station.Sack=true;Tip.Start(Waiting,Clock,Requests[Waiting].TipUntil);}
  Key=CanHandOver?Action::Give:Action::Pack;
 }
 Handle(PC,Key,AtCart||Simulate);
 const int PickIndex=Stock-Tip.Reserved();
 if(Tip.Active())Rings[PickIndex]->SetActorHiddenInGame(true);
 if(Station.Tongs||Station.Sack){
  FVector Eye;FRotator View;
  PC->GetPlayerViewPoint(Eye,View);
  Station.PoseTools(Eye,View,Tip,Clock,Tip.Active()?Rings[PickIndex]->GetComponentsBoundingBox(true).GetCenter():Eye);
 }else Station.ResetTools();
 }
 for(int I=0;I<12;I++){
  if(Holding[I]>Clock)Hands[I]->SetActorLocationAndRotation(Arm[I]->GetActorTransform().TransformPosition(FVector(0,0,-100)),Buyers[I]->GetActorRotation());
  else if(Holding[I]>0){Hands[I]->SetActorHiddenInGame(true);Holding[I]=0;}
  Station.Carry(I,Hands[I],Holding[I]>Clock);
 }
}
FString TipHint()const{
 if(Tip.Active()){
  if(!Tip.Bagging)return TEXT("Sol tık  ·  Simidi keseye koy");
  if(!Tip.Ready(Clock))return TEXT("Keseye yerleştiriliyor…");
  if(NeedNext()){
   if(!LookingGlass)return TEXT("Vitrinin ön camına bak");
   if(!OpenGlass)return TEXT("E  Ön camı aç");
   return FString::Printf(TEXT("F  ·  %d. simidi al"),Tip.Packed(Clock)+1);
  }
  return CanHandOver?TEXT("R  ·  Keseyi teslim et"):TEXT("Müşteriye yaklaş");
 }
 if(ToolTarget==1)return Station.Tongs?TEXT("E  Maşayı bırak   |   2  Kese"):TEXT("E  Maşayı al   |   2  Kese");
 if(ToolTarget==2)return Station.Sack?TEXT("E  Keseyi bırak   |   1  Maşa"):TEXT("E  Keseyi al   |   1  Maşa");
 if(LookingGlass&&!OpenGlass)return TEXT("E  Ön camı aç");
 if(LookingGlass&&(!Station.Tongs||!Station.Sack))return TEXT("E  Camı kapat   |   Masadan maşa ve kese al");
 if(!Station.Tongs||!Station.Sack){
  if(ByTools)return TEXT("1  Maşa   |   2  Kese kağıdı");
  return TEXT("Servis masasından maşa ve kese al");
 }
 if(Waiting<0||!Stock)return LookingGlass?TEXT("E  Camı kapat   |   Müşteri bekleniyor"):TEXT("Müşteri bekleniyor");
 if(!LookingGlass)return TEXT("Vitrinin ön camına bak");
 return TEXT("F  Simidi al   |   E  Camı kapat");
}
