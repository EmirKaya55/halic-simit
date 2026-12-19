// Included in Shop. All times are active game seconds.
// Keep the existing save, lighting and clock scale (3 game minutes per unit).
static constexpr double Duration=240.,ShiftSeconds=600.;
static constexpr uint32 Preparing=1u<<27,AfterHours=1u<<28;
bool OnDuty=false;
double NextBuyer=0;
bool Trading()const{return OnDuty&&Elapsed<Duration;}
// Compressed calendar: five days per month, starting in Ramadan.
bool Ramadan()const{return Day>0&&(Day-1)%60<5;}
bool Iftar()const{return Ramadan()&&Trading()&&Elapsed>=200&&Elapsed<227;}
FString Season()const{return Iftar()?TEXT("  |  İftar"):Ramadan()?TEXT("  |  Ramazan"):TEXT("");}
void AdvanceShift(double Dt){
 const bool Before=Iftar();
 if(Trading())Elapsed=FMath::Min(Duration,Elapsed+Dt*(Duration/ShiftSeconds));
 if(!Before&&Iftar())NextBuyer=Clock;
}
FString ShiftHint(bool Guest)const{
 if(Trading())return {};
 if(!OnDuty)return Guest?TEXT("Mesai için ev sahibi bekleniyor"):TEXT("Tezgâhta B ile mesaiye başla");
 if(Waiting>=0)return TEXT("Son müşteriyi tamamla");
 if(UnpaidCafe())return TEXT("Dükkânda ödenmemiş hesap var");
 return Guest?TEXT("Günü ev sahibi kapatacak"):TEXT("Tezgâhta B ile günü bitir");
}
int Day=1;
double Elapsed=0,LastWrite=0,LastSun=-1;
bool Closed=false,ReadOnly=false,WriteFailed=false,NoSave=false;
int Test=0;
uint64 Generation=0;
FString Prefix;
FVector Home;
FRotator HomeView;
TWeakObjectPtr<ULevelSequencePlayer> City;
TWeakObjectPtr<UDirectionalLightComponent> Sun;
TWeakObjectPtr<USkyLightComponent> Sky;
static constexpr int MaxTables=6;
static int TablesFor(int Flags){return Flags&128?6:Flags&64?4:2;}
int TableCount()const{return TablesFor(Cafe.Flags);}
static double TableX(int I){return I<2?224.:I<4?-184.:-446.;}
struct alignas(8) CafeData {
 int32 Flags=0,Net=0;
 TCHAR Name[17]{};
 static FString Letters(){return TEXT("ABCÇDEFGĞHIİJKLMNOÖPRSŞTUÜVYZQWX0123456789 -");}
 bool Valid()const{
  if(Flags<0||Flags>255||((Flags&128)&&!(Flags&64))||((Flags&192)&&(Flags&7)!=7)||(Flags&&!(Flags&1))||Net<0||Net>10000||Name[16])return false;
  for(TCHAR C:Name)if(C&&!Letters().Contains(FString::Chr(C),ESearchCase::CaseSensitive))return false;
  return !Flags||Name[0];
 }
} Cafe;
enum class PhaseD : uint8 { Empty, Enter, WaitingOrder, Ordered, Cooking, ReadyDish, Carry, Eating, Leave, WalkToPay, CashDue, CardDue, CashDesk, CardDesk, Change, Tapping, ExitCafe };
struct DiningSeat {
 float Time=0;
 PhaseD Step=PhaseD::Empty;
 uint8 Food=0,Carrier=0,Round=0;
 void Move(PhaseD Next,float Seconds=0){Step=Next;Time=Seconds;Carrier=0;}
 bool Desk()const{return Step==PhaseD::CashDesk||Step==PhaseD::CardDesk;}
 bool AtRegister()const{return Step>=PhaseD::WalkToPay&&Step<=PhaseD::Tapping;}
 bool Card()const{return Step==PhaseD::CardDue||Step==PhaseD::CardDesk||Step==PhaseD::Tapping;}
 int Price()const{return Food?25:10;}
 int PaidNote()const{return Food?50:20;}
 void Release(){
  if(Desk())Move(Card()?PhaseD::CardDue:PhaseD::CashDue);
  else if(Step==PhaseD::Carry)Move(PhaseD::ReadyDish);
 }
 bool Valid(int Flags)const{
  if(!(Time>=0&&Time<=60)||Step>PhaseD::ExitCafe||Food>1||Carrier>4||bool(Carrier)!=(Step==PhaseD::Carry||Desk()))return false;
  return Step==PhaseD::Empty||((Flags&7)==7&&(Flags&(16<<Food)));
 }
};
struct alignas(8) DiningState {
 DiningSeat Seats[MaxTables]{};
 uint32 OutdoorDirt=0;
 bool Valid(int Flags)const{
  int DeskCount=0,CarrierMask=0;
  if(OutdoorDirt>>(2*(TablesFor(Flags)-2)))return false;
  for(int I=0;I<MaxTables;I++){
   const auto& D=Seats[I];
   if(!D.Valid(Flags)||(I>=TablesFor(Flags)&&D.Step!=PhaseD::Empty))return false;
   if(D.AtRegister()&&++DeskCount>1)return false;
   if(D.Carrier){
    if(CarrierMask&(1<<D.Carrier))return false;
    CarrierMask|=1<<D.Carrier;
   }
  }
  return true;
 }
} Dining;
// Two bits per table in the save. Wiping itself is a live, uninterrupted action.
enum class SurfaceState : uint8 { Clean, Glass, Plate, Crumbs };
struct TableSurface {
 SurfaceState State=SurfaceState::Clean;
 float Progress=0;
 uint8 Cleaner=0;
 void Stop(){Progress=0;Cleaner=0;}
} Surfaces[MaxTables];
void LoadSurfaces(uint32 Bits,uint32 Outdoor=0){
 for(int I=0;I<MaxTables;I++){
  Surfaces[I].State=SurfaceState((I<2?Bits>>(22+2*I):Outdoor>>(2*(I-2)))&3);
  Surfaces[I].Stop();
 }
}
#include "Enterprise.inl"
struct Record {
 uint32 Magic,Version;
 uint64 Serial;
 int32 Date,Money,Count,Sales,Order,Waypoint;
 double Seconds,PlayerX,PlayerY,PlayerZ,Yaw,Pitch,CourierX,CourierY,Theta,Stride,Timeline;
 double HandTime[12];
 uint32 AtCart,Unloading;
 double OffsetX,OffsetY;
 uint32 Reserved,V6Checksum;
 double WalkPhase[12],Remaining;
 int32 Client,Tips;
 uint32 V7Checksum,Padding;
 ShopGoods Items;
 uint32 V8Checksum;
 Ledger Accounts;
 uint32 OldCRC; Enterprise Business; uint32 CRC10; CafeData Venue; uint32 CRC11; DiningState Tables; uint32 Checksum;
};
// Preview only until the player explicitly starts or continues.
Record PreviewSave{};
bool AtTitle=false,HasSave=false,UsedBackup=false;
static uint32 Digest(const Record& R){
 return FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,Checksum));
}
FString Slot(int I)const{return Prefix+FString::Printf(TEXT("-%d.sav"),I);}
bool Read(int I,Record& R)const{
 TArray<uint8> Bytes;
 // Versions 1–5 end with a CRC directly after AtCart.
 const int32 LegacyPayload=STRUCT_OFFSET(Record,Unloading);
 const int32 LegacySize=LegacyPayload+sizeof(uint32);
 const int64 Size=IFileManager::Get().FileSize(*Slot(I));
 const int32 OldEnd=STRUCT_OFFSET(Record,Tables)+2*sizeof(DiningSeat);
 const int32 Size14=OldEnd+8;
 const int32 Size11=STRUCT_OFFSET(Record,Tables);
 const int32 Size10=STRUCT_OFFSET(Record,Venue);
 const int32 Size9=STRUCT_OFFSET(Record,Business); const int32 Size8=STRUCT_OFFSET(Record,Accounts);
 const int32 Size7=STRUCT_OFFSET(Record,Items);
 const int32 Size6=STRUCT_OFFSET(Record,WalkPhase); if((Size!=Size14&&Size!=Size11&&Size!=Size10&&Size!=Size9&&Size!=Size8&&Size!=Size7&&Size!=Size6&&Size!=LegacySize&&Size!=int64(sizeof(Record)))||!FFileHelper::LoadFileToArray(Bytes,*Slot(I))||Bytes.Num()!=Size)return false;
 if(Size==LegacySize){
  uint32 LegacyCRC;
  FMemory::Memcpy(&LegacyCRC,Bytes.GetData()+LegacyPayload,sizeof(LegacyCRC));
  if(LegacyCRC!=FCrc::MemCrc32(Bytes.GetData(),LegacyPayload))return false;
  R={};
  FMemory::Memcpy(&R,Bytes.GetData(),LegacyPayload);
  if(R.Version<1||R.Version>5)return false;
  R.Unloading=R.Version==5;
 }else{
  R={};FMemory::Memcpy(&R,Bytes.GetData(),Size);
  if(Size==Size6){
   if(R.V6Checksum!=FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,V6Checksum))||R.Version!=6)return false;
  }else{
   if(Size==Size7){
    if(R.Version!=7||R.V7Checksum!=FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,V7Checksum)))return false;
   }else{
    // v12–14 ended with two seats, a CRC and four alignment bytes.
    if(Size==Size14){
     uint32 OldSum;FMemory::Memcpy(&OldSum,Bytes.GetData()+OldEnd,4);
     if(R.Version<12||R.Version>14||R.Venue.Flags>63||OldSum!=FCrc::MemCrc32(Bytes.GetData(),OldEnd))return false;
     R.Tables.Seats[2]={};
     R.Checksum=Digest(R);
     if(R.Version==14){R.Version=15;R.Checksum=Digest(R);}
    }else if(Size==sizeof(Record)&&R.Version!=15)return false;
    if(Size==Size14&&R.Version==13){
     if(R.Checksum!=Digest(R))return false;
     R.Padding&=~(15u<<22);
     for(int I=0;I<2;I++){
      const auto& D=R.Tables.Seats[I];
      if(D.AtRegister()||D.Step==PhaseD::ExitCafe)R.Padding|=uint32(1+D.Food)<<(22+2*I);
     }
     R.Version=15;R.Checksum=Digest(R);
    }else if(Size==Size14&&R.Version==12){
     if(R.Checksum!=Digest(R))return false;
     // Before v13 the meal had already been paid at delivery.
     for(auto& D:R.Tables.Seats){
      if(D.Step>PhaseD::Leave)return false;
      if(D.Step==PhaseD::Eating)D.Move(PhaseD::Leave,5);
     }
     R.Version=15;R.Checksum=Digest(R);
    }else if(Size==Size11){
     if(R.Version!=11||R.CRC11!=FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,CRC11)))return false;
     R.Version=15;R.Checksum=Digest(R);
    }else if(Size==Size10){
     if(R.Version!=10||R.CRC10!=FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,CRC10)))return false;
     R.Version=15;R.Checksum=Digest(R);
    }else if(Size==Size9){
     if(R.Version!=9||R.OldCRC!=FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,OldCRC)))return false;
     R.Version=15;R.Checksum=Digest(R);
    }else if(Size==Size8){
     if(R.Version!=8||R.V8Checksum!=FCrc::MemCrc32(&R,STRUCT_OFFSET(Record,V8Checksum)))return false;
     R.Version=15;R.Accounts=Ledger{};
     R.Accounts.Legacy=1;
     R.Checksum=Digest(R);
    }
    return ValidRecord(R);
   }
   if(!ValidQueue(R))return false;
  }
  if(R.Unloading>1)return false;
 }
 return ValidCommon(R);
}
bool ValidQueue(const Record& R)const{
 if(R.Client< -1||R.Client>=12||R.Tips<0||R.Tips>50000||!(R.Remaining>=0&&R.Remaining<=20.001))return false;
 for(double T:R.WalkPhase)if(!(T>=-27&&T<=27))return false;
 return true;
}
bool ValidRecord(const Record& R)const{
 if(R.Unloading>1)return false;
 if(!ValidBike(R)||R.Version!=15||!R.Tables.Valid(R.Venue.Flags)||!R.Venue.Valid()||!R.Business.Valid()||R.Business.BakedSales>R.Sales||!ValidLedger(R.Accounts)||R.Checksum!=Digest(R))return false;
 const auto& G=R.Items;
 const int Drink=(R.Padding>>5)&7,LeftInBox=(R.Padding>>8)&7;
 if(LeftInBox){
  if(Drink<2||Drink>5||LeftInBox>PackSize||!(G.Unlocked&(1<<Drink))||G.Units[Drink]>12-LeftInBox||G.Delivery>=2)return false;
 }else if(Drink)return false;
 if(G.Points<0||G.Points>10000000||G.Progress<0||G.Progress>=500||(G.Unlocked&~62))return false;
 if(G.Extra<0||G.Extra>5||G.Delivery<0||G.Delivery>5)return false;
 if(G.Extra&&(R.Client<0||G.Units[G.Extra]<1))return false;
 if(G.Delivery&&(!(G.Unlocked&(1<<G.Delivery))||G.Units[G.Delivery]>PackSize||(R.Order!=1&&R.Order!=2)))return false;
 for(int I=1;I<=5;++I)if(G.Units[I]<0||G.Units[I]>12||G.Today[I]<0||G.Today[I]>10000||(G.Units[I]&&!(G.Unlocked&(1<<I))))return false;
   if(!ValidQueue(R))return false;
 return ValidCommon(R);
}
bool ValidCommon(const Record& R)const{
 // Reserved bit 26 selects card. Bits 5..25 store payment stage, tender, locked tip and selected sum.
 if(R.Version>=7&&((R.Reserved>>5)&3u)){
  const int N=1+int((R.Reserved>>3)&3u),Bill=(R.Reserved>>7)&255,Sum=(R.Reserved>>18)&255;
  const int Price=R.Accounts.QuotePrice[0]*N+(R.Items.Extra?R.Accounts.QuotePrice[R.Items.Extra]:0);
  if(R.Client<0||R.Count<N||R.Unloading||((R.Reserved>>15)&7)>5)return false;
  if(R.Reserved&(1u<<26)){
   const uint32 PhaseCode=(R.Reserved>>5)&3u;
   if(PhaseCode==1||Bill||Sum>99||(PhaseCode==3&&Sum!=Price))return false;
  }else{
  if((Bill!=20&&Bill!=50&&Bill!=100&&Bill!=200)||Bill<=Price||Sum>Bill||Sum%5)return false;
  if(((R.Reserved>>5)&3u)==3&&Sum+Price!=Bill)return false;
  }
 }
 if(R.Magic!=0x484C4331||R.Serial==0)return false;
 if(R.Version==2&&(((R.AtCart>>12)&3u)>2||(R.AtCart>>14)>3))return false;
 if(R.Version>=4&&((R.AtCart>>12)&3u)>2)return false;
 // Bit 0: glass. Bits 1-2: crate tier. Bits 3-4: extra rings requested.
 // Old saves default to one ring per customer.
 if(R.Version>=7&&R.Client>=0&&((R.Reserved>>3)&3u)>2)return false;
 const int Level=R.Version==2||R.Version>=4?int((R.AtCart>>12)&3u):0;
 const int CrateStep=R.Version>=7?int((R.Reserved>>1)&3u):0;
 if(CrateStep>Level)return false;
 if(R.Date<1||R.Date>1000000||R.Money<0||R.Count<0||R.Count>(R.Unloading?CapacityAt(CrateStep)-1:CapacityAt(Level))||R.Sales<0||R.Sales>10000||R.Order<0||R.Order>3||R.Waypoint<0||R.Waypoint>4)return false;
 if(R.Version>=3&&(R.AtCart>>16)>uint32(R.Sales))return false;
 for(double V:{R.Seconds,R.PlayerX,R.PlayerY,R.PlayerZ,R.Yaw,R.Pitch,R.CourierX,R.CourierY,R.Theta,R.Stride,R.Timeline,R.OffsetX,R.OffsetY})
  if(!FMath::IsFinite(V)||FMath::Abs(V)>1.e6)return false;
 for(double V:R.HandTime)if(!(V>=0&&V<=8.01))return false;
 return R.Seconds>=0&&R.Seconds<=Duration&&R.Timeline>=0&&R.Timeline<=55;
}
void Snapshot(Record& R,APlayerController* PC)const{
 R.Magic=0x484C4331;R.Version=15;R.Business=Firm;R.Venue=Cafe;R.Tables=Dining;R.Accounts=Book;R.Items=Goods;R.Serial=Generation+1;
 R.Reserved=(OpenGlass?1u:0u)|(uint32((PaidBatch-BaseBatch)/StepBatch)<<1);if(Waiting>=0)R.Reserved|=uint32(Requested()-1)<<3;
 R.Reserved|=PaymentBits();
 if(CoolerOpen)R.Reserved|=1u<<29;
 if(!OnDuty)R.Reserved|=Preparing;
 if(!Closed&&Elapsed>=Duration)R.Reserved|=AfterHours;
 R.Padding=uint32(FMath::Clamp(FMath::CeilToInt(NextBuyer-Clock),0,45));
 // Low five bits store the queue delay. The next six persist a partial drink crate.
 R.Padding=(R.Padding&31u)|((R.Padding>>5)<<11);R.V6Checksum=NewsBits();R.Padding|=1u<<31;
 R.Padding|=(uint32(Licensed)<<12)|(uint32(Ticket)<<13)|(uint32(Fines/Fine)<<14);
 for(int I=0;I<2;I++)R.Padding|=uint32(Surfaces[I].State)<<(22+2*I);
 R.Tables.OutdoorDirt=0;
 for(int I=2;I<TableCount();I++)R.Tables.OutdoorDirt|=uint32(Surfaces[I].State)<<(2*(I-2));
 R.Padding|=uint32(BoxDrink<<5)|uint32(BoxLeft<<8);
 R.Padding|=uint32(FerryBuyer+1)<<26;if(MetFerry)R.Padding|=1u<<30;
 R.Unloading=Stocking;R.OffsetX=CartOffset.X;R.OffsetY=CartOffset.Y;
 R.Date=Day;R.Seconds=Elapsed;R.Money=Cash;R.Count=Stock;R.Sales=Sold;
 const auto P=PC->GetPawn()->GetActorLocation();
 const auto View=PC->GetControlRotation();
 R.PlayerX=P.X;R.PlayerY=P.Y;R.PlayerZ=P.Z;R.Yaw=View.Yaw;R.Pitch=View.Pitch;
 R.Order=int(State);R.Waypoint=Dest;R.CourierX=Pos.X;R.CourierY=Pos.Y;R.Stride=Phase;R.Theta=Angle;
 // Bits 0–11 track customers. Bits 12–15 hold cart level and daily spend; the upper 16 hold legacy tip counts.
 R.AtCart=(uint32(CartLevel)<<12)|(uint32(UpgradeSpend/120)<<14);
 R.Tips=TipTotal;R.Client=Waiting;R.Remaining=Left();
 for(int I=0;I<12;I++)R.WalkPhase[I]=Walkers[I].Phase;
 if(City.IsValid())R.Timeline=City->GetCurrentTime().AsSeconds();
 for(int i=0;i<12;i++){
  if(Near[i])R.AtCart|=1u<<i;
  R.HandTime[i]=FMath::Max(0.,Holding[i]-Clock);
 }
 StoreBike(R);R.Checksum=Digest(R);
}
void Save(){
 if(AtTitle||!Ready||ReadOnly||NoSave||!World.IsValid())return;
 auto* PC=World->GetFirstPlayerController();
 if(!PC||!PC->GetPawn())return;
 LastWrite=Clock;
 Record R{};
 Snapshot(R,PC);
 const int Index=int(R.Serial%2);
 Record Other{};
 if(Read(Index,Other)&&Other.Serial>Generation){ReadOnly=true;return;}
 TArray<uint8> Data;
 Data.Append(reinterpret_cast<const uint8*>(&R),sizeof(R));
 const FString Path=Slot(Index),Tmp=Path+TEXT(".tmp");
 auto& Files=IFileManager::Get();
 WriteFailed=!FFileHelper::SaveArrayToFile(Data,*Tmp)||!Files.Move(*Path,*Tmp,true);
 if(!WriteFailed)Generation=R.Serial;
}
void Freeze(APlayerController* PC,bool Stop){
 PC->SetIgnoreMoveInput(Stop);PC->SetIgnoreLookInput(Stop);
 if(Stop)PC->GetPawn()->DisableInput(PC);else PC->GetPawn()->EnableInput(PC);
 if(City.IsValid()){
  if(Stop)City->Pause();else City->Play();
 }
 if(Stop)Label(3,TEXT(""));
}
void BeginDay(APlayerController* PC){
 Rider=-1;ArchiveDay();Firm.ResetDay();Cafe.Net=0;Dining={};
 Freeze(PC,false);
 UpgradeSpend=0;TipTotal=0;if(Waiting>=0)Depart(Waiting,false);ServiceOwner=-1;Tip={};FocusBuyer=-1;
 for(auto& Total:Goods.Today)Total=0;
 Ticket=false;Fines=0;News=Street::Quiet;NewsLeft=0;SeenNews=0;VIP=false;ShowNews();
 ++Day;OnDuty=false;NextBuyer=0;Elapsed=0;Sold=0;Closed=false;Until=0;
 for(auto& Request:Requests)Request={};
 PC->GetPawn()->TeleportTo(Home,HomeView,false,true);
 PC->SetControlRotation(HomeView);
 UpdateSun();
 Save();
}
void UpdateSun(){
 if(FMath::Abs(Elapsed-LastSun)<.12&&LastSun>=0)return;
 LastSun=Elapsed;
 const double T=Elapsed/Duration;
 const float Noon=float(FMath::Sin(UE_DOUBLE_PI*T));
 const float Dusk=float(FMath::SmoothStep(.66,1.,T));
 const float Night=FMath::SmoothStep(.91f,1.f,float(T));
 if(Sun.IsValid()){
  Sun->SetWorldRotation(FRotator(-28-33*Noon+20*Dusk,-48+157*T,0));
  Sun->SetIntensity((8.f+3.6f*Noon-4.7f*Dusk-2.85f*Night)*(1.f-.20f*Weather(7+int(Elapsed/20.))));
  Sun->SetLightColor(FLinearColor(1,.91f+.075f*Noon-.38f*Dusk,.79f+.18f*Noon-.52f*Dusk));
 }
 if(Sky.IsValid())Sky->SetIntensity(2.15f-.15f*Noon-.65f*Dusk-.88f*Night);
}
void Resume(APlayerController* PC,bool Skip,bool ProbeMenu){
 UWorld* W=World.Get();
 Home=PC->GetPawn()->GetActorLocation();HomeView=PC->GetControlRotation();
 for(TActorIterator<ALevelSequenceActor> It(W);It;++It){City=It->GetSequencePlayer();break;}
 for(TActorIterator<AActor> It(W);It;++It){
  if(auto* L=It->FindComponentByClass<UDirectionalLightComponent>()){
   if(L->CastShadows)Sun=L;
  }
  if(auto* S=It->FindComponentByClass<USkyLightComponent>())Sky=S;
 }
 SetupWalkers();NoSave=Skip;
 if(Skip){OnDuty=true;return;}
 FParse::Value(FCommandLine::Get(),TEXT("HalicGunTest="),Test);
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("SaveGames");
 IFileManager::Get().MakeDirectory(*Dir,true);
 Prefix=Dir/(Test?TEXT("TestDay02"):W->WorldType==EWorldType::PIE?TEXT("EditorDay"):TEXT("Halic"));
 AtTitle=!Test;
 if(ProbeMenu)Prefix=Dir/TEXT("TitleMenuQA");
 Record A{},B{};
 const bool ExistsA=IFileManager::Get().FileExists(*Slot(0)),ExistsB=IFileManager::Get().FileExists(*Slot(1));
 const bool GoodA=Read(0,A),GoodB=Read(1,B);
 if(!GoodA&&!GoodB){
  ReadOnly=ExistsA||ExistsB;
  if(!AtTitle&&!ReadOnly)Save();
  return;
 }
 HasSave=true;
 PreviewSave=GoodA&&(!GoodB||A.Serial>B.Serial)?A:B;
 Generation=PreviewSave.Serial;
 UsedBackup=(ExistsA&&!GoodA)||(ExistsB&&!GoodB);
 if(!AtTitle)RestoreDay(PC);
}
void RestoreDay(APlayerController* PC){
 const Record& R=PreviewSave;
 ReadBike(R,false);PoseBike();
 Goods=R.Items;Book=R.Accounts;Firm=R.Business;Cafe=R.Venue;Dining=R.Tables;LoadSurfaces(R.Padding,R.Tables.OutdoorDirt);
 for(auto& D:Dining.Seats)if(D.Carrier>1||D.Desk())D.Release();
 SyncCafe();SyncOutlets();
 if(R.Version<9||Book.Legacy==1){
  Book.Revenue=R.Sales*15+ExtraTotal(false);
  Book.Legacy=2;
 }
 if(R.Version<8)Earn(R.Sales*15);
 Generation=R.Serial;Day=R.Date;Elapsed=R.Seconds;
 OnDuty=!(R.Reserved&Preparing);
 NextBuyer=Clock+FMath::Min((R.Padding&31u)|((R.Padding>>11&1u)<<5),45u);
 if(R.Version>=10&&(R.Padding>>31)){ReadNews(R.V6Checksum);LoadPermit(R.Padding);}
 BoxDrink=(R.Padding>>5)&7;BoxLeft=(R.Padding>>8)&7;
 Closed=Elapsed>=Duration&&!(R.Reserved&AfterHours);
 TipTotal=R.Version>=7?R.Tips:(R.Version>=3?int(R.AtCart>>16)*5:0);
 if(R.Version>=7){
  CoolerOpen=(R.Reserved&(1u<<29))!=0;Shutter=CoolerOpen?1.:0.;
  OpenGlass=(R.Reserved&1)!=0;Lift=OpenGlass?1.:0.;SlideGlass(0);
  for(int I=0;I<12;I++)Walkers[I].Phase=R.WalkPhase[I];
  ReadHarbour(R.Padding);PreviousHarbourTime=R.Timeline;
  Waiting=R.Client;
  if(Waiting>=0){
   Requests[Waiting].VisibleUntil=Requests[Waiting].TipUntil=Clock+R.Remaining;
   Requests[Waiting].Quantity=FMath::Clamp(1+int((R.Reserved>>3)&3u),1,FMath::Max(1,R.Count));
  }
 }
 const bool HasCartUpgrades=R.Version==2||R.Version>=4;
 PaidBatch=R.Version>=7?CapacityAt(int((R.Reserved>>1)&3u)):BaseBatch;
 CartLevel=HasCartUpgrades?int((R.AtCart>>12)&3u):0;
 UpgradeSpend=HasCartUpgrades?120*int((R.AtCart>>14)&3u):0;
 PlaceCart(FVector2D(R.OffsetX,R.OffsetY));
 UpdateDisplay();
 Cash=R.Money;Stock=R.Count;Sold=R.Sales;
 if(R.Unloading)BeginStocking();
 State=Job(R.Order);Dest=R.Waypoint;Pos=FVector2D(R.CourierX,R.CourierY);Angle=R.Theta;Phase=R.Stride;
 if(City.IsValid())City->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(float(R.Timeline),EUpdatePositionMethod::Jump));
 for(int i=0;i<12;i++){
  Near[i]=(R.AtCart&(1u<<i))!=0;Holding[i]=R.HandTime[i];
  Hands[i]->SetActorHiddenInGame(Holding[i]<=0);
 }
 ShowInventory();
 Station.ResetTools();
 if(R.Version>=7)RestorePayment(R.Reserved);
 if(State!=Job::Idle){
  Pose();
  for(int i=0;i<12;i++)Runner[i]->SetActorHiddenInGame(i==11&&State==Job::Returning);
 }
 if(R.PlayerZ>0&&R.PlayerZ<10000){
  PC->GetPawn()->TeleportTo(FVector(R.PlayerX,R.PlayerY,R.PlayerZ),FRotator(0,R.Yaw,0),false,false);
  PC->SetControlRotation(FRotator(R.Pitch,R.Yaw,0));
 }
 if(Closed)Freeze(PC,true);
 UpdateSun();
 Say(UsedBackup?TEXT("Yedek kayıt yüklendi"):TEXT("Kayıttan devam ediliyor"));
}
int DailyProfit()const{return Book.Revenue+TipTotal-Expenses();}
void Run(APlayerController* PC,double Dt,bool TestClose=false){
 if(NoSave){Tick(PC,Dt);return;}
 if(Closed){
  if(PC->WasInputKeyJustPressed(EKeys::Enter))BeginDay(PC);
  else return;
 }
 int OldCash=Cash,OldStock=Stock;
 Job OldState=State;
 const bool Press=PC->WasInputKeyJustPressed(EKeys::B)&&!PhoneOpen&&!TillOpen&&!Pushing;
 const bool Counter=(Press&&AtDisplay(PC))||(Test&&TestClose);
 if(Press&&!Counter)Say(TEXT("Tezgâha yaklaş"));
 if(Counter&&!OnDuty){OnDuty=true;NextBuyer=Clock+4;Save();}
 const bool EndRequest=Counter&&Elapsed>=Duration&&Waiting<0&&!Paying();
 if(EndRequest&&UnpaidCafe())Say(TEXT("Önce dükkândaki hesapları kapat"));
 const bool Finish=EndRequest&&!UnpaidCafe();
 AdvanceShift(Dt);StreetTick(Dt);BranchTrade();
 Tick(PC,Dt);
 UpdateSun();
 if(Finish){
  ReleaseCart();
  ServiceOwner=-1;Tip={};FocusBuyer=-1;
  if(Stocking)UpdateStocking(PC,false,0);
  Station.ResetTools();
  ShowInventory();
  for(auto& Surface:Surfaces)Surface.Stop();
  Dining={};Settle();Elapsed=Duration;SetPhone(false);Closed=true;Freeze(PC,true);Save();
 }else if(Clock-LastWrite>=1||Cash!=OldCash||Stock!=OldStock||State!=OldState)Save();
 if(WriteFailed||ReadOnly)Label(2,TEXT("Kayıt yapılamadı. Önceki dosyalar korundu."));
}
