 // Included in Shop. Track requests before processing input so a key press
 // can only affect the customer selected on the previous frame.
 int FocusBuyer=-1;
 void Sell(int Index,bool Tipped){
  Station.Packed[Index]=Tipped;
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
 void Serve(APlayerController* PC,bool AtCart){
  for(int i=0;i<12;i++){
   const double D=(XY(Buyers[i])-SalesCounter).Size();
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
  const bool Prepare=!PhoneOpen&&PC->WasInputKeyJustPressed(EKeys::F);
  const bool Deliver=!PhoneOpen&&PC->WasInputKeyJustPressed(EKeys::R);
  const double SalesRadius=ServiceRadius();
  auto Eligible=[this](int Index){
   const auto& Order=Requests[Index];
   return !Near[Index]&&Clock+TipOrder::WrapSeconds<Order.TipUntil;
  };
  if(!Stocking&&!Tip.Active()&&AtCart&&Stock&&FocusBuyer>=0&&Prepare&&Eligible(FocusBuyer))
   Tip.Start(FocusBuyer,Clock,Requests[FocusBuyer].TipUntil);

  if(Tip.Active()){
   const int Index=Tip.Buyer;
   auto& Order=Requests[Index];
   const double D=Order.PreviousDistance;
   if(D<SalesRadius)Tip.PassedCounter=true;
   if(!AtCart||!Stock||Clock>=Tip.Deadline||D>=RequestRange||(Tip.PassedCounter&&D>ServeRange)){
    // A buyer who already reached the sales point pays the normal price.
    if(Tip.PassedCounter&&Stock)Sell(Index,false);
    else Say(!AtCart?TEXT("Arabadan uzaklaştın"):TEXT("Bahşiş süresi doldu"));
    Order.TipUntil=0;
    Tip={};
   }else if(Deliver&&Tip.CanDeliver(Clock,D)){
    Sell(Index,true);
    Tip={};
   }
  }
  FocusBuyer=Tip.Buyer;
  double Best=RequestRange;
  for(int i=0;i<12;i++){
   const double D=Requests[i].PreviousDistance;
   if(!Stocking&&D<SalesRadius&&!Near[i]&&Tip.Buyer!=i&&Tip.AvailableFor(i,Stock)>0)Sell(i,false);
   if(!Stocking&&!Tip.Active()&&AtCart&&D>=SalesRadius&&Eligible(i)&&D<Best){Best=D;FocusBuyer=i;}
   if(Holding[i]>Clock)Hands[i]->SetActorLocationAndRotation(Arm[i]->GetActorTransform().TransformPosition(FVector(0,0,-100)),Buyers[i]->GetActorRotation());
   else if(Holding[i]>0){Hands[i]->SetActorHiddenInGame(true);Holding[i]=0;}
   Station.Carry(i,Hands[i],Holding[i]>Clock);
  }
  if(!Stock)FocusBuyer=-1;
 }
 FString TipHint()const{
  if(FocusBuyer<0)return TEXT("Simit 15 TL   |   Otomatik satış   |   Bahşiş için arabada bekle");
  const auto& Order=Requests[FocusBuyer];
  const TCHAR* Action=!Tip.Active()?TEXT("F  Maşayla simit al"):
   !Tip.Ready(Clock)?TEXT("Kese kâğıdına konuyor…"):Order.PreviousDistance>ServeRange?
    TEXT("Hazır · Müşteriyi bekle"):TEXT("R  Keseyi teslim et");
  return FString::Printf(TEXT("%s   |   %.1f sn   |   +%d TL bahşiş"),Action,Order.TipUntil-Clock,TipValue);
 }
