void DrawCustomerRequests(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 if(Game.ByTools||Game.ByCart||Game.LookingGlass){
  HUD->DrawRect(Ink,W*.5-3,H*.5-3,6,6);
  HUD->DrawRect(Game.ToolTarget||Game.LookingGlass?Gold:Cream,W*.5-2,H*.5-2,4,4);
 }
 auto* PC=HUD->GetOwningPlayerController();
 if(!PC||!PC->GetPawn()||(Halic::Shop::XY(PC->GetPawn())-Halic::SalesCounter-Game.CartOffset).Size()>750)return;
 const float S=FMath::Min(W/570.f,H/780.f);
 for(int I=0;I<12;I++){
  const auto& R=Game.Requests[I];
  if(R.VisibleUntil<=Game.Clock)continue;
  bool Active=I==Game.Waiting;
  FVector2D Point;
  bool Visible=PC->ProjectWorldLocationToScreen(Game.Buyers[I]->GetActorLocation()+FVector(0,0,176),Point,true);
  if(!Active&&(!Visible||Point.X<0||Point.X>W||Point.Y<0||Point.Y>H))continue;
  if(!Visible||Point.Y<0||Point.Y>H||Point.X<0||Point.X>W)Point=FVector2D(W*.5,H*.29);
  float Width=Active?314:194,Height=Active?116+(Game.Extra()?27:0):38;
  float X=FMath::Clamp(float(Point.X)-Width*S/2,14*S,W-(Width+14)*S);
  float Y=FMath::Clamp(float(Point.Y)-(Height+12)*S,92*S,H-(Height+138)*S);
  auto Text=[&](FString Str,float Left,float Top,float Size,FLinearColor Color,float Align=0){
   FTextItem Item(Str,Size*S,true,Color);
   auto B=Item.Fit(Canvas,(Width-24)*S);
   Canvas->DrawItem(Item,X+Left*S-Align*B.X,Y+Top*S-B.Y*.5);
  };
  HUD->DrawRect(Ink,X,Y,Width*S,Height*S);
  if(!Active){
   Text(R.Bought?TEXT("Teşekkürler!"):TEXT("Vaktim kalmadı!"),97,19,15,R.Bought?Mint:Gold,.5);
   continue;
  }
  if(Game.Extra()){
   Text(FString::Printf(TEXT("+ 1 %s"),Game.Item(Game.Extra()).Name),14,20,16,Gold);
   Y+=27*S;
  }
  float Ratio=float(Game.Left()/Game.Patience);
  FLinearColor Green(.11f,.94f,.38f),Amber(1,.62f,.055f),Red(1,.075f,.05f);
  FLinearColor Tint=Ratio>.5f?FMath::Lerp(Amber,Green,Ratio*2-1):FMath::Lerp(Red,Amber,Ratio*2);
  Text(FString::Printf(TEXT("%d simit   ·   %s"),R.Quantity,R.Card?TEXT("Kart"):TEXT("Nakit")),14,20,17,Cream);
  Text(FString::Printf(TEXT("%.1f sn"),FMath::CeilToDouble(Game.Left()*10)/10),300,20,17,Tint,1);
  HUD->DrawRect(Border,X+14*S,Y+38*S,286*S,7*S);
  HUD->DrawRect(Tint,X+14*S,Y+38*S,286*S*Ratio,7*S);
  const int Packed=Game.Tip.Packed(Game.Clock);
  Text(FString::Printf(TEXT("Kese   %d/%d"),Packed,R.Quantity),14,64,16,Packed==R.Quantity?Mint:Cream);
  for(int N=0;N<R.Quantity;++N)
   HUD->DrawRect(N<Packed?Mint:Border,X+(116+N*17)*S,Y+59*S,12*S,10*S);
  Text(FString::Printf(TEXT("%d TL"),Game.Due()),300,64,16,Cream,1);
  Text(FString::Printf(TEXT("Bahşiş  +%d TL"),Game.Bonus()),14,94,15,Tint);
  const TCHAR* Prompt=TEXT("Servise gel");
  if(Game.FocusBuyer>=0){
   if(!Game.Station.Tongs||!Game.Station.Sack)Prompt=TEXT("Maşa + kese");
   else if(Game.NeedNext())Prompt=Game.Lift<.99?TEXT("Camı aç"):TEXT("F   Simit al");
   else if(!Game.Tip.Bagging)Prompt=TEXT("Sol tık   Koy");
   else if(Game.WantsDrink())Prompt=Game.CoolerOpen?TEXT("F   Dolaptan al"):TEXT("E   Dolabı aç");
   else if(Game.Filled())Prompt=Game.CanHandOver?TEXT("R   Teslim et"):TEXT("Yaklaş");
   else Prompt=TEXT("Hazırlanıyor");
  }
  Text(Prompt,300,94,14,Gold,1);
 }
}
