void Summary(AHUD* HUD,UFont* Font,float W,float H){
 const float S=FMath::Min(W/760.f,H/700.f);
 const float X=W*.5f-264*S,Y=H*.5f-268*S;
 const FLinearColor Gold(1,.69f,.28f),Ink(.011f,.035f,.048f),Cream(1,.95f,.83f),Mint(.42f,.92f,.69f),Muted(.63f,.77f,.79f);
 auto Box=[&](float L,float T,float Width,float Height,FLinearColor Color){
  HUD->DrawRect(Color,X+L*S,Y+T*S,Width*S,Height*S);
 };
 auto Text=[&](FString Str,float L,float T,float Size,FLinearColor Color,int Align=0){
  float A=0,B=0;
  HUD->GetTextSize(Str,A,B,Font,1);
  float Scale=Size*S/FMath::Max(1.f,B);
  HUD->DrawText(Str,Color,X+L*S-A*Scale*Align*.5f,Y+T*S,Font,Scale);
 };
 HUD->DrawRect(FLinearColor(.003f,.008f,.016f,.61f),0,0,W,H);
 Box(0,0,528,536,Ink);Box(0,0,528,5,Gold);
 Text(FString::Printf(TEXT("HALİÇ    /    %d. GÜN"),Game.Day),32,26,19,Gold);
 Text(TEXT("19.00"),496,26,19,Muted,2);
 Text(TEXT("Gün sonu"),32,55,39,Cream);
 Box(32,112,464,1,FLinearColor(.09f,.18f,.20f));
 auto Row=[&](const TCHAR* Title,int Amount,float Top,const TCHAR* Unit){
  Text(Title,32,Top,21,Muted);
  Text(FString::Printf(TEXT("%d %s"),Amount,Unit),496,Top,22,Cream,2);
 };
 Row(TEXT("Satılan simit"),Game.Sold,119,TEXT("adet"));
 Row(TEXT("Satış geliri"),Game.Sold*15,150,TEXT("TL"));
 Row(Game.UpgradeSpend?TEXT("Simit maliyeti + vitrin gideri"):TEXT("Satılan simitlerin maliyeti"),Game.Sold*10+Game.UpgradeSpend,181,TEXT("TL"));
 Row(TEXT("Bahşiş"),Game.TipCount*Halic::TipValue,212,TEXT("TL"));
 Box(24,251,480,64,FLinearColor(.017f,.092f,.095f));
 Text(TEXT("Günlük kâr"),40,270,24,Mint);
 Text(FString::Printf(TEXT("%d TL"),Game.DailyProfit()),488,265,32,Mint,2);
 Row(TEXT("Kasadaki para"),Game.Cash,332,TEXT("TL"));
 Row(TEXT("Kalan simit"),Game.Stock,369,TEXT("adet"));
 const bool Error=Game.WriteFailed||Game.ReadOnly;
 Text(Error?TEXT("Kayıt yapılamadı. Önceki kayıt korundu."):
  Game.State==Halic::Job::Outbound?TEXT("Ödenen sipariş sabah yola devam edecek."):
  Game.State==Halic::Job::Waiting?TEXT("Kurye sabah arabada seni bekleyecek."):
  TEXT("Paran ve kalan simitlerin yarına devredildi."),264,416,17,Error?Gold:Muted,1);
 Box(32,461,464,46,Gold);
 Text(TEXT("ENTER    /    Ertesi güne başla"),264,473,21,Ink,1);
 Text(TEXT("Esc   Kaydet ve çık"),264,547,18,Cream,1);
}
void TestDay(APlayerController* PC){
 static int Step=0;
 static double Start=0;
 double Time=Game.World->GetTimeSeconds();
 if(Step==99||Time<.6)return;
 if(Game.Test==1&&Step==0){
  Game.Interact(true,false);Game.Elapsed=200;
  PC->SetControlRotation(FRotator(-8,74,0));Step=1;
 }else if(Game.Test==2){
  if(Step==0&&Game.State==Halic::Job::Outbound){Step=1;Game.Elapsed=220;}
  if(Step==1&&Game.State==Halic::Job::Waiting){Game.Interact(false,true);Step=2;}
  if(Step==2&&Game.Sold==1){Game.Elapsed=239.9;Step=3;}
  if(Step==3&&Game.Closed){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("GunSonu.png")),false,false);
   Start=Time;Step=4;
  }
 }else if(Game.Test==3&&Step==0&&Game.Closed){Game.BeginDay(PC);Step=1;}
 if((Game.Test==1&&Time>=3)||(Game.Test==2&&Step==4&&Time-Start>2)||(Game.Test==3&&Step==1&&Time>1.2)||Time>35){
  Game.Save();
  const FString Report=FString::Printf(TEXT("Test=%d Stage=%d Day=%d Seconds=%.2f Closed=%d Cash=%d Stock=%d Sold=%d Profit=%d Job=%d Yaw=%.1f City=%d Sun=%d SaveOK=%d"),Game.Test,Step,Game.Day,Game.Elapsed,int(Game.Closed),Game.Cash,Game.Stock,Game.Sold,Game.DailyProfit(),int(Game.State),PC->GetControlRotation().Yaw,int(Game.City.IsValid()),int(Game.Sun.IsValid()),int(!Game.ReadOnly&&!Game.WriteFailed));
  FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("GunTest%d.txt"),Game.Test)));
  Step=99;FPlatformMisc::RequestExit(false);
 }
}
