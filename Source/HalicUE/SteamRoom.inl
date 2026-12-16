// App 480 is shared by many test games. Require our protocol marker,
// an active lobby membership and a matching room token on each message.
struct Endpoint {
 TSharedPtr<FInternetAddr> Lan;
 uint64 User=0;
 explicit operator bool()const{return User||Lan.IsValid();}
 void Reset(){User=0;Lan.Reset();}
 bool Matches(const Endpoint& B)const{
  return User?User==B.User:Lan&&B.Lan&&Same(*Lan,*B.Lan);
 }
};
static constexpr int Channel=27841;
bool Online=false,Overlay=false,Testing=false;
CSteamID Lobby,InviteLobby;
uint64 Owner=0;
double BeginSteam=0;
CCallResult<FHalicRoom,LobbyCreated_t> Creation;
CCallResult<FHalicRoom,LobbyEnter_t> Entry;
CCallbackManual<FHalicRoom,GameLobbyJoinRequested_t> Invitation;
CCallbackManual<FHalicRoom,SteamNetworkingMessagesSessionRequest_t> Session;
CCallbackManual<FHalicRoom,GameOverlayActivated_t> OverlayEvent;
bool Active()const{return Socket||Lobby.IsValid();}
bool Busy()const{return Creation.IsActive()||Entry.IsActive();}
bool Member(uint64 Id)const{
 if(!Lobby.IsValid()||!Id||(!Host&&Owner!=Id))return false;
 auto* M=SteamMatchmaking();
 for(int I=0;I<M->GetNumLobbyMembers(Lobby);I++)
  if(M->GetLobbyMemberByIndex(Lobby,I).ConvertToUint64()==Id)return true;
 return false;
}
void Incoming(SteamNetworkingMessagesSessionRequest_t* Event){
 if(Member(Event->m_identityRemote.GetSteamID64()))SteamNetworkingMessages()->AcceptSessionWithUser(Event->m_identityRemote);
}
void OverlayChanged(GameOverlayActivated_t* Event){Overlay=Event->m_bActive!=0;}
void Requested(GameLobbyJoinRequested_t* Event){
 if(Active()||Busy()){Tell(TEXT("Önce F8 ile mevcut odadan ayrıl"));return;}
 InviteLobby=Event->m_steamIDLobby;
}
void InitSteam(){
 Testing=FParse::Param(FCommandLine::Get(),TEXT("HalicSteamTest"));
 if(FParse::Param(FCommandLine::Get(),TEXT("HalicRoomTest"))||FParse::Param(FCommandLine::Get(),TEXT("NoSteam"))||IsRunningCommandlet()||GIsEditor)return;
 FPlatformMisc::SetEnvironmentVar(TEXT("SteamAppId"),TEXT("480"));
 FPlatformMisc::SetEnvironmentVar(TEXT("SteamGameId"),TEXT("480"));
 Online=SteamAPI_Init();
 if(!Online)return;
 Invitation.Register(this,&FHalicRoom::Requested);
 Session.Register(this,&FHalicRoom::Incoming);
 OverlayEvent.Register(this,&FHalicRoom::OverlayChanged);
 SteamNetworkingUtils()->InitRelayNetworkAccess();
 uint64 Id=0;
 if(FParse::Value(FCommandLine::Get(),TEXT("+connect_lobby "),Id))InviteLobby=CSteamID(Id);
}
void DropLobby(){
 if(!Online)return;
 Creation.Cancel();Entry.Cancel();InviteLobby.Clear();
 if(Lobby.IsValid()){
  if(Host)SteamMatchmaking()->SetLobbyJoinable(Lobby,false);
  SteamMatchmaking()->LeaveLobby(Lobby);
  for(auto& P:Players)if(P.Addr.User){
   SteamNetworkingIdentity Id;Id.SetSteamID64(P.Addr.User);
   SteamNetworkingMessages()->CloseSessionWithUser(Id);
  }
 }
 Picking=false;Friends.Reset();Lobby.Clear();Owner=0;
}
void StopSteam(){
 if(!Online)return;
 DropLobby();Invitation.Unregister();Session.Unregister();OverlayEvent.Unregister();
 SteamAPI_Shutdown();Online=false;
}
void ReadyLobby(CSteamID Id,bool Hosting){
 Lobby=Id;Host=Hosting;Owner=SteamMatchmaking()->GetLobbyOwner(Id).ConvertToUint64();
 if(!Host)Players[0].Addr.User=Owner;
 Pending.H.Key=Key;Mask=1;Started=LastSeen=FPlatformTime::Seconds();
 Tell(Host?TEXT("Steam lobisi hazır   ·   F7 Arkadaş davet et"):TEXT("Steam üzerinden bağlanıyor…"));
}
void Created(LobbyCreated_t* Result,bool Failed){
 if(Failed||Result->m_eResult!=k_EResultOK){Tell(TEXT("Steam lobisi oluşturulamadı"));return;}
 CSteamID Id(Result->m_ulSteamIDLobby);
 Key=FGuid::NewGuid();
 if(!SteamMatchmaking()->SetLobbyData(Id,"halic_simit_0250",TCHAR_TO_UTF8(*Key.ToString(EGuidFormats::Digits)))){
  SteamMatchmaking()->LeaveLobby(Id);Tell(TEXT("Steam oda bilgisi kaydedilemedi"));return;
 }
 ReadyLobby(Id,true);
}
void Entered(LobbyEnter_t* Result,bool Failed){
 if(Failed||Result->m_EChatRoomEnterResponse!=k_EChatRoomEnterResponseSuccess){
  Tell(TEXT("Katılım başarısız · Oda dolu veya kapalı"));return;
 }
 CSteamID Id(Result->m_ulSteamIDLobby);
 auto* M=SteamMatchmaking();
 FString Token=UTF8_TO_TCHAR(M->GetLobbyData(Id,"halic_simit_0250"));
 if(!FGuid::ParseExact(Token,EGuidFormats::Digits,Key)||!Key.IsValid()||M->GetLobbyOwner(Id)==SteamUser()->GetSteamID()){
  M->LeaveLobby(Id);Tell(TEXT("Haliç Simit sürümü veya davet uyumsuz"));return;
 }
 ReadyLobby(Id,false);
}
void CreateSteam(){
 if(!Online||!SteamUser()->BLoggedOn()){Tell(TEXT("Steam’i açıp oyunu yeniden başlat"));return;}
 Creation.Set(SteamMatchmaking()->CreateLobby(Testing?k_ELobbyTypePrivate:k_ELobbyTypeFriendsOnly,4),this,&FHalicRoom::Created);
 Tell(TEXT("Steam lobisi oluşturuluyor…"));
}
bool Picking=false;
TArray<CSteamID> Friends;
int Choice=0;
void PickFriend(APlayerController* PC){
 auto* F=SteamFriends();
 if(!Picking){
  Friends.Reset();Choice=0;
  int Count=F->GetFriendCount(k_EFriendFlagImmediate);
  for(int I=0;I<Count;++I){
   CSteamID Id=F->GetFriendByIndex(I,k_EFriendFlagImmediate);
   if(!Member(Id.ConvertToUint64())&&F->GetFriendPersonaState(Id)!=k_EPersonaStateOffline)Friends.Add(Id);
  }
  Picking=!Friends.IsEmpty();
  if(!Picking)Tell(TEXT("Çevrimiçi Steam arkadaşı bulunamadı"));
  return;
 }
 if(PC->WasInputKeyJustPressed(EKeys::F5)||PC->WasInputKeyJustPressed(EKeys::F7)){
  Picking=false;Tell(TEXT("Davet listesi kapatıldı"));return;
 }
 if(PC->WasInputKeyJustPressed(EKeys::Right))Choice=(Choice+1)%Friends.Num();
 if(PC->WasInputKeyJustPressed(EKeys::Left))Choice=(Choice+Friends.Num()-1)%Friends.Num();
 if(PC->WasInputKeyJustPressed(EKeys::Enter)){
  bool SentInvite=SteamMatchmaking()->InviteUserToLobby(Lobby,Friends[Choice]);
  Picking=false;Tell(SentInvite?TEXT("Steam daveti gönderildi"):TEXT("Davet gönderilemedi"));
 }
}
void DrawFriends(AHUD* HUD,UCanvas* Canvas,float W,float H){
 if(!Picking)return;
 using namespace HalicUI;
 float Scale=FMath::Min(W/1100.f,H/720.f);
 float X=W*.5f,Y=H*.38f;
 HUD->DrawRect(Ink,X-254*Scale,Y,508*Scale,136*Scale);
 auto Line=[&](FString S,float Offset,float Size,FLinearColor Color){
  FTextItem T(S,Size*Scale,true,Color);
  auto Extent=T.Fit(Canvas,460*Scale);
  Canvas->DrawItem(T,X-Extent.X*.5,Y+Offset*Scale);
 };
 Line(FString::Printf(TEXT("STEAM    /    Arkadaş seç    %d / %d"),Choice+1,Friends.Num()),13,15,Mint);
 FString Nick=UTF8_TO_TCHAR(SteamFriends()->GetFriendPersonaName(Friends[Choice]));
 Nick.ReplaceInline(TEXT("\n"),TEXT(" "));Nick.ReplaceInline(TEXT("\r"),TEXT(" "));
 Line(Nick,47,22,Cream);
 Line(TEXT("Sol / Sağ   Seç     Enter   Davet et     F5   Kapat"),97,14,Gold);
}
void SteamTick(Shop& G,APlayerController* PC,bool Menu,double Now){
 if(Online)SteamAPI_RunCallbacks();
 if(Testing){
  if(!BeginSteam){BeginSteam=Now;CreateSteam();}
  if(Lobby.IsValid()&&!Picking&&Now-BeginSteam>6)PickFriend(PC);
  if((Lobby.IsValid()&&Now-BeginSteam>8)||Now-BeginSteam>16||!Online){
   int Limit=Lobby.IsValid()?SteamMatchmaking()->GetLobbyMemberLimit(Lobby):0;
   bool Token=Lobby.IsValid()&&Key.ToString(EGuidFormats::Digits)==UTF8_TO_TCHAR(SteamMatchmaking()->GetLobbyData(Lobby,"halic_simit_0250"));
   FString Report=FString::Printf(TEXT("Init=%d Logged=%d Lobby=%d Limit=%d Token=%d Overlay=%d"),Online,Online&&SteamUser()->BLoggedOn(),Host,Limit,Token,Online&&SteamUtils()->IsOverlayEnabled());
   FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("SteamQA.txt")));
   Close();Backing=true;FPlatformMisc::RequestExit(false);
  }
  return;
 }
 if(Lobby.IsValid()&&(!SteamUser()->BLoggedOn()||SteamMatchmaking()->GetLobbyOwner(Lobby).ConvertToUint64()!=Owner)){
  Leave(G);Tell(TEXT("Steam bağlantısı kesildi"));return;
 }
 if(Menu||G.Closed||G.PhoneOpen||G.TillOpen||Overlay||Busy())return;
 if(InviteLobby.IsValid()&&!Active()){
  Entry.Set(SteamMatchmaking()->JoinLobby(InviteLobby),this,&FHalicRoom::Entered);
  InviteLobby.Clear();Tell(TEXT("Steam daveti açılıyor…"));return;
 }
 if(!Active()&&PC->WasInputKeyJustPressed(EKeys::F6))CreateSteam();
 if(!Host||!Lobby.IsValid())return;
 if(Picking||PC->WasInputKeyJustPressed(EKeys::F5)){PickFriend(PC);return;}
 if(PC->WasInputKeyJustPressed(EKeys::F7)){
  if(!SteamUtils()->IsOverlayEnabled()){PickFriend(PC);return;}
  SteamFriends()->ActivateGameOverlayInviteDialog(Lobby);
  if(!SteamUtils()->IsOverlayEnabled())Tell(TEXT("Steam arayüzünü etkinleştir ve oyunu yeniden aç"));
 }
}
bool Receive(uint8* Buffer,int32& N,Endpoint& From){
 if(Socket){
  From.Lan=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
  return Socket->RecvFrom(Buffer,1400,N,*From.Lan);
 }
 SteamNetworkingMessage_t* Msg=nullptr;
 if(SteamNetworkingMessages()->ReceiveMessagesOnChannel(Channel,&Msg,1)!=1)return false;
 From.User=Msg->m_identityPeer.GetSteamID64();
 if(Member(From.User)&&Msg->m_cbSize>0&&Msg->m_cbSize<=1400){
  N=Msg->m_cbSize;FMemory::Memcpy(Buffer,Msg->m_pData,N);
 }
 Msg->Release();return true;
}
