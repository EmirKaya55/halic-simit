void DrawFreight(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 if(!Game.Scooter||Room.Picking||Room.Overlay)return;
 auto* PC=HUD->GetOwningPlayerController();
 if(!PC||!PC->GetPawn())return;
 const FVector2D P=Game.XY(PC->GetPawn());
 const bool Driving=Game.OnBike(),Loaded=Game.LoadCount>0;
 const bool Nearby=(Game.BikePos-P).Size()<185;
 const bool Vendor=Game.AtDepot(P);
 if(!Driving&&Game.Rider>=0)return;
 const float S=FMath::Min(W/1100.f,H/720.f);
 auto Line=[&](FString Str,float X,float Y,int Pt,FLinearColor Col,float Width){
  FTextItem T(Str,Pt*S,true,Col);T.Fit(Canvas,Width*S);Canvas->DrawItem(T,X*S,Y*S);
 };
 if(!Driving&&!Nearby&&!Vendor&&!Loaded&&((P-Game.Stand()).Size()>440||Game.OnDuty||Game.Pushing||Game.Stocking||Game.State!=Halic::Job::Idle))return;
 FVector2D Goal=Driving?(Loaded?Game.Stand():Game.Depot):Game.BikePos;
 auto D=Goal-P;
 double Angle=FRotator::NormalizeAxis(FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X))-PC->GetControlRotation().Yaw);
 const TCHAR* Dir=FMath::Abs(Angle)<20?TEXT("İleri"):FMath::Abs(Angle)>150?TEXT("Arkanda"):Angle>0?TEXT("Sağ"):TEXT("Sol");
 FString Nav=FString::Printf(TEXT("%s   ·   %s   %.1f m"),Driving?(Loaded?TEXT("Tezgâh"):TEXT("Toptancı")):TEXT("Yük scooter’ı"),Dir,D.Size()/100);
 if(!Driving){
  if(Vendor&&!Loaded)Nav=TEXT("Toptancı   ·   ")+Nav;
  if(Nearby)Nav=Loaded?FString::Printf(TEXT("J   Bin   ·   %d × %s"),Game.LoadCount,Game.Item(Game.Freight).Name):FString(TEXT("J   ·   Yük scooter’ına bin"));
  HUD->DrawRect(Ink,20*S,150*S,305*S,44*S);
  Line(Nav,33,161,16,Gold,278);return;
 }
 bool Buying=Vendor&&!Loaded;
 HUD->DrawRect(Ink,20*S,150*S,344*S,(Buying?158:110)*S);
 HUD->DrawRect(Gold,20*S,150*S,4*S,(Buying?158:110)*S);
 Line(Buying?TEXT("TOPTANCI   /   TOPLU ALIM"):Nav,36,162,18,Gold,310);
 if(Buying){
  int Id=Game.ChoiceId,N=Game.Lot;
  int Price=Game.WholesaleCost(Id,N);
  Line(FString::Printf(TEXT("%d × %s    ·    %%%d indirim"),N,Game.Item(Id).Name,Game.Rebate(N)),36,192,17,Cream,308);
  Line(FString::Printf(TEXT("%d TL    /    %d TL tasarruf"),Price,N*Game.Item(Id).Buy-Price),36,218,16,Mint,308);
  Line(TEXT("I  Ürün     O  Adet     J  İn"),36,248,15,Cream,308);
  FString Error=Game.BulkError(Id,N);
  Line(Error.IsEmpty()?FString(TEXT("U   Satın al ve yükle")):Error,36,275,16,Gold,308);
 }else{
  Line(Loaded?FString::Printf(TEXT("Yük   ·   %d × %s"),Game.LoadCount,Game.Item(Game.Freight).Name):FString(TEXT("Kasa boş   ·   Toptancıya sür")),36,194,16,Cream,310);
  Line(Loaded&&D.Size()<=315?TEXT("U   Tezgâha boşalt"):TEXT("WASD   Sür      J   İn"),36,224,16,Mint,310);
 }
}
