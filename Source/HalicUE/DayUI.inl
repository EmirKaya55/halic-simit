void Summary(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 const float S=FMath::Min(W/620.f,H/640.f);
 const float X=FMath::RoundToFloat(W*.5f-264*S);
 const float Y=FMath::RoundToFloat(H*.5f-270*S);
 auto Box=[&](float L,float T,float Width,float Height,FLinearColor Color){
  HUD->DrawRect(Color,X+L*S,Y+T*S,Width*S,Height*S);
 };
 auto Text=[&](const FString& Str,float L,float T,float Size,FLinearColor Color,float Align=0.f,bool Bold=false,float MaxWidth=464.f){
  FTextItem Content(Str,Size*S,Bold,Color);
  const FVector2D Bounds=Content.Fit(Canvas,MaxWidth*S);
  Canvas->DrawItem(Content,FMath::RoundToFloat(X+L*S-Bounds.X*Align),FMath::RoundToFloat(Y+T*S-Bounds.Y*.5f));
 };
 HUD->DrawRect(FLinearColor(.003f,.008f,.016f,.58f),0,0,W,H);
 Box(0,7,528,540,FLinearColor(0.f,0.f,0.f,.23f));
 Box(0,0,528,540,Border);
 Box(1,1,526,538,Ink);
 Box(0,0,528,4,Gold);
 Text(FString::Printf(TEXT("HALİÇ    /    %d. GÜN"),Game.Day),32,37,14,Gold,0.f,true,350.f);
 Text(FString::Printf(TEXT("%d puan   ·   %d / 500 TL"),Game.Goods.Points,Game.Goods.Progress),496,37,14,Muted,1.f);
 Text(TEXT("Gün sonu"),32,80,30,Cream,0.f,true);
 Box(32,113,464,1,Border);
 auto Row=[&](const TCHAR* Title,int Amount,float CenterY,const TCHAR* Unit){
  Text(Title,32,CenterY,16,Muted,0.f,false,316.f);
  Text(FString::Printf(TEXT("%d %s"),Amount,Unit),496,CenterY,17,Cream,1.f,true,132.f);
 };
 Row(TEXT("Satılan simit"),Game.Sold+Game.Firm.Remote(),135,TEXT("adet"));
 Row(TEXT("Satış geliri"),Game.Book.Revenue,166,TEXT("TL"));
 Row(TEXT("Maliyet ve tüm giderler"),Game.Expenses(),197,TEXT("TL"));
 Row(TEXT("Bahşiş"),Game.TipTotal,228,TEXT("TL"));
 Box(24,253,480,62,FLinearColor(.017f,.082f,.079f));
 Box(24,253,3,62,Mint);
 Text(TEXT("Günlük kâr"),40,284,17,Mint,0.f,true);
 Text(FString::Printf(TEXT("%d TL"),Game.DailyProfit()),488,284,24,Mint,1.f,true,216.f);
 Text(FString::Printf(TEXT("Kira %d   Elektrik %d   Maaş %d   Ceza %d   Borç %d TL"),Game.Firm.Rent(),Game.Firm.Power(),Game.Firm.Wages(),Game.Fines,Game.Firm.Debt),264,324,13,Gold,.5f,true,460.f);
 Row(TEXT("Kasadaki para"),Game.Cash,346,TEXT("TL"));
 Row(TEXT("Kalan simit"),Game.Stock,385,TEXT("adet"));
 Box(32,408,464,1,Border);
 const bool Error=Game.WriteFailed||Game.ReadOnly;
 Text(Error?TEXT("Kayıt yapılamadı. Önceki kayıt korundu."):
  Game.State==Halic::Job::Outbound?TEXT("Ödenen sipariş sabah yola devam edecek."):
  Game.State==Halic::Job::Waiting?TEXT("Kurye sabah arabada seni bekleyecek."):
  TEXT("Paran ve kalan simitlerin yarına devredildi."),264,433,14,Error?Gold:Muted,.5f);
 Box(32,460,464,48,Gold);
 Text(Room.Joined?TEXT("Ev sahibi bekleniyor"):TEXT("ENTER    /    Ertesi güne başla"),264,484,15,Ink,.5f,true);
 Text(TEXT("Esc   Menü"),264,560,14,Cream,.5f);
}
void TestDay(APlayerController* PC){
 static int Step=0;
 static double Start=0;
 double Time=Game.World->GetTimeSeconds();
 if(Step==99||Time<.6)return;
 if(Game.Test==1&&Step==0){
  Game.OnDuty=true;Game.Interact(true,false);Game.Elapsed=200;
  PC->SetControlRotation(FRotator(-8,74,0));Step=1;
 }else if(Game.Test==2){
  if(Step==0&&Game.State==Halic::Job::Outbound){Step=1;Game.Elapsed=200;}
  if(Step==1&&Game.State==Halic::Job::Waiting){Game.Interact(false,true);Step=2;}
  if(Step==2&&Game.Sold>0){Game.Elapsed=239.9;Step=3;}
  if(Step==3&&Game.Elapsed>=Game.Duration&&!Game.Closed&&Game.Waiting<0){Game.Run(PC,0,true);}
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
