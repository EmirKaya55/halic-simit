int FocusBuyer=-1;
bool CanHandOver=false;
bool NeedNext()const{
 return Waiting>=0&&(!Tip.Active()||Tip.Ready(Clock))&&Tip.Packed(Clock)<Requested();
}
bool Filled()const{return BagReady()&&(Extra()<2||Tip.Drink);}
bool BagReady()const{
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
 UseDiscount(0,Count,true);if(Extra())UseDiscount(Extra(),1,true);
 const int Amount=Paying()?LockedTip:Bonus();
 Pay=Payment::None;Tender=Selected=LockedTip=0;
 Station.Packed[I]=true;Near[I]=true;
 for(int N=0;N<Count;N++)Rings[--Stock]->SetActorHiddenInGame(true);
 const int Revenue=Due(),Before=Goods.Points;
 const FString Receipt=Basket();
 if(Extra()){ServedTo[Extra()]=I;--Goods.Units[Extra()];++Goods.Today[Extra()];}
 Book.Revenue+=Revenue;++Book.Customers;Feedback(FMath::Clamp(Amount+1,2,5));
 if(Firm.Homemade)Firm.BakedSales+=Count;
 if(!Stock)Firm.Homemade=0;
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
bool NearTools(FVector2D P)const{
 return FMath::Min((P-FVector2D(Station.Tray)).Size(),(P-FVector2D(Station.BagBase)).Size())<=235.;
}
void Handle(APlayerController* PC,Action Key,bool AtCart,bool Remote=false){
 FVector Eye;FRotator View;
 PC->GetPlayerViewPoint(Eye,View);
 const FVector Ray=View.Vector();
 const auto P=XY(PC->GetPawn());
 LookingGlass=AtCart;
 ByTools=NearTools(P);
 ByCart=AtCart;
 ToolTarget=0;
 double Best=.91;
 if(ByTools&&!Tip.Active())for(int I=1;I<=2;I++){
  const FVector Point=I==1?Station.Tray:Station.BagBase+FVector(0,0,12);
  const double Dot=Ray.Dot((Point-Eye).GetSafeNormal());
  if(Dot>Best){Best=Dot;ToolTarget=I;}
 }
 const bool Working=Station.Bread&&!Pushing&&!PhoneOpen&&!Stocking&&(Elapsed<Duration||Waiting>=0);
 if(!Working||(!AtCart&&!ByTools&&!LookingGlass)){
  Station.ResetTools();
  return;
 }
 if(Key==Action::Use){
  if((Goods.Unlocked&60)&&AimCooler(PC)){
   if(!Remote)ToggleCooler();
   return;
  }
  if(ToolTarget)Key=ToolTarget==1?Action::Tongs:Action::Bag;
  else if(!Remote&&LookingGlass&&Pane){
   OpenGlass=!OpenGlass;
   if(Notice==TEXT("Ön camı aç")||Notice==TEXT("Ön cama bak"))Until=0;
  }
 }
 if(ByTools&&!Tip.Active()){
  if(Key==Action::Tongs)Station.Tongs=!Station.Tongs;
  if(Key==Action::Bag)Station.Sack=!Station.Sack;
 }
 if(Key==Action::Pick&&!Remote&&AtCart&&(WantsDrink()||(BoxLeft&&!Tip.Active()&&AimCooler(PC)))){
  if(!CoolerReady())Say(TEXT("Alt dolaba bak · E ile aç"));
  else if(AimCooler(PC))CoolerAction(P,WantsDrink()?Extra():BoxDrink);
  else Say(TEXT("Alt dolaba bak · F ile içeceği al"));
  return;
 }
 if(Key==Action::Pick&&AtCart&&NeedNext()&&Stock>=Requested()&&Station.Sack&&Station.Tongs){
  if(!OpenGlass||Lift<.99)Say(TEXT("Ön camı aç"));
  else {ServiceOwner=LocalSlot;Until=0;Tip.Start(Waiting,Clock,Requests[Waiting].TipUntil);}
 }
 if(Tip.Active()&&!Tip.Bagging&&Key==Action::Pack){
  Tip.Bagging=true;Tip.ReadyAt=FMath::Max(Clock,Tip.PickedAt+.34)+TipOrder::WrapSeconds;
 }
 if(Key==Action::Give&&CanHandOver){
  if((NoSave&&!TillTest)||Test!=0)Sell(Waiting);
  else OfferPayment();
 }
}
void Serve(APlayerController* PC,bool AtCart,bool Simulate,bool Used=false){
 if(!MyService()){
  Station.ResetTools();CanHandOver=false;FocusBuyer=-1;
  LookingGlass=ByTools=ByCart=false;ToolTarget=0;
  if(Tip.Active())Rings[Stock-Tip.Reserved()]->SetActorHiddenInGame(true);
 }else if(!Paying()){
 const bool Available=(AtCart||Simulate)&&!Stocking&&!PhoneOpen&&Stock>0&&Waiting>=0&&(Elapsed<Duration||Waiting>=0);
 if(!Available&&Tip.Active()){ServiceOwner=-1;Tip={};ShowInventory();Say(TEXT("Teslim edilmedi · Simit stokta kaldı"));}
 CanHandOver=Available&&Filled();
 FocusBuyer=Available?Waiting:-1;
 Action Key=Action::None;
 if(PC->WasInputKeyJustPressed(EKeys::One))Key=Action::Tongs;
 else if(PC->WasInputKeyJustPressed(EKeys::Two))Key=Action::Bag;
 else if(!Used&&PC->WasInputKeyJustPressed(EKeys::E))Key=Action::Use;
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
