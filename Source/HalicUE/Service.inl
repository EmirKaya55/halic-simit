int FocusBuyer=-1;
bool CanHandOver=false;
void Sell(int I){
 const int Amount=Bonus();
 Station.Packed[I]=true;Near[I]=true;
 Rings[--Stock]->SetActorHiddenInGame(true);
 ++Sold;Cash+=15+Amount;
 TipTotal+=Amount;
 Holding[I]=Clock+8;
 Hands[I]->SetActorHiddenInGame(false);
 Depart(I,true);
 Say(FString::Printf(TEXT("Simit +15 TL   |   Bahşiş +%d TL"),Amount));
}
void Serve(APlayerController* PC,bool AtCart,bool Simulate){
 const bool Available=(AtCart||Simulate)&&!Stocking&&!PhoneOpen&&Stock>0&&Waiting>=0&&Elapsed<Duration;
 if(!Available&&Tip.Active()){Tip={};Say(TEXT("Teslim edilmedi · Simit stokta kaldı"));}
 if(Available&&FocusBuyer==Waiting&&!Tip.Active()&&(Simulate||PC->WasInputKeyJustPressed(EKeys::F)))
  Tip.Start(Waiting,Clock,Requests[Waiting].TipUntil);
 CanHandOver=Tip.Active()&&Tip.Ready(Clock)&&(Simulate||(XY(PC->GetPawn())-XY(Buyers[Waiting])).Size()<=100.+ServiceRadius());
 if(CanHandOver&&(Simulate||PC->WasInputKeyJustPressed(EKeys::R)))Sell(Waiting);
 FocusBuyer=Available?Waiting:-1;
 for(int I=0;I<12;I++){
  if(Holding[I]>Clock)Hands[I]->SetActorLocationAndRotation(Arm[I]->GetActorTransform().TransformPosition(FVector(0,0,-100)),Buyers[I]->GetActorRotation());
  else if(Holding[I]>0){Hands[I]->SetActorHiddenInGame(true);Holding[I]=0;}
  Station.Carry(I,Hands[I],Holding[I]>Clock);
 }
}
FString TipHint()const{
 if(Steps.IsEmpty())return TEXT("Yaya hareket dosyası yüklenemedi");
 if(FocusBuyer<0)return TEXT("Simit 15 TL   |   Servis için arabanın yanında bekle");
 return !Tip.Active()?TEXT("F  Maşayla simit al"):!Tip.Ready(Clock)?TEXT("Paketleniyor…"):!CanHandOver?TEXT("Müşteriye yaklaş"):TEXT("R  Keseyi teslim et");
}
