// Pause state is separate from the day-end screen and the phone.
enum class Panel { Hidden, Title, Network, Restart, Pause, Admin, Options, Confirm, Lobby, Decision };
Panel Page=Panel::Hidden;
int Focus=0,Drag=-1,Music=45,Effects=70,Sense=100,Quality=2;
bool MenuTest=false,PrefsError=false;
FVector2D Cursor{-1,-1},Origin;
float PanelScale=1;
FRotator PrevView;
TWeakObjectPtr<UAudioComponent> Tune,Click;
TWeakObjectPtr<USoundWaveProcedural> Wave;
int Beat=0;
double ClickEnd=0;
FString PrefsPath()const{return FPaths::ProjectSavedDir()/(MenuTest?TEXT("MenuTest.ini"):TEXT("HalicAyarlar.ini"));}
void QualityLevel(){
 if(auto* Settings=GEngine->GetGameUserSettings()){
  Settings->SetOverallScalabilityLevel(Quality==2?3:Quality);
  Settings->ApplyNonResolutionSettings();
 }
}
void Preferences(bool Read){
 FString Data;
 if(Read){
  if(!FFileHelper::LoadFileToString(Data,*PrefsPath()))return;
  TArray<FString> Fields;
  if(Data.ParseIntoArray(Fields,TEXT(","),true)!=4)return;
  Music=FMath::Clamp(FCString::Atoi(*Fields[0]),0,100);
  Effects=FMath::Clamp(FCString::Atoi(*Fields[1]),0,100);
  Sense=FMath::Clamp(FCString::Atoi(*Fields[2]),25,200);
  Quality=FMath::Clamp(FCString::Atoi(*Fields[3]),0,2);
  QualityLevel();
 }else{
  Data=FString::Printf(TEXT("%d,%d,%d,%d"),Music,Effects,Sense,Quality);
  PrefsError=!FFileHelper::SaveStringToFile(Data,*PrefsPath());
 }
}
void Note(USoundWaveProcedural* Sound,int Index,bool Ping){
 static const float Notes[]={392,493.88f,587.33f,493.88f,440,369.99f,293.66f,0,329.63f,392,493.88f,659.25f,587.33f,440,392,0};
 const int Count=Ping?4320:8640;
 const double F=Ping?880:Notes[Index%16];
 TArray<int16> Samples;
 Samples.SetNumUninitialized(Count);
 for(int i=0;i<Count;i++){
  double T=i/24000.,A=2*UE_DOUBLE_PI*F*T;
  double Env=FMath::Min(T*140,1.)*FMath::Exp(-T*(Ping?25:8))*FMath::Min(1.,(Count-i)/600.);
  Samples[i]=int16(5400*Env*(FMath::Sin(A)+.28*FMath::Sin(2*A)+.36*FMath::Sin(A*.5)));
 }
 Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Count*2);
}
void Audio(bool Ping){
 if(Ping&&Click.IsValid())Click->Stop();
 if(!Ping&&Tune.IsValid())Tune->Stop();
 if(!Game.World.IsValid()||!(Ping?Effects:Music))return;
 auto* S=NewObject<USoundWaveProcedural>();
 S->SetSampleRate(24000);S->NumChannels=1;S->Duration=INDEFINITELY_LOOPING_DURATION;
 Note(S,0,Ping);
 auto* A=UGameplayStatics::SpawnSound2D(Game.World.Get(),S,(Ping?Effects:Music)/100.f);
 if(Ping){Click=A;ClickEnd=FPlatformTime::Seconds()+.19;}
 else{Wave=S;Tune=A;Beat=1;}
}
void Toggle(APlayerController* PC){
 const bool Open=Page==Panel::Hidden;
 if(Open){
  if(Game.DeskOpen)Game.SetDesk(PC,false);
  if(Game.TillOpen)Game.SetTill(PC,false);
  if(Game.PhoneOpen)Game.SetPhone(false);
  Game.Save();
  Audio(false);
 }else{
  if(Tune.IsValid())Tune->Stop();
  Wave.Reset();PrevView=PC->GetControlRotation();
 }
 if(!Game.Closed){
  Game.Freeze(PC,Open);
  if(auto* Move=PC->GetPawn()->GetMovementComponent())Move->SetComponentTickEnabled(!Open);
 }
 Page=Open?Panel::Pause:Panel::Hidden;Focus=0;Drag=-1;
 PC->SetShowMouseCursor(Open);
 if(Open){
  PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  int X,Y;PC->GetViewportSize(X,Y);PC->SetMouseLocation(X/2,Game.AtTitle?Y/6:Y/2);
 }else PC->SetInputMode(FInputModeGameOnly());
}
void Change(int Row,int Step,int Absolute=-1){
 auto Value=[&](int V,int Lo,int Hi){return FMath::Clamp(Absolute<0?V+Step*5:Absolute,Lo,Hi);};
 if(Row==0){
  Music=Value(Music,0,100);
  if(Tune.IsValid()&&Music)Tune->SetVolumeMultiplier(Music*.01f);else Audio(false);
 }
 if(Row==1){Effects=Value(Effects,0,100);if(Drag<0)Audio(true);}
 if(Row==2)Sense=Value(Sense,25,200);
 if(Row==3){Quality=FMath::Clamp(Absolute<0?Quality+Step:Absolute,0,2);QualityLevel();}
 Preferences(false);
}
int RemovalSlot=-1;
FHalicRoom::Endpoint RemovalTarget;
FString RemovalName;
bool LobbyButton(int I)const{
 if(I<4)return I>0&&Room.Host&&(Room.Mask&(1<<I));
 return I!=4||(Room.Host&&Room.Lobby.IsValid());
}
bool CanAdmin()const{
 return Game.Ready&&!Game.AtTitle&&!Game.Closed&&!Game.ReadOnly&&Game.LocalSlot==0&&
  !Room.Joined&&!Room.Backing&&(!Room.Active()||Room.Host);
}
FString AdminNotice;
void SelectRow(APlayerController* PC,int Row){
 if(Page==Panel::Admin){
  if(!CanAdmin()||Row==3){Page=Panel::Pause;Focus=CanAdmin()?3:0;return;}
  constexpr int Grants[]={500,5000,50000};
  if(Row<0||Row>=3)return;
  const int Amount=Grants[Row];
  if(Game.Cash>100000000-Amount){AdminNotice=TEXT("Test bakiyesi sınırı aşılıyor.");return;}
  const auto Before=Game.Generation;
  Game.Cash+=Amount;
  Game.Save();
  if(Game.Generation==Before){
   Game.Cash-=Amount;AdminNotice=TEXT("Kaydedilemedi. Para eklenmedi.");
  }else AdminNotice=FString::Printf(TEXT("%d TL eklendi ve kaydedildi."),Amount);
  return;
 }
 if(Page==Panel::Decision){
  if(Row==1&&RemovalSlot<0){
   Toggle(PC);Room.Leave(Game);Room.Tell(TEXT("Lobi kapandı"));return;
  }
  if(Row==1)Room.Kick(Game,RemovalSlot,RemovalTarget);
  RemovalTarget.Reset();Page=Panel::Lobby;Focus=6;return;
 }
 if(Page==Panel::Lobby){
  if(!LobbyButton(Row))return;
  if(Row==6){Page=Panel::Pause;Focus=2;return;}
  if(Row==4){
   Toggle(PC);
   if(SteamUtils()->IsOverlayEnabled())SteamFriends()->ActivateGameOverlayInviteDialog(Room.Lobby);
   else if(!Room.Picking)Room.PickFriend(PC);
   return;
  }
  RemovalSlot=Row==5?-1:Row;
  if(RemovalSlot>0){
   RemovalName=Room.PlayerName(Row);
   RemovalTarget=Room.Players[Row].Addr;
  }
  Page=Panel::Decision;Focus=0;return;
 }
 if(Page==Panel::Network){
  if(Row==4){
   if(Room.Active()||Room.Busy())Room.Close();
   Room.MessageUntil=0;Page=Panel::Title;Focus=2;return;
  }
  if(Room.Busy()||Room.Active())return;
  if((Row==0||Row==2)&&Game.ReadOnly){Room.Tell(TEXT("Önce geçerli bir kayıt oluştur."));return;}
  if(Row==0||Row==2)Room.InviteLobby.Clear();
  if(Row==0)Room.CreateSteam();
  else if(Row==1){
   if(!Room.Online||!SteamUser()->BLoggedOn())Room.Tell(TEXT("Steam’i açıp oyunu yeniden başlat."));
   else if(Room.InviteLobby.IsValid()){
    Room.Entry.Set(SteamMatchmaking()->JoinLobby(Room.InviteLobby),&Room,&FHalicRoom::Entered);
    Room.InviteLobby.Clear();Room.Tell(TEXT("Steam davetine bağlanılıyor…"));
   }else{
    Room.Tell(TEXT("Steam’de daveti kabul et, sonra Katıl’ı seç."));
    if(SteamUtils()->IsOverlayEnabled())SteamFriends()->ActivateGameOverlay("friends");
   }
  }else if(Row==2){if(Room.Start(true))Room.Copy();}
  else{
   FString Code;FPlatformApplicationMisc::ClipboardPaste(Code);
   if(Room.Start(false,Code)){Room.InviteLobby.Clear();Room.Tell(TEXT("Odaya bağlanılıyor…"));}
  }
  return;
 }
 if(Page==Panel::Title){
  if(Row==0&&!Game.HasSave)return;
  if(Row==1&&(Game.HasSave||Game.ReadOnly)){Page=Panel::Restart;Focus=0;return;}
  if(Row==2){Page=Panel::Network;Focus=Room.InviteLobby.IsValid()?1:0;Room.MessageUntil=0;return;}
  if(Row==3){Page=Panel::Options;Focus=0;return;}
  if(Row==4){Page=Panel::Confirm;Focus=0;return;}
 }else if(Page==Panel::Restart&&Row==0){Page=Panel::Title;Focus=1;return;}
 if(Page==Panel::Title||Page==Panel::Restart){
  const bool Load=Page==Panel::Title&&Row==0;
  Toggle(PC);
  Game.AtTitle=false;
  if(Load){Game.RestoreDay(PC);PrevView=PC->GetControlRotation();}
  else{
   Game.ReadOnly=false;
   Game.Save();
   if(Game.WriteFailed||Game.ReadOnly){
    Game.AtTitle=true;Toggle(PC);Page=Panel::Title;Focus=Game.HasSave?0:1;
   }
  }
  return;
 }
 if(Page==Panel::Pause){
  if(Row==0){Toggle(PC);return;}
  if(Row==3&&CanAdmin()){Page=Panel::Admin;AdminNotice.Reset();Focus=3;return;}
  if(Row==2){
   if(Room.Active()){Page=Panel::Lobby;Focus=LobbyButton(4)?4:6;return;}
   if(Room.Busy()||Room.Overlay)return;
   Toggle(PC);
   if(!Room.InviteLobby.IsValid())Room.CreateSteam();
   return;
  }
  Page=Row==1?Panel::Options:Panel::Confirm;Focus=0;
 }else if(Page==Panel::Options&&Row<4){
  Change(Row,Row==3&&Quality==2?-2:1);
 }else if(Page==Panel::Confirm&&Row==1){
  if(Game.AtTitle){FPlatformMisc::RequestExit(false);return;}
  Game.Save();
  if(!Game.ReadOnly&&!Game.WriteFailed)FPlatformMisc::RequestExit(false);
  else Focus=0;
 }else if(Game.AtTitle){Focus=Page==Panel::Options?3:4;Page=Panel::Title;}
 else{Focus=Page==Panel::Options?1:CanAdmin()?4:3;Page=Panel::Pause;}
}
void Layout(float W,float H){
 PanelScale=FMath::Min(W/620.f,H/650.f);
 if(Page==Panel::Title||Page==Panel::Network){
  Origin=FVector2D(FMath::Max(12.f*PanelScale,(W-520*PanelScale)*.17f),H*.5-294*PanelScale);
  return;
 }
 Origin=FVector2D(W*.5-260*PanelScale,H*.5-(Page==Panel::Lobby?305:Page==Panel::Options?263:Page==Panel::Pause&&CanAdmin()?273:(Page==Panel::Pause||Page==Panel::Admin)?239:205)*PanelScale);
}
int Rows()const{return Page==Panel::Lobby?7:(Page==Panel::Title||Page==Panel::Network||Page==Panel::Options)?5:Page==Panel::Pause?(CanAdmin()?5:4):Page==Panel::Admin?4:2;}
float RowY(int I)const{return Page==Panel::Lobby?94+I*65:Page==Panel::Decision?190+I*68:((Page==Panel::Title||Page==Panel::Network)?176.f:(Page==Panel::Confirm||Page==Panel::Restart)?190.f:132.f)+I*68;}
bool MenuInput(APlayerController* PC){
 if((Page==Panel::Lobby||Page==Panel::Decision)&&!Room.Active()){
  RemovalTarget.Reset();Page=Panel::Pause;Focus=2;
 }
 if(Page==Panel::Network&&(Room.Host||Room.Joined)){
  if(Room.Joined){
   Toggle(PC);Game.AtTitle=false;
  }else{
   Page=Panel::Title;SelectRow(PC,Game.HasSave?0:1);
   if(Game.AtTitle)Room.Close();
  }
  return true;
 }
 auto Down=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 if(Click.IsValid()&&FPlatformTime::Seconds()>ClickEnd){Click->Stop();Click.Reset();}
 if(Down(EKeys::Escape)){
  Drag=-1;
  if(Page==Panel::Admin)SelectRow(PC,3);
  else if(Page==Panel::Lobby)SelectRow(PC,6);
  else if(Page==Panel::Decision)SelectRow(PC,0);
  else if(Page==Panel::Title||Page==Panel::Network)SelectRow(PC,4);
  else if(Page==Panel::Options||Page==Panel::Confirm||Page==Panel::Restart)SelectRow(PC,Page==Panel::Options?4:0);
  else Toggle(PC);
  return true;
 }
 if(Page==Panel::Hidden){
  FRotator Now=PC->GetControlRotation();
  float DX,DY;PC->GetInputMouseDelta(DX,DY);
  if(Sense!=100&&!Game.PhoneOpen&&!Game.Closed&&(DX||DY)){
   auto Delta=(Now-PrevView).GetNormalized();
   Now=PrevView+Delta*(Sense*.01);
   Now.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Now.Pitch),-89.,89.);
   PC->SetControlRotation(Now);
  }
  PrevView=Now;return false;
 }
 if(Tune.IsValid()&&Wave.IsValid()&&Wave->GetAvailableAudioByteCount()<10000)Note(Wave.Get(),Beat++,false);
 int W,H;PC->GetViewportSize(W,H);Layout(W,H);
 float X,Y;
 bool Press=Down(EKeys::LeftMouseButton);
 if(PC->GetMousePosition(X,Y)){
  FVector2D P=(FVector2D(X,Y)-Origin)/PanelScale;
  if(!P.Equals(Cursor,.01)||Press){
   Cursor=P;
   if(P.X>=32&&P.X<=488&&Drag<0)for(int I=0;I<Rows();I++){
    if(Page==Panel::Lobby&&!LobbyButton(I))continue;
    if(Page==Panel::Title&&!Game.HasSave&&!I)continue;
    if(P.Y<RowY(I)||P.Y>RowY(I)+56)continue;
    Focus=I;
    if(Press){
     if(Page==Panel::Options&&I<4){
      if(I==3){if(P.X>=215)Change(I,0,int((P.X-215)/87));}
      else if(P.X>=210)Drag=I;
     }else SelectRow(PC,I);
    }
    break;
   }
  }
  if(Drag>=0){
   int Lo=Drag==2?25:0,Hi=Drag==2?200:100;
   int V=Lo+5*FMath::RoundToInt(FMath::Clamp((P.X-221.)/184.,0.,1.)*(Hi-Lo)/5.);
   if(V!=(Drag==0?Music:Drag==1?Effects:Sense))Change(Drag,0,V);
  }
 }
 if(Drag>=0&&!PC->IsInputKeyDown(EKeys::LeftMouseButton)){if(Drag==1)Audio(true);Drag=-1;}
 if(Down(EKeys::Down))Focus=(Focus+1)%Rows();
 if(Down(EKeys::Up))Focus=(Focus+Rows()-1)%Rows();
 if(Page==Panel::Lobby)while(!LobbyButton(Focus))Focus=(Focus+(Down(EKeys::Up)?6:1))%7;
 if(Page==Panel::Title&&!Game.HasSave&&Focus==0)Focus=Down(EKeys::Up)?4:1;
 if(Page==Panel::Options&&Focus<4){
  if(Down(EKeys::Right))Change(Focus,1);
  if(Down(EKeys::Left))Change(Focus,-1);
 }
 if(Down(EKeys::Enter))SelectRow(PC,Focus);
 return true;
}
void DrawMenu(AHUD* HUD,UCanvas* C,float W,float H){
 using namespace HalicUI;
 Layout(W,H);
 const bool Opt=Page==Panel::Options,Quit=Page==Panel::Confirm;
 const bool Title=Page==Panel::Title,Restart=Page==Panel::Restart;
 const bool Network=Page==Panel::Network;
 const float Height=Page==Panel::Lobby?610:(Title||Network)?588:Opt?526:Page==Panel::Pause&&CanAdmin()?546:(Page==Panel::Pause||Page==Panel::Admin)?478:410;
 auto Box=[&](float X,float Y,float Width,float Size,FLinearColor Col){
  HUD->DrawRect(Col,Origin.X+X*PanelScale,Origin.Y+Y*PanelScale,Width*PanelScale,Size*PanelScale);
 };
 auto Txt=[&](FString Str,float X,float Y,float Size,FLinearColor Color,bool Bold=false,float Align=0,float Max=450){
  FTextItem T(Str,Size*PanelScale,Bold,Color);
  FVector2D B=T.Fit(C,Max*PanelScale);
  C->DrawItem(T,Origin.X+X*PanelScale-Align*B.X,Origin.Y+Y*PanelScale-.5*B.Y);
 };
 HUD->DrawRect(FLinearColor(.002f,.009f,.015f,Title?.33f:.64f),0,0,W,H);
 Box(0,7,520,Height,FLinearColor(0,0,0,.28f));Box(0,0,520,Height,Ink);Box(0,0,520,4,Gold);
 if(Page==Panel::Admin){
  Txt(TEXT("Admin Paneli"),32,39,27,Cream,true);
  Txt(FString::Printf(TEXT("%d TL"),Game.Cash),488,39,20,Mint,true,1,205);
  Txt(Room.Host?TEXT("Para ortak kasaya eklenir ve kaydedilir."):TEXT("Eklenen para mevcut kaydına yazılır."),32,81,16,Muted);
  Txt(AdminNotice.IsEmpty()?FString(TEXT("Satış ve günlük kâr değişmez.")):AdminNotice,32,106,15,Gold);
  const TCHAR* Grants[]={TEXT("+500 TL"),TEXT("+5.000 TL"),TEXT("+50.000 TL"),TEXT("Geri")};
  for(int I=0;I<4;I++){
   float Y=RowY(I);
   Box(32,Y,456,56,I==Focus?Gold:FLinearColor(.022f,.059f,.068f));
   Txt(Grants[I],260,Y+28,18,I==Focus?Ink:Cream,true,.5f);
  }
  Txt(TEXT("Enter   Seç     ·     Esc   Geri"),260,447,14,Muted,false,.5f);
  return;
 }
 if(Page==Panel::Lobby||Page==Panel::Decision){
  const bool Decide=Page==Panel::Decision;
  const bool Leave=RemovalSlot<0;
  Txt(Room.Lobby.IsValid()?TEXT("STEAM   /   LOBİ"):TEXT("YEREL AĞ   /   LOBİ"),32,30,14,Gold,true);
  if(Decide){
   Txt(Leave?(Room.Host?TEXT("Lobi kapatılsın mı?"):TEXT("Lobiden ayrılmak istiyor musun?")):TEXT("Oyuncu atılsın mı?"),32,87,28,Cream,true);
   Txt(Leave?(Room.Host?FString(TEXT("Tüm misafirler kendi oyunlarına dönecek.")):FString(TEXT("Kendi oyununa döneceksin."))):RemovalName,32,142,18,Gold,true);
  }else{
   int Count=0;
   for(int I=0;I<4;I++)if(Room.Mask&(1<<I))++Count;
   Txt(FString::Printf(TEXT("Oyuncular    %d/4"),Count),32,65,26,Cream,true);
  }
  for(int I=0;I<Rows();I++){
   bool Selected=Focus==I&&(Decide||LobbyButton(I));
   float Y=RowY(I);
   Box(32,Y,456,56,Selected?Gold:FLinearColor(.022f,.059f,.068f));
   if(!Decide&&I<4){
    if(!(Room.Mask&(1<<I))){Txt(TEXT("Boş yer"),50,Y+28,16,Muted);continue;}
    Txt(Room.PlayerName(I),50,Y+28,18,Selected?Ink:Cream,true,0,245);
    const TCHAR* Role=I==0?(Room.Host?TEXT("Ev sahibi · Sen"):TEXT("Ev sahibi")):Room.Host?TEXT("Oyuncuyu at"):Room.Slot==I?TEXT("Sen"):TEXT("Misafir");
    Txt(Role,470,Y+28,15,Selected?Ink:Gold,true,1,155);
   }else{
    const TCHAR* Label=Decide?(I==0?TEXT("Vazgeç"):!Leave?TEXT("Oyuncuyu at"):Room.Host?TEXT("Lobiyi kapat"):TEXT("Lobiden ayrıl")):
      I==4?(LobbyButton(I)?TEXT("Arkadaş davet et"):Room.Host?TEXT("Yerel ağ · F10 ile kodu kopyala"):TEXT("Misafir olarak bağlısın")):
      I==5?(Room.Host?TEXT("Lobiyi kapat ve ayrıl"):TEXT("Lobiden ayrıl")):TEXT("Geri");
    Txt(Label,260,Y+28,18,Selected?Ink:!Decide&&!LobbyButton(I)?Muted:Cream,true,.5f);
   }
  }
  Txt(TEXT("Enter   Seç     ·     Esc   Geri"),260,Height-31,14,Muted,false,.5f);
  return;
 }
 if(Network){
  Txt(TEXT("HALİÇ SİMİT    /    1–4 OYUNCU"),36,40,15,Gold,true);
  Txt(TEXT("Online"),32,97,44,Cream,true);
  const bool Pending=Room.Busy()||Room.Active();
  Txt(FPlatformTime::Seconds()<Room.MessageUntil?Room.Message:Pending?TEXT("Bağlanılıyor…"):Room.InviteLobby.IsValid()?TEXT("Steam davetin hazır. Katıl’ı seç."):TEXT("Oda açarsan kendi kaydınla oynarsın."),36,143,15,Muted);
 }else if(Title){
  Txt(TEXT("İSTANBUL    /    HALİÇ"),36,40,15,Gold,true);
  Txt(TEXT("Haliç Simit"),32,97,46,Cream,true);
  Txt(Game.WriteFailed?TEXT("Oyun kaydedilemedi. Tekrar dene."):Game.ReadOnly?TEXT("Kayıt okunamadı. Yeni oyun için onay gerekli."):Game.HasSave?TEXT("Kaldığın yerden devam et veya yeni bir oyun başlat."):TEXT("İlk gününe başlamak için Yeni Oyun’u seç."),36,143,15,Muted);
 }else{
 int M=420+int((Game.AtTitle?Game.PreviewSave.Seconds:Game.Elapsed)*3);
 Txt(TEXT("HALİÇ   /   SİMİT"),32,37,14,Gold,true);
 if(!Game.AtTitle)Txt(FString::Printf(TEXT("%d. gün    %02d:%02d"),Game.Day,M/60,M%60),488,37,15,Muted,false,1);
 Txt(Restart?TEXT("Yeni oyuna başlansın mı?"):Opt?TEXT("Ayarlar"):Quit?TEXT("Oyundan çıkılsın mı?"):TEXT("Oyun duraklatıldı"),32,83,30,Cream,true);
 if(Restart)Txt(TEXT("Mevcut kaydın yerine yeni bir oyun kaydedilecek."),32,138,15,Muted);
 if(Quit)Txt(Game.AtTitle?TEXT("Kayıt dosyan değişmeyecek."):Game.WriteFailed||Game.ReadOnly?TEXT("Kayıt yapılamıyor. Çıkış iptal edildi."):TEXT("İlerlemen kaydedilecek. Kaldığın yerden devam edebilirsin."),32,138,15,Muted);
 }
 const TCHAR* MainRows[]={TEXT("Devam Et"),TEXT("Yeni Oyun"),TEXT("Online"),TEXT("Ayarlar"),TEXT("Çıkış")};
 const TCHAR* SteamAction=Room.Active()?TEXT("Lobi · Oyuncular"):
  Room.Busy()||Room.Overlay?TEXT("Steam bağlantısı bekleniyor…"):
  Room.InviteLobby.IsValid()?TEXT("Steam daveti için oyuna dön"):TEXT("Steam lobisi oluştur");
 const TCHAR* Titles[]={TEXT("Devam et"),TEXT("Ayarlar"),SteamAction,CanAdmin()?TEXT("Admin Paneli"):TEXT("Kaydet ve çık"),TEXT("Kaydet ve çık")};
 const TCHAR* Settings[]={TEXT("Müzik sesi"),TEXT("Oyun sesi"),TEXT("Fare hassasiyeti"),TEXT("Görüntü kalitesi"),TEXT("Geri")};
 const TCHAR* Levels[]={TEXT("Düşük"),TEXT("Orta"),TEXT("Yüksek")};
 for(int I=0;I<Rows();I++){
  bool Active=I==Focus,Control=Opt&&I<4;
  float Y=RowY(I);
  Box(32,Y,456,56,Active&&!Control?Gold:Active?Border:FLinearColor(.022f,.059f,.068f));
  if(Control&&Active)Box(32,Y,3,56,Gold);
  if(Network){
   const TCHAR* NetRows[]={TEXT("Steam lobisi oluştur"),TEXT("Steam davetine katıl"),TEXT("Yerel oda oluştur"),TEXT("Kodla katıl"),TEXT("Geri")};
   const TCHAR* Help[]={TEXT("F7 ile davet et"),TEXT("Steam arkadaşları"),TEXT("Kod kopyalanır"),TEXT("Panodan"),TEXT("Esc")};
   Txt(I==4&&(Room.Active()||Room.Busy())?TEXT("Bağlantıyı iptal et"):NetRows[I],52,Y+28,18,Active?Ink:Cream,true,0,257);
   Txt(Help[I],468,Y+28,14,Active?Ink:Muted,false,1,150);
   continue;
  }
  if(Title){
   Txt(MainRows[I],52,Y+28,19,Active?Ink:(!I&&!Game.HasSave)?Muted:Cream,true);
   if(!I){
    const auto& R=Game.PreviewSave;
    int Minutes=420+int(R.Seconds*3);
    Txt(Game.HasSave?FString::Printf(TEXT("%d. gün   %02d:%02d   /   %d TL"),R.Date,Minutes/60,Minutes%60,R.Money):TEXT("Kayıt yok"),468,Y+28,15,Active?Ink:Muted,false,1,260);
   }else if(Active)Txt(TEXT("›"),465,Y+26,25,Ink,true,1);
   continue;
  }
  Txt(Opt?Settings[I]:(Quit||Restart)?(I?(Restart?TEXT("Yeni oyuna başla"):Game.AtTitle?TEXT("Çıkış"):TEXT("Kaydet ve çık")):TEXT("Vazgeç")):Titles[I],Control?48:260,Y+28,Control?16:18,Active&&!Control?Ink:Cream,true,Control?0:.5f);
  if(Opt&&I<3){
   int V=I==0?Music:I==1?Effects:Sense;
   float A=I==2?(V-25)/175.f:V/100.f;
   Box(221,Y+26,184,4,Ink);Box(221,Y+26,A*184,4,Gold);Box(217+A*184,Y+19,8,18,Gold);
   Txt(FString::Printf(TEXT("%%%d"),V),474,Y+28,15,Mint,true,1);
  }else if(Opt&&I==3)for(int J=0;J<3;J++){
   Box(215+J*87,Y+10,82,36,J==Quality?Gold:Ink);
   Txt(Levels[J],256+J*87,Y+28,14,J==Quality?Ink:Cream,true,.5f);
  }
 }
 Txt(Network?TEXT("Enter   Seç     ·     Esc   Geri"):PrefsError?TEXT("Ayarlar kaydedilemedi"):Opt?TEXT("Fare veya yön tuşları ile ayarla    /    Esc  Geri"):Title?TEXT("Yön tuşları   /   Enter   Seç     ·     Esc   Çıkış"):(Quit||Restart)?TEXT("Esc   Vazgeç"):TEXT("Esc   Devam et     /     Enter   Seç"),260,Height-31,14,Muted,false,.5f);
}
void MenuProbe(APlayerController* PC){
 static int Stage=-4;static int SavedCash=0;
 static bool Frozen=false,Cancel=false,Started=false;
 static double T=0,At=0,CityTime=0;
 double Now=Game.World->GetTimeSeconds();
 if(Now-T<1.3)return;
 T=Now;
 auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
 switch(Stage++){
 case -4:SelectRow(PC,2);Shot(TEXT("OnlineQA.png"));At=Game.Clock;CityTime=Game.City->GetCurrentTime().AsSeconds();break;
 case -3:
  SelectRow(PC,4);Frozen=Page==Panel::Title&&Game.Clock==At&&CityTime==Game.City->GetCurrentTime().AsSeconds();
  SelectRow(PC,2);
  Cancel=Page==Panel::Network&&Rows()==5;
  SelectRow(PC,4);SelectRow(PC,3);SelectRow(PC,4);SelectRow(PC,4);SelectRow(PC,0);
  Cancel&=Page==Panel::Title;
  if(Game.HasSave){SelectRow(PC,1);Cancel&=Page==Panel::Restart;SelectRow(PC,0);}
  break;
 case -2:
  Room.QA=true;SelectRow(PC,2);
  if(Room.Start(true)){MenuInput(PC);Room.Close();}else Cancel=false;
  Room.QA=false;
  Started=Page==Panel::Hidden&&!Game.AtTitle&&Game.Generation>0;
  break;
 case -1:break;
 case 0:Toggle(PC);At=Game.Clock;CityTime=Game.City->GetCurrentTime().AsSeconds();break;
 case 1:Shot(TEXT("MenuPause.png"));break;
 case 2:{
  int StartCash=Game.Cash,Profit=Game.DailyProfit();
  SelectRow(PC,3);SelectRow(PC,0);SelectRow(PC,1);SelectRow(PC,2);
  Halic::Shop::Record Data{};
  Cancel&=Page==Panel::Admin&&Game.Cash==StartCash+55500&&Game.DailyProfit()==Profit&&Game.Read(Game.Generation%2,Data)&&Data.Money==Game.Cash;
  SavedCash=Game.Cash;Shot(TEXT("AdminQA.png"));break;
 }
 case 3:
  Game.LocalSlot=1;SelectRow(PC,0);Game.LocalSlot=0;
  Cancel&=Page==Panel::Pause&&Game.Cash==SavedCash&&!Game.WriteFailed;
  SelectRow(PC,1);Change(0,1);Change(1,-1);Change(2,1);break;
 case 4:Shot(TEXT("MenuOptions.png"));break;
 case 5:SelectRow(PC,4);
  Cancel&=Page==Panel::Pause&&Rows()==5;
  if(!Room.Online){
   SelectRow(PC,2);
   Cancel&=Page==Panel::Hidden&&!Room.Active()&&!Room.Busy()&&Room.Message.Contains(TEXT("Steam"));
   Toggle(PC);
  }
  Room.QA=true;
  if(Room.Start(true)){
   SelectRow(PC,2);Cancel&=Page==Panel::Lobby&&Rows()==7;
   Shot(TEXT("LobbyQA.png"));
  }else Cancel=false;
  break;
 case 6:
  SelectRow(PC,5);Cancel&=Page==Panel::Decision;
  SelectRow(PC,0);Cancel&=Room.Active()&&Page==Panel::Lobby;
  SelectRow(PC,6);Room.Close();Room.QA=false;
  SelectRow(PC,4);Cancel&=Page==Panel::Confirm;break;
 case 7:Shot(TEXT("MenuQuit.png"));break;
 case 8:SelectRow(PC,0);
  if(Game.Clock==At&&Game.City->GetCurrentTime().AsSeconds()==CityTime&&Page==Panel::Pause)SelectRow(PC,0);
  break;
 case 9:
  FFileHelper::SaveStringToFile(FString::Printf(TEXT("Title=%d Cancel=%d Started=%d Load=%d Resume=%d Before=%.2f After=%.2f Error=%d"),Frozen,Cancel,Started,Game.HasSave,int(Page==Panel::Hidden),At,Game.Clock,int(PrefsError)),*(FPaths::ProjectSavedDir()/TEXT("MenuQA.txt")));
  FPlatformMisc::RequestExit(false);break;
 }
}
