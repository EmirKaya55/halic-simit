 // Included in Shop. Track requests before processing input so a key press
 // can only affect the customer selected on the previous frame.
 int FocusBuyer=-1;
 bool CanHandOver=false;
 void Sell(int Index,bool Tipped){
  Station.Packed[Index]=true;
  Near[Index]=true;
  auto& Order=Requests[Index];
  Order.Bought=true;
  Order.VisibleUntil=Clock+1.15;
  Rings[--Stock]->SetActorHiddenInGame(true);
  ++Sold;Cash+=15;
  Holding[Index]=Clock+8;
  Hands[Index]->SetActorHiddenInGame(false);
  if(Tipped){
   ++TipCount;Cash+=TipValue;
   Say(FString::Printf(TEXT("Simit +15 TL   |   Bahşiş +%d TL"),TipValue));
  }else Say(TEXT("Simit satıldı   +15 TL"));
 }
 void Serve(APlayerController* PC,bool AtCart,bool Simulate){
  for(int i=0;i<12;i++){
   const double D=(XY(Buyers[i])-SalesCounter-CartOffset).Size();
   auto& Order=Requests[i];
   // Early deliveries at 155–200 cm must survive the approach and reload.
   if(D>155.&&(D>=RequestRange||Holding[i]<=Clock))Near[i]=false;
   if(D>=RequestRange)Order={};
   else if(!Near[i]&&!Order.VisibleUntil&&D<Order.PreviousDistance){
    Order.VisibleUntil=Clock+3.4;
    Order.TipUntil=Clock+FMath::Min(3.,Duration-Elapsed);
   }
   Order.PreviousDistance=D;
  }
  const bool Prepare=Simulate||(!PhoneOpen&&PC->WasInputKeyJustPressed(EKeys::F));
  const bool Deliver=Simulate||(!PhoneOpen&&PC->WasInputKeyJustPressed(EKeys::R));
  const bool CanServe=(AtCart||Simulate)&&!Stocking&&!PhoneOpen&&Stock>0;
  const double Reach=100.+ServiceRadius();
  if(!Tip.Active()&&CanServe&&FocusBuyer>=0&&Prepare){
   const auto& Request=Requests[FocusBuyer];
   if(!Near[FocusBuyer]&&Request.PreviousDistance<RequestRange&&Request.VisibleUntil>Clock)
    Tip.Start(FocusBuyer,Clock,Request.TipUntil);
  }
  CanHandOver=false;
  if(Tip.Active()){
   const int Index=Tip.Buyer;
   const double Distance=Requests[Index].PreviousDistance;
   if(!CanServe||Distance>=RequestRange||Elapsed>=Duration){
    Tip={};
    Say(TEXT("Teslim edilmedi · Simit stokta kaldı"));
   }else{
    Requests[Index].VisibleUntil=Clock+1.15;
    CanHandOver=Tip.Ready(Clock)&&Distance<=ServeRange&&
     (Simulate||(XY(PC->GetPawn())-XY(Buyers[Index])).Size()<=Reach);
    if(Deliver&&CanHandOver){
     Sell(Index,Clock<Tip.Deadline);
     Tip={};
    }
   }
  }
  FocusBuyer=Tip.Buyer;
  double Best=RequestRange;
  for(int i=0;i<12;i++){
   const auto& Request=Requests[i];
   if(CanServe&&!Tip.Active()&&!Near[i]&&Request.VisibleUntil>Clock&&Request.PreviousDistance<Best){
    Best=Request.PreviousDistance;
    FocusBuyer=i;
   }
   if(Holding[i]>Clock)Hands[i]->SetActorLocationAndRotation(Arm[i]->GetActorTransform().TransformPosition(FVector(0,0,-100)),Buyers[i]->GetActorRotation());
   else if(Holding[i]>0){Hands[i]->SetActorHiddenInGame(true);Holding[i]=0;}
   Station.Carry(i,Hands[i],Holding[i]>Clock);
  }
  if(!Stock)FocusBuyer=-1;
 }
 FString TipHint()const{
  if(FocusBuyer<0)return TEXT("Simit 15 TL   |   Servis için arabanın yanında bekle");
  const auto& Order=Requests[FocusBuyer];
  const TCHAR* Action=!Tip.Active()?TEXT("F  Maşayla simit al"):
   !Tip.Ready(Clock)?TEXT("Kese kâğıdına konuyor…"):!CanHandOver?
    TEXT("Hazır · Müşteriye yaklaş"):TEXT("R  Keseyi teslim et");
  if(Clock>=Order.TipUntil)return FString::Printf(TEXT("%s   |   15 TL"),Action);
  return FString::Printf(TEXT("%s   |   %.1f sn   |   +%d TL bahşiş"),Action,Order.TipUntil-Clock,TipValue);
 }
