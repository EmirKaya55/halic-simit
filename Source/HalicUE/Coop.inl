// Private IPv4 co-op. Each datagram contains a complete snapshot or one
// acknowledged command. Only the host changes stock, sales and the save.
struct FHalicRoom {
 using Shop=Halic::Shop;
 using Payment=Shop::Payment;
 static constexpr int Port=27841;
 struct Body {
  float X=0,Y=0,Z=0,Yaw=0;
  bool Valid()const{return FMath::Abs(X)<100000&&FMath::Abs(Y)<100000&&FMath::Abs(Z)<50000&&FMath::Abs(Yaw)<720;}
  FVector At()const{return {X,Y,Z};}
 };
 struct Header {FGuid Key;uint32 Magic=0x48432900,Seq=0;};
 struct Input {
  Header H;Body Me;uint32 Id=0;int32 Command=0,Value=0,Buyer=-1,Tools=0,Wiping=0;
 };
 struct Frame {
  Header H;Shop::Record Data;Body All[4];
  uint32 Ack=0,Rejected=0;int32 Visitors=0,Owner=-1,Slot=0,Mask=0,Pause=0,Picked=0,Bagging=0;
  uint8 WipePct[Shop::MaxTables]{},Wiper[Shop::MaxTables]{};float Remaining=0,Tap=0;Shop::Visit Treat{};float Delays[5]{};
 };
 static_assert(sizeof(Frame)<1200);
#include "SteamRoom.inl"
 struct Peer {
  Endpoint Addr;
  Body Where;
  double Seen=0;
  uint32 Last=0,Ack=0,Rejected=0;
  int Tools=0;bool Wiping=false;
  UProceduralMeshComponent* Held[3]{};
  AStaticMeshActor* Parts[11]{};
  FVector Smooth=FVector::ZeroVector;
  double Walk=0;
 };
 Peer Players[4];
 struct RemovedPeer {Endpoint Addr;double Until;};
 TArray<RemovedPeer> Removed;
 static const char* SeatKey(int I){
  static const char* Keys[]={"host","seat1","seat2","seat3"};
  return Keys[I];
 }
 FString PlayerName(int I)const{
  if(Lobby.IsValid()){
   uint64 Id=Owner;
   if(I>0)Id=Host?Players[I].Addr.User:FCStringAnsi::Strtoui64(SteamMatchmaking()->GetLobbyData(Lobby,SeatKey(I)),nullptr,10);
   if(I==Slot)Id=SteamUser()->GetSteamID().ConvertToUint64();
   if(Id){
    FString Nick=UTF8_TO_TCHAR(SteamFriends()->GetFriendPersonaName(CSteamID(Id)));
    Nick.ReplaceInline(TEXT("\n"),TEXT(" "));Nick.ReplaceInline(TEXT("\r"),TEXT(" "));
    Nick.TrimStartAndEndInline();
    if(!Nick.IsEmpty()&&Nick!=TEXT("[unknown]"))return Nick.Left(32);
   }
  }
  return FString::Printf(TEXT("Oyuncu %d"),I+1);
 }
 ISocketSubsystem* Net=nullptr;
 FSocket* Socket=nullptr;
 FGuid Key;
 TArray<FString> Addresses;
 int Index=0,Slot=0,Mask=0,Typed=0,LastBuyer=-1;
 bool LocalMenu=false,Host=false,Joined=false,Paused=false,Backing=false,QA=false;
 double Sent=0,Started=0,LastSeen=0,MessageUntil=0,LastPlace=0;
 uint32 Sequence=0,LastFrame=0;
 Input Pending{};
 FString Message;
 void Tell(FString S){Message=S;MessageUntil=FPlatformTime::Seconds()+5;}
 static bool Private(uint32 A){
  return (A>>24)==10||(A>>24)==127||(A>>20)==0xac1||(A>>16)==0xc0a8||(A>>22)==0x191;
 }
 static uint32 IP(const FInternetAddr& A){uint32 N=0;A.GetIp(N);return N;}
 static bool Same(const FInternetAddr& A,const FInternetAddr& B){return IP(A)==IP(B)&&A.GetPort()==B.GetPort();}
 void Close(){
  Removed.Reset();DropLobby();
  if(Socket){Socket->Close();Net->DestroySocket(Socket);Socket=nullptr;}
  for(auto& P:Players){
   for(auto* A:P.Parts)if(IsValid(A))A->Destroy();
   P=Peer{};
  }
  Mask=Slot=Index=Typed=0;LastFrame=Sequence=0;Pending=Input{};
  Addresses.Reset();Host=Joined=Paused=false;Sent=0;
 }
 bool Start(bool Hosting,FString Code=TEXT("")){
  Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
  if(!Net||Socket)return false;
  auto Addr=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
  if(Hosting){
   Key=FGuid::NewGuid();
   TArray<TSharedPtr<FInternetAddr>> List;
   Net->GetLocalAdapterAddresses(List);
   for(auto& A:List)if(A.IsValid()&&A->GetProtocolType()==FNetworkProtocolTypes::IPv4&&Private(IP(*A))&&(IP(*A)>>24)!=127){
    FString S=A->ToString(false);
    if((IP(*A)>>22)==0x191)Addresses.Insert(S,0);else Addresses.AddUnique(S);
   }
   if(Addresses.IsEmpty()&&!QA){Tell(TEXT("Yerel ağ veya VPN adresi bulunamadı"));return false;}
   if(QA)Addresses.Add(TEXT("127.0.0.1"));
  }else{
   FString Left,Right;bool Valid=false;
   if(Code.Len()>80||!Code.TrimStartAndEnd().StartsWith(TEXT("HALIC24-"))){Tell(TEXT("Önce HALIC24 davetini kopyala"));return false;}
   Code=Code.TrimStartAndEnd().Mid(8);
   if(Code.Split(TEXT("-"),&Left,&Right)&&FGuid::ParseExact(Right,EGuidFormats::Digits,Key)&&Key.IsValid())Addr->SetIp(*Left,Valid);
   if(!Valid||!Private(IP(*Addr))){Tell(TEXT("Davet geçersiz · Aynı ağ veya VPN gerekli"));return false;}
   Addr->SetPort(Port);Players[0].Addr.Lan=Addr;
  }
  Socket=Net->CreateSocket(NAME_DGram,TEXT("HalicCoop"),FNetworkProtocolTypes::IPv4);
  auto Bind=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
  Bind->SetAnyAddress();if(QA)Bind->SetIp(0x7f000001);Bind->SetPort(Hosting?Port:0);
  if(!Socket||!Socket->SetNonBlocking(true)||!Socket->Bind(*Bind)){
   Close();Tell(TEXT("Oda açılamadı · UDP 27841 kullanımda olabilir"));return false;
  }
  Host=Hosting;Mask=1;Started=LastSeen=FPlatformTime::Seconds();
  Pending.H.Key=Key;MessageUntil=0;return true;
 }
 FString Invite()const{return TEXT("HALIC24-")+Addresses[Index]+TEXT("-")+Key.ToString(EGuidFormats::Digits);}
 void Copy(){
  FPlatformApplicationMisc::ClipboardCopy(*Invite());
  Tell(TEXT("Davet kopyalandı · ")+Addresses[Index]+TEXT(" · F9 adres değiştir"));
 }
 template<class T> void Send(const T& Packet,const Endpoint& To,bool Reliable=false){
  if(To.User){
   SteamNetworkingIdentity Id;Id.SetSteamID64(To.User);
   SteamNetworkingMessages()->SendMessageToUser(Id,&Packet,sizeof(T),(Reliable?k_nSteamNetworkingSend_Reliable:k_nSteamNetworkingSend_Unreliable)|k_nSteamNetworkingSend_AutoRestartBrokenSession,Channel);
   return;
  }
  const auto& Addr=*To.Lan;
  int32 Bytes=0;Socket->SendTo(reinterpret_cast<const uint8*>(&Packet),sizeof(T),Bytes,Addr);
 }
 void Action(Shop& G,const Input& In,APlayerController* PC,int Sender){
  // Guest phone actions are sequenced like sales. Never apply a client balance or price.
  if(In.Command==21){
   if(Paused||G.Closed||G.AtTitle||G.Pushing||Sender<1||Sender>3)return;
   const int Hit=In.Value,Id=In.Buyer;
   if(Hit==1&&Id>=0&&Id<=5){
    if(Id)G.OrderGoods(Id);else G.OrderBatch();
   }else if(Hit==2&&Id>=0&&Id<=5){
    if(Id)G.Unlock(Id);else G.UpgradeCart();
   }else if(Hit==30||Hit==31||(Hit>=40&&Hit<=42)||(Hit>=50&&Hit<62))G.Manage(Hit);
   else if(Hit>=70&&Hit<=78)G.Expand(Hit);
   return;
  }
  if(In.Command>=18&&In.Command<=20){
   if(Paused||!G.FreightAction(Sender,{In.Me.X,In.Me.Y},In.Command,In.Value,In.Buyer))Players[Sender].Rejected=In.Id;
   return;
  }
  if(In.Command==17){
   if(!Paused)G.DeskAction({In.Me.X,In.Me.Y},Sender,In.Value,In.Buyer);
   return;
  }
  if(In.Command==16){
   if(!Paused)G.DineAction({In.Me.X,In.Me.Y},Sender,In.Value);
   return;
  }
  if(In.Command==15){if(!Paused)G.IssuePermit({In.Me.X,In.Me.Y});return;}
  if(In.Command==14){if(!Paused)G.Present({In.Me.X,In.Me.Y});return;}
  if(In.Command>=10&&In.Command<=12){
   if(Paused||!G.Meet(In.Command,In.Value,Sender,In.Me.At(),In.Me.Yaw))Players[Sender].Rejected=In.Id;
   return;
  }
  if(G.ServiceOwner>=0&&G.ServiceOwner!=Sender)return;
  if(G.Closed||G.Pushing||G.PhoneOpen||Paused||!In.Command)return;
  const FVector2D P(In.Me.X,In.Me.Y);
  const bool Near=G.NearDisplay(P);
  if(G.Paying()){
   if(In.Buyer!=G.Waiting||G.TillOpen)return;
   if(In.Command==7)G.StartCheckout(P,Sender);
   else if(In.Command==1&&G.InCashRange(P)&&G.Pay==Payment::Offered)G.TakeCash(Sender);
   else if(In.Command==5&&G.Pay==Payment::Counting&&G.InTillRange(P)){
    const int Correct=G.CardOrder()?G.Due():G.Tender-G.Due();
    if(In.Value==Correct&&(G.ServiceOwner==Sender||G.StartCheckout(P,Sender))){G.Selected=Correct;G.Pay=Payment::Returning;G.TapTime=0;G.Save();}
   }else if(In.Command==4&&(G.InCashRange(P)||G.InTillRange(P))&&!G.CardOrder()&&G.Pay==Payment::Returning)G.Sell(G.Waiting);
   return;
  }
  if(In.Command==1){
   if(G.NearCourier(P)){G.Interact(false,true);return;}
   if(G.AtBakery(P)){G.OrderBatch();return;}
   if(Near&&!G.Stocking)G.OpenGlass=!G.OpenGlass;
   return;
  }
  if(!Near)return;
  if(In.Command==13&&G.NearCooler(P)){G.ToggleCooler();return;}
  if(In.Command==8){
   if(!G.Tip.Active()||(In.Buyer==G.Waiting&&G.Left()>0&&G.ServiceOwner==Sender))G.CoolerAction(P,In.Value);
   return;
  }
  if(In.Command==6&&G.Stocking){
   if(G.Clock-LastPlace>=.41){LastPlace=G.Clock;G.UpdateStocking(PC,true,.42);G.UpdateStocking(PC,false,0);}
   return;
  }
  if(G.Waiting<0||In.Buyer!=G.Waiting||G.Stocking||G.Stock<G.Requested()||G.Left()<=0)return;
  if(In.Command==2&&Players[Sender].Tools==3&&G.NeedNext()&&G.OpenGlass){
   G.ServiceOwner=Sender;G.Tip.Start(G.Waiting,G.Clock,G.Requests[G.Waiting].TipUntil);
  }else if(In.Command==3&&G.Tip.Active()&&!G.Tip.Bagging){
   G.Tip.Bagging=true;G.Tip.ReadyAt=G.Clock+.65;
  }else if(In.Command==4&&G.Filled())G.OfferPayment();
 }
 void Accept(Shop& G,APlayerController* PC,const Input& In,const Endpoint& From,double Now){
  if(!In.Me.Valid()||(!From.User&&!Private(IP(*From.Lan))))return;
  Removed.RemoveAll([Now](const RemovedPeer& PeerInfo){return Now>=PeerInfo.Until;});
  for(const auto& EntryInfo:Removed)if(EntryInfo.Addr.Matches(From)){
   if(In.Command!=9){Frame End{};End.H.Key=Key;End.Slot=-3;Send(End,From);}
   return;
  }
  int I=1;
  for(;I<4;I++)if(Players[I].Addr&&Players[I].Addr.Matches(From))break;
  if(I==4&&In.Command==9)return;
  if(I==4)for(I=1;I<4&&Players[I].Addr;I++){}
  if(I==4){Frame Full{};Full.H.Key=Key;Full.Slot=-1;Send(Full,From);return;}
  Peer& P=Players[I];
  if(In.H.Seq<=P.Last)return;
  if(!P.Addr&&From.User)SteamMatchmaking()->SetLobbyData(Lobby,SeatKey(I),TCHAR_TO_UTF8(*FString::Printf(TEXT("%llu"),(unsigned long long)From.User)));
  P.Where=In.Me;P.Addr=From;P.Seen=Now;P.Last=In.H.Seq;Mask|=1<<I;
  if(In.Command==9){P.Seen=-100;return;}
  const FVector2D Pos(In.Me.X,In.Me.Y);
  P.Wiping=In.Wiping==1&&!Paused;
  if(G.NearTools(Pos))P.Tools=In.Tools&3;
  else if(G.NearDisplay(Pos))P.Tools&=In.Tools;
  else P.Tools=0;
  if(G.ServiceOwner==I&&!G.Paying()&&!G.NearDisplay(Pos)&&!Paused)ReleaseService(G);
  if(In.Id>P.Ack){P.Ack=In.Id;Action(G,In,PC,I);}
 }
 void ReleaseService(Shop& G){
  if(G.ServiceOwner<=0)return;
  if(G.Paying()){
   // Reopen an unfinished payment, but let an approved card finish exactly once.
   G.ServiceOwner=-1;
   if(!G.CardOrder()){G.Pay=Payment::Offered;G.Selected=0;}
  }else{
   G.ServiceOwner=-1;G.Tip={};G.ShowInventory();
  }
 }
 void ReleasePeer(Shop& G,int I){
  auto& P=Players[I];
  if(G.Rider==I)G.Rider=-1;
  if(G.ServiceOwner==I)ReleaseService(G);
  for(auto& D:G.Dining.Seats)if(D.Carrier==I+1)D.Release();
  if(P.Addr.User)SteamMatchmaking()->DeleteLobbyData(Lobby,SeatKey(I));
  P.Addr.Reset();P.Last=P.Ack=P.Rejected=0;P.Tools=0;P.Wiping=false;Mask&=~(1<<I);
 }
 bool Kick(Shop& G,int I,const Endpoint& Expected){
  if(!Host||I<1||I>3||!(Mask&(1<<I))||!Players[I].Addr.Matches(Expected))return false;
  // Quarantine packets in flight until the disconnected client has left.
  Removed.Add(RemovedPeer{Expected,FPlatformTime::Seconds()+12});
  Frame End{};End.H.Key=Key;End.Slot=-3;Send(End,Expected,true);
  ReleasePeer(G,I);
  return true;
 }
 void Broadcast(Shop& G,APlayerController* PC,double Now){
  Frame F{};F.H.Key=Key;F.H.Seq=++Sequence;F.Pause=Paused;
  for(int I=1;I<4;I++){
   auto& P=Players[I];
   if(P.Addr&&(Now-P.Seen>8||(P.Addr.User&&!Member(P.Addr.User)))){
    ReleasePeer(G,I);
   }
  }
  for(int I=0;I<12;I++)if(G.Walkers[I].Visits)F.Visitors|=1<<I;
  F.Owner=G.ServiceOwner;
  G.Snapshot(F.Data,PC);
  for(int I=0;I<Shop::MaxTables;I++){
   F.WipePct[I]=uint8(G.Surfaces[I].Progress*100);
   F.Wiper[I]=G.Surfaces[I].Cleaner;
  }
  F.Picked=G.Tip.Reserved();F.Bagging=int(G.Tip.Bagging)+2*int(G.Tip.Drink);F.Remaining=FMath::Clamp(G.Tip.ReadyAt-G.Clock,0.,1.);
  F.Tap=G.TapTime;
  if(G.Visiting()){F.Treat=G.Treat;F.Treat.Age=G.Clock-G.VisitStart;}
  for(int I=0;I<5;I++)F.Delays[I]=G.Delays[I];
  for(int I=0;I<4;I++){
   auto& P=Players[I];
   F.All[I]=P.Where;
   // The low 12 bits are customer visits. Two bits per avatar follow.
   const int Tools=I?P.Tools:int(G.Station.Tongs)+2*int(G.Station.Sack);
   F.Visitors|=(Tools&3)<<(12+2*I);
  }
  F.Mask=Mask;
  for(int I=1;I<4;I++)if(Players[I].Addr){
   F.Slot=I;F.Ack=Players[I].Ack;F.Rejected=Players[I].Rejected;Send(F,Players[I].Addr);
  }
 }
 void Apply(Shop& G,APlayerController* PC,const Frame& F,double Now){
  const auto& R=F.Data;
  if(F.H.Seq<=LastFrame||F.Slot<1||F.Slot>3||R.Version!=15||!G.ValidRecord(R)||R.Unloading>1)return;
  for(auto& B:F.All)if(!B.Valid())return;
  if(!F.Treat.Valid())return;
  for(float T:F.Delays)if(!(T>=0&&T<1.e7))return;
  if(F.Owner< -1||F.Owner>3||F.Picked<0||F.Picked>3||F.Picked>R.Count||!(F.Remaining>=0&&F.Remaining<=1)||!(F.Tap>=0&&F.Tap<2.35))return;
  if(!Joined){
   G.Save();G.NoSave=true;Joined=true;
   G.ReadOnly=G.WriteFailed=false;
   G.Station.ResetTools();G.ReleaseCart();
   if(G.Carried)G.Carried->SetActorHiddenInGame(true);
   PC->GetPawn()->TeleportTo(G.Home+FVector(0,(F.Slot-2)*85.,0),G.HomeView,false,false);
  }
  LastSeen=Now;LastFrame=F.H.Seq;Mask=F.Mask;Slot=F.Slot;Paused=F.Pause!=0;
  G.Treat=F.Treat;G.VisitStart=G.Clock-F.Treat.Age;
  for(int I=0;I<5;I++)G.Delays[I]=F.Delays[I];
  G.ReadBike(R,true);G.LocalSlot=Slot;G.ServiceOwner=F.Owner;
  const bool OpenCheckout=Pending.Command==7&&Pending.Id<=F.Ack&&Pending.Buyer==R.Client&&F.Owner==Slot;
  if(Pending.Command==21&&Pending.Id<=F.Ack){
   const bool Changed=G.Cash!=R.Money||G.Book.Bank!=R.Accounts.Bank||G.Book.Claimed!=R.Accounts.Claimed||
    G.Goods.Unlocked!=R.Items.Unlocked||G.Firm.Open!=R.Business.Open||G.Firm.Staff!=R.Business.Staff||
    FMemory::Memcmp(G.Book.Price,R.Accounts.Price,sizeof(G.Book.Price))!=0;
   G.Say(Changed?TEXT("İşlem tamamlandı"):TEXT("İşlem yapılamadı · Koşulları kontrol et"));
  }
  if(Pending.Command>=10&&F.Rejected==Pending.Id)Tell(Pending.Command>=18?TEXT("Scooter, mesafe ve stok durumunu kontrol et"):Pending.Command==12?TEXT("Açık bir zemine doğru tekrar dene"):TEXT("Hayvana yaklaş ve tekrar dene"));
  if(Pending.Id<=F.Ack)Pending.Command=0;
  for(int I=0;I<4;I++){
   Players[I].Where=F.All[I];
   Players[I].Tools=(F.Visitors>>(12+2*I))&3;
  }
  G.OnDuty=!(R.Reserved&Shop::Preparing);
  G.LoadSurfaces(R.Padding,R.Tables.OutdoorDirt);
  for(int I=0;I<Shop::MaxTables;I++)if(F.WipePct[I]<=100&&F.Wiper[I]<=4){
   G.Surfaces[I].Progress=F.WipePct[I]*.01f;G.Surfaces[I].Cleaner=F.Wiper[I];
  }
  G.LoadPermit(R.Padding);G.ReadNews(R.V6Checksum);G.ShowNews();
  G.Day=R.Date;G.Elapsed=R.Seconds;G.Cash=R.Money;G.Goods=R.Items;G.Book=R.Accounts;G.Firm=R.Business;G.Cafe=R.Venue;G.Dining=R.Tables;G.SyncCafe();G.SyncOutlets();G.Sold=R.Sales;G.Stock=R.Count;G.TipTotal=R.Tips;
  G.UpgradeSpend=120*((R.AtCart>>14)&3);G.PaidBatch=G.CapacityAt((R.Reserved>>1)&3);
  G.Stocking=R.Unloading!=0;G.CartLevel=(R.AtCart>>12)&3;
  if(G.CartOffset!=FVector2D(R.OffsetX,R.OffsetY))G.PlaceCart({R.OffsetX,R.OffsetY});
  G.UpdateDisplay();G.CoolerOpen=(R.Reserved&(1u<<29))!=0;G.OpenGlass=R.Reserved&1;
  G.State=Halic::Job(R.Order);G.Pos={R.CourierX,R.CourierY};G.Angle=R.Theta;G.Phase=R.Stride;
  for(int I=0;I<12;I++){
   G.Runner[I]->SetActorHiddenInGame(R.Order==0||(R.Order==3&&I==11));
   G.Walkers[I].Visits=(F.Visitors&(1<<I))!=0;G.Walkers[I].Phase=R.WalkPhase[I];G.Requests[I]={};
   G.Holding[I]=R.HandTime[I]>0?G.Clock+R.HandTime[I]:0;
   G.Station.Packed[I]=G.Holding[I]>0;
  }
  G.ReadHarbour(R.Padding);G.PreviousHarbourTime=R.Timeline;
  if(R.Order)G.Pose();
  const bool SameBuyer=G.Waiting==R.Client;
  G.BoxDrink=(R.Padding>>5)&7;G.BoxLeft=(R.Padding>>8)&7;
  G.Waiting=R.Client;G.Tip={};
  if(G.Waiting>=0){
   auto& Q=G.Requests[G.Waiting];
   Q.Quantity=1+((R.Reserved>>3)&3);Q.VisibleUntil=Q.TipUntil=G.Clock+R.Remaining;
   if(F.Picked){
    G.Tip.Buyer=G.Waiting;G.Tip.Previous=F.Picked-1;G.Tip.Bagging=(F.Bagging&1)!=0;G.Tip.Drink=(F.Bagging&2)&&G.Extra()>=2;
    G.Tip.ReadyAt=G.Clock+F.Remaining;G.Tip.PickedAt=G.Clock-.4;
   }
  }
  const int LocalChange=G.Selected;
  G.ShowInventory();G.RestorePayment(R.Reserved);G.TapTime=F.Tap;
  if(G.TillOpen){
   if(G.MyService()&&SameBuyer&&G.Pay==Payment::Counting)G.Selected=LocalChange;
   else G.SetTill(PC,false);
  }
  if(OpenCheckout&&!LocalMenu&&!Paused&&!G.PhoneOpen&&G.Pay==Payment::Counting&&G.InTillRange(G.XY(PC->GetPawn())))
   G.SetTill(PC,true);
  for(int J=0;J<F.Picked;J++)G.Rings[G.Stock-1-J]->SetActorHiddenInGame(true);
  if(G.Closed!=(R.Seconds>=G.Duration&&!(R.Reserved&Shop::AfterHours))){
   G.Closed=!G.Closed;if(G.Closed)G.SetPhone(false);
   if(!LocalMenu)G.Freeze(PC,G.Closed);
  }
  if(G.City.IsValid()&&FMath::Abs(G.City->GetCurrentTime().AsSeconds()-R.Timeline)>.45)
   G.City->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(float(R.Timeline),EUpdatePositionMethod::Jump));
 }
 void GuestTap(Shop& G,FVector2D Pixel){
  const int Hit=G.PhoneHit(Pixel);
  int Request=0;
  if(Hit==5){
   const bool Order=G.Page==Shop::App::Order;
   if(!G.SelectedRow||Order==G.Has(G.SelectedRow))Request=Order?1:2;
  }else if(Hit>=30&&Hit<=78)Request=Hit;
  if(!Request){G.ClickPhone(Pixel);return;}
  if(Pending.Command){G.Say(TEXT("Önceki işlem bekleniyor"));return;}
  ++Pending.Id;Pending.Command=21;Pending.Value=Request;Pending.Buyer=G.SelectedRow;
  G.Say(TEXT("İşlem gönderildi"));
 }
 void Guest(Shop& G,APlayerController* PC,double Dt,bool Menu){
  if(!Paused)G.Clock+=Dt;
  G.UpdateSun();G.SlideGlass(Dt);G.PositionTill(Dt);
  for(int I=0;I<12;I++){
   G.PlaceWalker(I,I==G.Waiting);
   if(G.Holding[I]>G.Clock)G.Hands[I]->SetActorLocationAndRotation(G.Arm[I]->GetActorTransform().TransformPosition(FVector(0,0,-100)),G.Buyers[I]->GetActorRotation());
   G.Hands[I]->SetActorHiddenInGame(true);G.Station.Carry(I,G.Hands[I],G.Holding[I]>G.Clock);
  }
  G.SlideCooler(Dt);G.DisplayGoods();
  auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
  int Cmd=0;
  const bool Near=G.AtDisplay(PC);
  G.FocusBuyer=Near?G.Waiting:-1;G.ByCart=Near;G.CanHandOver=G.MyService()&&Near&&G.Filled();
  const bool Controls=!Menu&&!Paused&&!G.Closed;
  if(Controls&&Press(EKeys::P)&&!G.DeskOpen&&!G.TillOpen&&(!G.MyService()||(!G.Paying()&&!G.Tip.Active())||G.PhoneOpen))
   G.SetPhone(!G.PhoneOpen);
  if(G.PhoneOpen){
   G.Station.ResetTools();Pending.Tools=Pending.Wiping=0;
   G.PositionPhone(PC);G.PoseBike();
   float X,Y;
   if(Controls&&Press(EKeys::LeftMouseButton)&&PC->GetMousePosition(X,Y))GuestTap(G,{X,Y});
   return;
  }
  if(!Menu)G.SyncDesk(PC);
  if(Controls){
   if(!Pending.Command)if(int CmdBike=G.BikeKey(PC)){
    Pending.Id++;Pending.Command=CmdBike;Pending.Value=G.ChoiceId;Pending.Buyer=G.Lot;
   }
   G.Ride(PC,Dt);
  }
  G.PoseBike();
  Pending.Wiping=Controls&&G.HoldingCloth(PC);
  if(Controls&&!Pending.Command){
   int DeskKey=G.DeskInput(PC);
   if(DeskKey!=Shop::NoDeskInput){
    Pending.Id++;Pending.Command=17;Pending.Value=G.DeskToken();Pending.Buyer=DeskKey;
   }
  }
  if(G.DeskOpen||Pending.Command==17)return;
  if(G.MyService()&&!G.Paying()&&!G.Closed){
   auto ToolAction=Shop::Action::None;
   if(Controls){
    if(Press(EKeys::One))ToolAction=Shop::Action::Tongs;
    else if(Press(EKeys::Two))ToolAction=Shop::Action::Bag;
    else if(Press(EKeys::E))ToolAction=Shop::Action::Use;
   }
   G.Handle(PC,ToolAction,Near,true);
  }else G.Station.ResetTools();
  Pending.Tools=int(G.Station.Tongs)+2*int(G.Station.Sack);
  if(Pending.Tools){
   FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
   G.Station.PoseTools(Eye,View,G.Tip,G.Clock,G.Tip.Active()?G.Rings[G.Stock-G.Tip.Reserved()]->GetComponentsBoundingBox(true).GetCenter():Eye);
  }else G.Station.ResetTools();
  G.ShowMoney(PC,G.CardOrder()?0:Dt);G.PoseDrink(PC);
  if(Menu||Paused||G.Closed)return;
  if(LastBuyer!=G.Waiting||!G.MyService()){LastBuyer=G.Waiting;Typed=0;}
  if(!G.MyService()){G.AtTill=G.ByBuyer=false;}
  else if(G.Paying()&&G.ServiceOwner<0&&Press(EKeys::E)&&
          (G.CollectAtRegister(G.XY(PC->GetPawn()))||(G.CardOrder()&&G.Pay==Payment::Counting&&G.InTillRange(G.XY(PC->GetPawn()))))){
   Cmd=7; // Wait for host acknowledgment before opening a private register.
  }else if(G.Pay==Payment::Counting&&(G.TillOpen||Press(EKeys::E))){
   G.PaymentInput(PC,Press(EKeys::E),false);
   if(G.Pay==Payment::Returning){
    // Only the host can confirm payment and advance the transaction.
    Typed=G.Selected;G.Pay=Payment::Counting;Cmd=5;
   }
  }else if(G.Pay==Payment::Counting){
   const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
   for(int I=0;I<10;I++)if(Press(Keys[I])&&Typed<100)Typed=10*Typed+I;
   if(Press(EKeys::BackSpace))Typed/=10;
   G.AtTill=G.InTillRange(G.XY(PC->GetPawn()));
   if(Press(EKeys::Enter)){
    if(!G.InTillRange(G.XY(PC->GetPawn())))Tell(G.CardOrder()?TEXT("POS cihazına yaklaş"):TEXT("Kasaya yaklaş"));
    else if(Typed!=(G.CardOrder()?G.Due():G.Tender-G.Due())){Tell(TEXT("Tutar yanlış"));Typed=0;}
    else Cmd=5;
   }
  }else{
   if(G.Stocking&&Near&&PC->IsInputKeyDown(EKeys::E))Cmd=6;
   else if(Press(EKeys::E)&&!G.Paying()&&!G.NearCourier(G.XY(PC->GetPawn()))&&(G.Goods.Unlocked&60)&&G.AimCooler(PC))Cmd=13;
   else if(Press(EKeys::E)&&(G.Paying()||!G.ToolTarget))Cmd=1;
   else if(Press(EKeys::F)&&G.AimCooler(PC)&&(G.WantsDrink()||(!G.Tip.Active()&&G.BoxLeft)))Cmd=8;
   else if(Press(EKeys::F)&&Pending.Tools==3&&G.Lift>=.99&&Near)Cmd=2;
   else if(Press(EKeys::LeftMouseButton))Cmd=3;
   else if(Press(EKeys::R))Cmd=4;
   G.ByBuyer=G.InCashRange(G.XY(PC->GetPawn()));
  }
  if(G.Stocking||G.Carried){
   bool Placing=Near&&Cmd==6&&G.Stocking;
   G.PlacementTime=Placing?FMath::Fmod(G.PlacementTime+Dt,.42):0.;
   G.StockPose(PC,Placing);
  }
  if(int Mode=G.AnimalKey(PC)){
   int Target=G.PetFocus(PC);
   FString Reason=G.VisitError(Mode,Target);
   if(!Reason.IsEmpty())Tell(Reason);
   else if(!Pending.Command){Pending.Id++;Pending.Command=Mode;Pending.Value=Target;Pending.Buyer=-1;}
  }
  if(Press(EKeys::E)&&!G.TillOpen&&!Pending.Command){
   int Code=G.DineCode(G.XY(PC->GetPawn()),G.LocalSlot);
   if(Code){Pending.Id++;Pending.Command=16;Pending.Value=Code;Pending.Buyer=-1;}
  }
  if(G.AtHall(G.XY(PC->GetPawn()))&&Press(EKeys::E)&&!G.TillOpen)Cmd=15;
  if(G.Checking()&&Near&&Press(EKeys::L)&&!G.TillOpen)Cmd=14;
  if(Cmd&&!Pending.Command){Pending.Id++;Pending.Command=Cmd;Pending.Value=Cmd==8?(G.WantsDrink()?G.Extra():G.BoxDrink):Typed;Pending.Buyer=G.Waiting;}
  const int Minutes=420+int(G.Elapsed*3);
  G.Label(0,FString::Printf(TEXT("%d. gün  %02d:%02d   |   %d TL   |   %d simit   |   %d satış"),G.Day,Minutes/60,Minutes%60,G.Cash,G.Stock-(G.Paying()?G.Requested():0),G.Sold)+G.Season());
  G.Label(2,G.Bulletin(true));G.Label(3,TEXT(""));
 }
 void Avatars(Shop& G,double Dt){
  if(G.Steps.IsEmpty())return;
  for(int I=0;I<4;I++){
   auto& P=Players[I];
   bool Show=(Mask&(1<<I))&&I!=Slot;
   if(!Show){for(auto* A:P.Parts)if(A)A->SetActorHiddenInGame(true);continue;}
   if(!P.Parts[0])for(int J=0;J<11;J++)P.Parts[J]=G.StockingProp(G.Walkers[I].Part[J]);
   FVector Target=P.Where.At();
   const double Distance=FVector::Dist(P.Smooth,Target);
   const double Blend=Distance>500?1.:FMath::Min(1.,Dt*14.);
   P.Smooth=FMath::Lerp(P.Smooth,Target,Blend);
   P.Walk=FMath::Fmod(P.Walk+Distance*Blend*.06,648.);
   int FrameIndex=Distance>2?int(P.Walk):648;
   auto Sample=[&](int J){
    const float* V=reinterpret_cast<const float*>(G.Steps.GetData())+((I*649+FrameIndex)*11+J)*9;
    return FTransform(FRotator(V[4],V[5],V[3]),FVector(V[0],V[1],V[2]),FVector(V[6],V[7],V[8]));
   };
   const auto Root=Sample(0);
   const auto Turn=FRotator(0,P.Where.Yaw,0).Quaternion()*Root.GetRotation().Inverse();
   for(int J=0;J<11;J++)if(P.Parts[J]){
    auto Pose=Sample(J);
    Pose.SetLocation(P.Smooth+FVector(0,0,Root.GetLocation().Z-270)+Turn.RotateVector(Pose.GetLocation()-Root.GetLocation()));
    Pose.SetRotation(Turn*Pose.GetRotation());
    // Forearm origins are elbows. Bend only the arm holding each tool.
    if((J==5&&(P.Tools&1))||(J==10&&(P.Tools&2))){
     const FQuat Facing=FRotator(0,P.Where.Yaw,0).Quaternion();
     const FVector Axis=Facing.RotateVector(FVector(1,J==5?.12:-.12,.20).GetSafeNormal());
     Pose.SetRotation(FQuat::FindBetweenNormals(FVector(0,0,-1),Axis));
    }
    P.Parts[J]->SetActorTransform(Pose);P.Parts[J]->SetActorHiddenInGame(false);
    if(J!=5&&J!=10)continue;
    const FVector Wrist=Pose.TransformPosition(FVector(0,0,-95));
    const bool Paper=J==10;
    for(int K=Paper?2:0;K<(Paper?3:2);K++){
     auto*& Mesh=P.Held[K];
     if(!(P.Tools&(Paper?2:1))){if(Mesh)Mesh->SetVisibility(false);continue;}
     if(!Mesh){
      auto* Source=Paper?G.Station.Bag:G.Station.Jaw[K];
      if(!Source||!Source->GetProcMeshSection(0))continue;
      Mesh=Halic::ServingStation::Part<UProceduralMeshComponent>(P.Parts[J]);
      Mesh->SetAbsolute(true,true,true);Mesh->SetProcMeshSection(0,*Source->GetProcMeshSection(0));Mesh->SetMaterial(0,Source->GetMaterial(0));
     }
     Mesh->SetVisibility(true);
     FRotator Rot(0,P.Where.Yaw,0);
     FVector Base=Wrist+Rot.RotateVector(Paper?FVector(6,-6,-15):FVector(-4,0,0));
     if(!Paper)Rot.Yaw+=K?-80:-100;
     Mesh->SetWorldTransform(FTransform(Rot,Base,FVector(1)));
    }
   }
  }
 }

 void Leave(Shop& G){
  if(Active()&&!Host){
   Pending.H.Seq=++Sequence;Pending.Command=9;Send(Pending,Players[0].Addr);
  }
  if(Joined){
   Backing=true;
   if(auto* W=G.World.Get())UGameplayStatics::OpenLevel(W,FName(*UGameplayStatics::GetCurrentLevelName(W,true)));
  }
  if(Host){
   for(auto& D:G.Dining.Seats)if(D.Carrier>1)D.Release();
   if(G.Rider>0)G.Rider=-1;
   ReleaseService(G);G.Save();
   Frame End{};End.H.Key=Key;End.Slot=-2;
   for(int I=1;I<4;I++)if(Players[I].Addr)Send(End,Players[I].Addr);
  }
  Close();
 }
 bool Pump(Shop& G,APlayerController* PC,double Dt,bool Menu){
  if(Backing||!PC->GetPawn())return true;
  if(G.Steps.IsEmpty())return false;
  double Now=FPlatformTime::Seconds();
  if(!QA)SteamTick(G,PC,Menu,Now);
  if(G.AtTitle&&Host)return true; // Wait for the host save before sending snapshots.
  if(Backing)return true;
  if(Active()&&PC->WasInputKeyJustPressed(EKeys::F8)){
   Leave(G);Tell(TEXT("Oda kapandı"));return Backing;
  }
  if(!Menu&&!G.Closed&&!G.PhoneOpen&&!G.TillOpen&&!G.DeskOpen&&!QA&&!Busy()&&!Lobby.IsValid()){
   if(PC->WasInputKeyJustPressed(EKeys::F10)&&(Host||(!Socket&&Start(true))))Copy();
   if(Host&&PC->WasInputKeyJustPressed(EKeys::F9)){Index=(Index+1)%Addresses.Num();Copy();}
   if(!Socket&&PC->WasInputKeyJustPressed(EKeys::F11)){
    FString Code;FPlatformApplicationMisc::ClipboardPaste(Code);Start(false,Code);
   }
  }
  if(!Active())return false;
  const auto L=PC->GetPawn()->GetActorLocation();
  Body Me{float(L.X),float(L.Y),float(L.Z),float(PC->GetControlRotation().Yaw)};
  Menu=Menu||Overlay||Picking;
  LocalMenu=Menu;
  if(Host){
   Players[0].Where=Me;Paused=Menu;
   if(G.ServiceOwner<0&&(G.Tip.Active()||(!G.CardOrder()&&(G.Pay==Payment::Counting||G.Pay==Payment::Returning))))G.ServiceOwner=0;
  }
  for(int J=0;J<48;J++){
   uint8 Buffer[1400];int32 N=0;
   Endpoint From;
   if(!Receive(Buffer,N,From))break;
   if(Host&&N==sizeof(Input)){
    Input In;FMemory::Memcpy(&In,Buffer,sizeof(In));
    if(In.H.Magic==Header{}.Magic&&In.H.Key==Key)Accept(G,PC,In,From,Now);
   }else if(!Host&&N==sizeof(Frame)&&Players[0].Addr.Matches(From)){
    Frame F;FMemory::Memcpy(&F,Buffer,sizeof(F));
    if(F.H.Magic!=Header{}.Magic||F.H.Key!=Key)continue;
    if(F.Slot==-3){Leave(G);Tell(TEXT("Ev sahibi seni lobiden çıkardı"));return Backing;}
    if(F.Slot==-2){Leave(G);Tell(TEXT("Oda kapandı"));return Backing;}
    if(F.Slot==-1){Leave(G);Tell(TEXT("Oda dolu · 4/4"));return Backing;}
    Apply(G,PC,F,Now);
   }
  }
  if(!Host&&Now-LastSeen>(Lobby.IsValid()&&!Joined?25:10)){Leave(G);Tell(TEXT("Bağlantı yok · Daveti ve ağı kontrol et"));return Backing;}
  if(Host){
   for(int I=1;I<4;I++)if((Mask&(1<<I))&&Players[I].Wiping&&Now-Players[I].Seen<.22&&!Paused)
    G.RequestWipe(I,FVector2D(Players[I].Where.At()));
   for(auto& D:G.Dining.Seats)if(D.Carrier>1){
    int I=D.Carrier-1;
    const FVector2D Position(Players[I].Where.At());
    if(!(Mask&(1<<I))||!G.InCafeRoom(Position)||(D.Desk()&&!G.NearCafeDesk(Position)))D.Release();
   }
  }
  if(Host&&G.Rider>0){
   auto& Driver=Players[G.Rider].Where;
   G.BikePos={Driver.X,Driver.Y};G.BikeYaw=Driver.Yaw;G.PoseBike();
  }
  if(Joined){Guest(G,PC,Dt,Menu);G.DrawDining(PC);}
  if(Now-Sent>=.05){
   Sent=Now;
   if(Host)Broadcast(G,PC,Now);
   else{Pending.H.Seq=++Sequence;Pending.Me=Me;Send(Pending,Players[0].Addr);}
  }
  if(Host||Joined)Avatars(G,Dt);
  return !Host||Picking||Overlay;
 }

 // Loopback only. Exercise the actual wire format without opening a LAN room.
 void Probe(Shop& G,APlayerController* PC){
  const bool Drinks=FParse::Param(FCommandLine::Get(),TEXT("RoomDrinks"));
  static FHalicRoom C[4];
  static int Seen=0;
  static bool Full=false,Glass=false;
  static int Isolation=0;
  static int Initial=0;
  static Frame Latest{};
  if(!QA){
   QA=true;
   if(!Start(true)){FPlatformMisc::RequestExit(false);return;}
   Index=Addresses.Num()-1;
   G.OnDuty=false;G.AdvanceShift(30);
   if(G.Elapsed==0&&!G.Trading()){
    G.OnDuty=true;G.AdvanceShift(599);
    if(G.Trading()){G.AdvanceShift(1.1);if(!G.Trading()&&!G.Closed)Isolation|=8;}
   }
   G.Elapsed=0;
   G.Firm.Carts=G.Firm.Staff=G.Firm.Paid=2;G.Firm.Open=5;G.Firm.Oven=1;G.SyncOutlets();
   G.Elapsed=20;G.BranchTrade();G.Cafe.Flags=255;G.Surfaces[5].State=Shop::SurfaceState::Glass;G.Dining.Seats[4].Move(Shop::PhaseD::WaitingOrder);G.Surfaces[1].State=Shop::SurfaceState::Plate;G.Dining.Seats[0].Move(Shop::PhaseD::WaitingOrder);FCString::Strcpy(G.Cafe.Name,TEXT("ÇAY"));G.SyncCafe();
   if(Drinks){G.Goods.Unlocked|=8;G.BoxDrink=3;G.BoxLeft=6;}
   Initial=G.Cash;G.Walkers[0].Phase=-.1;G.OpenGlass=false;G.Stock=24;G.ShowInventory();
   for(auto& R:C){R.QA=true;if(!R.Start(false,Invite())){FPlatformMisc::RequestExit(false);return;}}
  }
  double Age=FPlatformTime::Seconds()-Started;
  for(int I=0;I<4;I++){
   auto& R=C[I];
   auto& In=R.Pending;In.Me={-5900.f,float(Halic::Cart+I*85),275.f,0.f};
   // Client one delivers, client two checks out. Competing clients may not confirm.
   if(I==(G.Paying()?1:0)){
    In.Id=1;In.Command=1;
    if(Glass&&G.Waiting==0){
     if(Drinks&&!G.CoolerReady()){
      In.Id=2;In.Command=13;In.Me.X=-5980;
     }else if(Drinks&&G.BoxLeft==6){
      In.Id=3;In.Command=8;In.Value=3;In.Me.X=-5980;
     }else{
     if(Drinks)G.Goods.Extra=3;
     if(!G.Paying())G.Requests[0].Card=FParse::Param(FCommandLine::Get(),TEXT("RoomCard"));
     In.Buyer=0;
     if(G.Paying()&&G.ServiceOwner<0){
      In.Id=5;In.Command=7;
      const FVector Device=G.CardOrder()?G.PosPoint():G.TillPoint();
      In.Me.X=Device.X-100;In.Me.Y=Device.Y;
     }else if(G.Pay==Payment::Returning){In.Id=7;In.Command=4;}
     else if(G.Pay==Payment::Counting){
      In.Id=6;In.Command=5;In.Value=G.CardOrder()?G.Due():G.Tender-G.Due();
      const FVector Device=G.CardOrder()?G.PosPoint():G.TillPoint();
      In.Me.X=Device.X-210;In.Me.Y=Device.Y;
     }else if(G.Paying()){In.Id=5;In.Command=1;In.Me.X=-5680.f;}
     else if(G.WantsDrink()){In.Id=6;In.Command=8;In.Value=3;In.Me.X=-5980;}
     else if(G.Filled()){In.Id=7;In.Command=4;}
     else if(G.Tip.Active()){In.Id=5;In.Command=3;}
     else{
      In.Id=4;In.Command=2;In.Tools=3;
      In.Me.X=G.Station.Tray.X;In.Me.Y=G.Station.Tray.Y;
      if(!Players[1].Tools){
       Action(G,In,PC,1);
       if(!G.Tip.Active()&&G.NearDisplay({In.Me.X,In.Me.Y}))Isolation|=16;
      }
     }
    }
   }
   }
   if(I==(G.Paying()?1:0)&&G.ServiceOwner>0){
    const int Other=G.ServiceOwner==1?2:1;
    if(G.Tip.Active()&&!G.Tip.Bagging){
     Action(G,In,PC,Other);
     if(!G.Tip.Bagging&&!G.MyService()&&!G.Station.Bread->IsVisible())Isolation|=1;
    }
    if(G.Pay==Payment::Counting){
     Action(G,In,PC,Other);
     if(G.ServiceOwner==2)Isolation|=64;
     if(G.Pay==Payment::Counting&&!G.MyService()&&!G.Note->IsVisible()&&!G.Station.Grips[1]->IsVisible())Isolation|=2;
    }
   }
   In.H.Seq=++R.Sequence;R.Send(In,R.Players[0].Addr);
   Frame F{};int32 N=0;auto Src=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
   while(R.Socket->RecvFrom(reinterpret_cast<uint8*>(&F),sizeof(F),N,*Src)){
    if(N!=sizeof(F)||F.H.Key!=Key)continue;
    if(F.Slot==-1)Full=true;
    else if(F.Mask==15&&G.ValidRecord(F.Data)){Seen|=1<<F.Slot;Latest=F;if(F.Ack==1&&(F.Data.Reserved&1))Glass=true;}
   }
  }
  if(Age>7){
   auto& R=C[1];
   if(G.ServiceOwner==-1&&G.Sold==1&&G.Stock==23&&G.Cash-Initial==(Drinks?30:20))Isolation|=4;
   if(G.Waiting<0&&G.NextBuyer>G.Clock)Isolation|=32;
   G.Firm={};G.SyncOutlets();G.Cafe={};G.Dining={};G.LoadSurfaces(0);G.SyncCafe();
   R.Apply(G,PC,Latest,FPlatformTime::Seconds());
   if(R.Joined)R.Guest(G,PC,.016,false);
   FString Result=FString::Printf(TEXT("Mask=%d Clients=%d Full=%d Once=%d Joined=%d Stock=%d NoSave=%d Sold=%d Income=%d"),Mask,Seen,Full,Glass&&G.OpenGlass,R.Joined,G.Stock,G.NoSave,G.Sold,G.Cash-Initial);
   Result+=FString::Printf(TEXT(" Isolation=%d"),Isolation);
   if(Drinks)Result+=FString::Printf(TEXT(" Drinks=%d"),int(G.CoolerOpen&&G.BoxLeft==5&&G.BoxDrink==3&&G.Goods.Today[3]==1&&!G.Goods.Units[3]));
   Result+=FString::Printf(TEXT(" Cafe=%d"),int(G.Surfaces[1].State==Shop::SurfaceState::Plate&&G.Dining.Seats[0].Step==Shop::PhaseD::WaitingOrder&&G.ShownFlags==255&&G.Surfaces[5].State==Shop::SurfaceState::Glass&&G.Dining.Seats[4].Step==Shop::PhaseD::WaitingOrder&&G.ShownName==TEXT("ÇAY")));
   G.Expand(70);
   bool Synced=G.Firm.Carts==2&&G.Firm.Staff==2&&G.Firm.Paid==2&&G.Firm.Oven==1&&G.Firm.Open==5&&G.Firm.Remote()==4&&G.Firm.Cost==24;
   for(int I=0;I<3;++I)Synced&=G.Outlets[I].IsValid()&&G.Outlets[I]->IsHidden()==(I==1);
   Result+=FString::Printf(TEXT(" Enterprise=%d"),int(Synced));
   G.SetPhone(true);G.ScreenOrigin={0,0};G.ScreenSize={500,600};
   R.Pending={};R.GuestTap(G,{100,200});R.GuestTap(G,{245,490});
   bool Phone=G.Page==Shop::App::Order&&R.Pending.Command==21&&R.Pending.Value==1;
   G.SetPhone(false);G.LocalSlot=0;G.Stock=0;G.Cash=300;G.State=Halic::Job::Idle;
   R.Pending.Id=Players[1].Ack+1;R.Pending.H.Seq=Players[1].Last+1;
   const auto Addr=Players[1].Addr;
   Accept(G,PC,R.Pending,Addr,FPlatformTime::Seconds());
   ++R.Pending.H.Seq;Accept(G,PC,R.Pending,Addr,FPlatformTime::Seconds());
   Phone&=G.Cash==60&&G.State==Halic::Job::Outbound&&G.Pos==Halic::Route[0];
   G.DelayLeft=0;G.Advance(45);Phone&=G.State==Halic::Job::Waiting;
   G.Interact(false,true);G.Advance(45);Phone&=G.State==Halic::Job::Idle&&G.Pos.Equals(Halic::Route[0],.1);
   Players[1].Tools=3;Avatars(G,.1);
   bool Props=Players[1].Held[0]&&Players[1].Held[1]&&Players[1].Held[2]&&Players[1].Held[2]->IsVisible();
   Players[1].Tools=0;Avatars(G,.1);
   Result+=FString::Printf(TEXT(" PhoneRoute=%d Props=%d"),Phone,Props&&!Players[1].Held[0]->IsVisible()&&!Players[1].Held[2]->IsVisible());
   const Endpoint Target=Players[2].Addr;
   bool Kicked=!R.Kick(G,2,Target)&&!Kick(G,0,Target)&&!Kick(G,1,Target)&&Kick(G,2,Target);
   Input Late{};Late.H.Seq=9000;Accept(G,PC,Late,Target,FPlatformTime::Seconds());
   Result+=FString::Printf(TEXT(" Kick=%d"),int(Kicked&&Mask==11&&!Players[2].Addr&&Players[1].Addr&&Players[3].Addr));
   FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/TEXT("RoomQA.txt")));
   for(auto& Client:C)Client.Close();
   Close();Backing=true;FPlatformMisc::RequestExit(false);
  }
 }
 void Draw(AHUD* HUD,UCanvas* Canvas,float W,float H){
  using namespace HalicUI;
  const float S=FMath::Min(W/1024.f,H/720.f);
  FString Status;
  DrawFriends(HUD,Canvas,W,H);
  if(Active()){
   for(int I=0;I<4;I++)if(Mask&(1<<I)){
    FVector2D V;
    auto* PC=HUD->GetOwningPlayerController();
    if(I!=Slot&&PC&&PC->ProjectWorldLocationToScreen(Players[I].Smooth+FVector(0,0,110),V,true)){
     FTextItem Name(PlayerName(I),15*S,true,Mint);
     auto Size=Name.Fit(Canvas,W*.23f);
     HUD->DrawRect(Ink,V.X-Size.X*.5-5,V.Y-3,Size.X+10,Size.Y+6);
     Canvas->DrawItem(Name,V.X-Size.X*.5,V.Y);
    }
   }
   if(!Host&&!Joined)Status=TEXT("Bağlanıyor   F8 İptal");
   else if(Joined&&Paused)Status=TEXT("Oyun duraklatıldı");
  }
  if(FPlatformTime::Seconds()<MessageUntil)Status=Message;
  if(Status.IsEmpty())return;
  FTextItem T(Status,14*S,true,Active()?Mint:Cream);
  auto Size=T.Fit(Canvas,W*.42f);
  float X=W-Size.X-32*S,Y=H*.12f;
  HUD->DrawRect(Ink,X-10*S,Y-5*S,Size.X+20*S,Size.Y+10*S);
  Canvas->DrawItem(T,X,Y);
 }
};
