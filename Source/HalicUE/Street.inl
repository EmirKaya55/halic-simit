// One public event at a time. Delivery delays can overlap a square event.
enum class Street:uint8 {Quiet,Inspector,Rival,Match,Star,Posted,Approved,Missed};
Street News=Street::Quiet;
int SeenNews=0;
double NewsLeft=0,DelayLeft=0;
bool VIP=false;
TWeakObjectPtr<AActor> RivalStand,Inspector;
bool Rush()const{return Iftar()||News==Street::Match||News==Street::Posted;}
bool Checking()const{return News==Street::Inspector;}
void Present(FVector2D P){
 if(Licensed&&Checking()&&NearDisplay(P)&&!Closed&&!Pushing){
  News=Street::Approved;NewsLeft=5;Save();
 }
}
void StartNews(Street Kind){
 Ticket=false;News=Kind;
 NewsLeft=Checking()?32.:Kind==Street::Rival?72.:Kind==Street::Match?62.:75.;
 SeenNews|=1<<(int(Kind)-1);
 if(Checking()&&!Licensed){WriteTicket();return;}
 if(Kind==Street::Rival)NextBuyer=FMath::Max(NextBuyer,Clock+24.);
 if(Rush()||Kind==Street::Star)NextBuyer=Clock;
}
void StreetTick(double Dt){
 if(Checking()&&!Licensed)WriteTicket();
 if(!Trading()){
  if(!VIP){News=Street::Quiet;NewsLeft=0;}
  return;
 }
 if(!SeenNews&&NewsLeft<=0)NewsLeft=FMath::RandRange(38,65);
 NewsLeft=FMath::Max(0.,NewsLeft-Dt);
 if(NewsLeft>0||VIP)return;
 if(Checking()){News=Street::Missed;NewsLeft=18;return;}
 if(News!=Street::Quiet){
  News=Street::Quiet;NewsLeft=FMath::RandRange(45,72);return;
 }
 if(Elapsed>Duration-18||Pushing)return;
 if(SeenNews==15)SeenNews=0;
 TArray<int> Choices;
 for(int I=1;I<=4;I++)if(!(SeenNews&(1<<(I-1)))&&(I!=2||RivalStand.IsValid()))Choices.Add(I);
 if(Choices.IsEmpty()){SeenNews=0;return;}
 StartNews(Street(Choices[FMath::RandHelper(Choices.Num())]));
}
void CustomerGone(bool Served){
 if(VIP){
  VIP=false;
  if(Served){News=Street::Posted;NewsLeft=60;}
  else{News=Street::Quiet;NewsLeft=50;}
 }
 NextBuyer=Clock+(Rush()?FMath::RandRange(1,4):News==Street::Rival?FMath::RandRange(31,45):News==Street::Star?1:FMath::RandRange(15,30));
}
FString Bulletin(bool Guest)const{
 FString S;
 switch(News){
 case Street::Inspector:S=TEXT("Zabıta kontrolü · Tezgâhta L ile ruhsatı göster");break;
 case Street::Approved:S=TEXT("Ruhsat onaylandı");break;
 case Street::Missed:S=Ticket?TEXT("Ruhsatsız satış · 50 TL ceza · Belediyeden ruhsat al"):TEXT("Ruhsat gösterilmedi · Yeni siparişler durdu");break;
 case Street::Rival:S=TEXT("Rakip simitçi meydanda · Müşteriler seyrekleşti");break;
 case Street::Match:S=TEXT("Maç bitti · Taraftarlar simit almaya geliyor");break;
 case Street::Star:S=VIP?TEXT("Ünlü şef Ece geldi · Siparişini tamamla"):TEXT("Ünlü şef Ece yolda · Vitrini hazır tut");break;
 case Street::Posted:S=TEXT("Şef Ece paylaştı · «Haliç’te bu simidi deneyin!»");break;
 default:break;
 }
 if(!S.IsEmpty()&&!VIP)S+=FString::Printf(TEXT(" · %d sn"),FMath::CeilToInt(NewsLeft));
 if(DelayLeft>0)S+=FString::Printf(TEXT("  Kurye trafikte · %d sn"),FMath::CeilToInt(DelayLeft));
 return S.IsEmpty()?ShiftHint(Guest):S;
}
// The old checksum word is unused in v10. Store tenths of seconds under the current record CRC.
uint32 NewsBits()const{
 return uint32(News)|(uint32(SeenNews)<<3)|(uint32(VIP)<<7)|
  (uint32(FMath::CeilToInt(NewsLeft*10))<<8)|(uint32(FMath::CeilToInt(DelayLeft*10))<<19);
}
void ReadNews(uint32 Bits){
 News=Street(Bits&7);SeenNews=(Bits>>3)&15;VIP=(Bits&128)!=0;
 NewsLeft=((Bits>>8)&2047)*.1;DelayLeft=((Bits>>19)&1023)*.1;
}
void ShowNews(){
 if(RivalStand.IsValid()){
  RivalStand->SetActorHiddenInGame(News!=Street::Rival);
  RivalStand->SetActorEnableCollision(News==Street::Rival);
 }
 if(Inspector.IsValid()){
  const bool Inspecting=Checking()||(News==Street::Missed&&Ticket);
  Inspector->SetActorHiddenInGame(!Inspecting);
  if(Inspecting)Inspector->SetActorLocation(FVector(CartOffset,0)+FVector(-5975,Cart+200+Wing(),0));
 }
}
