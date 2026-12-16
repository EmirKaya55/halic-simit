void DrawTill(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 const bool CafeMode=Game.DeskOpen;
 const int Sum=CafeMode?Game.DeskSum:Game.Selected;
 const FString& Error=CafeMode?Game.DeskError:Game.TillError;
 auto* PC=HUD->GetOwningPlayerController();
 const float S=Game.TillScale(W,H),X=W*.5f-285*S,Y=H*.5f-204*S;
 auto Box=[&](float L,float T,float A,float B,FLinearColor Color){HUD->DrawRect(Color,X+L*S,Y+T*S,A*S,B*S);};
 auto Text=[&](FString Str,float L,float T,float Size,float Width,FLinearColor Color,float Align=.5f){
  FTextItem Item(Str,Size*S,true,Color);
  auto B=Item.Fit(Canvas,Width*S);
  Canvas->DrawItem(Item,X+L*S-Align*B.X,Y+T*S-B.Y*.5);
 };
 HUD->DrawRect(FLinearColor(.003,.007,.01,.62),0,0,W,H);
 Box(0,0,570,408,Ink);Box(0,0,570,4,Gold);
 Text(TEXT("Haliç   /   Kasa"),25,34,22,230,Cream,0);
 Text((CafeMode?Game.DeskLabel():Game.Basket()),545,34,15,245,Muted,1);
 const TCHAR* Labels[]={TEXT("Satış tutarı"),TEXT("Alınan nakit"),TEXT("Seçtiğin para üstü")};
 const int Values[]={(CafeMode?Game.CurrentBill().Price():Game.Due()),(CafeMode?Game.CurrentBill().PaidNote():Game.Tender),Sum};
 for(int I=0;I<3;++I){
  float L=25+I*176;
  Box(L,61,168,83,I==2?FLinearColor(.018,.157,.129):Border);
  Text(Labels[I],L+84,82,14,152,Cream);
  Text(FString::Printf(TEXT("%d TL"),Values[I]),L+84,116,24,152,I==2?Mint:Gold);
 }
 Text(TEXT("Para üstü için banknotları seç"),25,164,15,510,Muted,0);
 const int Hover=Game.TillHit(PC);
 const FLinearColor Palette[]={{.84,.68,.45},{.85,.43,.39},{.5,.8,.59},{.95,.62,.3},{.43,.68,.91}};
 for(int I=0;I<5;I++){
  float L=25+106*I;
  Box(L,185,96,81,Hover==I?Cream:Palette[I]);
  Box(L+7,192,22,20,Ink);
  Text(FString::FromInt(I+1),L+18,202,12,18,Cream);
  Text(FString::Printf(TEXT("%d TL"),Game.Bills[I]),L+48,237,20,86,Ink);
 }
 if(Sum&&Life.Time-Life.BillTime<.48&&Life.LastBill>0){
  int K=0;while(K<4&&Game.Bills[K]!=Life.LastBill)++K;
  const float P=FMath::SmoothStep(0.,.48,Life.Time-Life.BillTime);
  float L=FMath::Lerp(25.f+106*K,422.f,P),T=185-42*P-8*FMath::Sin(P*UE_PI);
  Box(L+3,T+4,96,46,Ink);Box(L,T,96,46,Palette[K]);
  Box(L+5,T+5,86,2,Ink);Box(L+5,T+39,86,2,Ink);
  Text(FString::Printf(TEXT("%d TL"),Life.LastBill),L+48,T+23,16,82,Ink);
 }
 Text(Error.IsEmpty()?(CafeMode?TEXT("Onayladıktan sonra R ile para üstünü ver."):TEXT("Bahşiş ayrıca eklenir.")):Error,285,288,15,514,Error.IsEmpty()?Muted:FLinearColor(1,.41,.27));
 Box(25,310,185,52,Hover==5?Gold:Border);
 Text(TEXT("Sil   ·   Backspace"),117,336,15,167,Hover==5?Ink:Cream);
 Box(220,310,325,52,Hover==6?Cream:Mint);
 Text(TEXT("Para üstünü hazırla   ·   Enter"),382,336,16,300,Ink);
 Text(TEXT("E   Kasayı kapat      /      Esc   Duraklat"),285,385,13,516,Muted);
}
void DrawPayment(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 const float S=FMath::Min(W/560.f,H/680.f);
 auto* PC=HUD->GetOwningPlayerController();
 const bool Till=Game.Pay==Halic::Shop::Payment::Counting;
 const bool Card=Game.CardOrder();
 const FVector Target=Card?Game.PosPoint()+FVector(0,0,38):Till?Game.TillPoint()+FVector(0,0,40):Game.Buyers[Game.Waiting]->GetActorLocation()+FVector(0,0,177);
 FVector2D Pt;
 if(!PC->ProjectWorldLocationToScreen(Target,Pt,true))Pt={W*.5,H*.22};
 const float X=FMath::Clamp(float(Pt.X)-124*S,10*S,W-258*S);
 const float Y=FMath::Clamp(float(Pt.Y)-78*S,88*S,H-185*S);
 HUD->DrawRect(Ink,X,Y,248*S,68*S);HUD->DrawRect(Gold,X,Y,4*S,68*S);
 auto Line=[&](FString Str,float T,FLinearColor C){
  FTextItem Item(Str,16*S,true,C);auto B=Item.Fit(Canvas,224*S);
  Canvas->DrawItem(Item,X+124*S-B.X*.5,Y+T*S-B.Y*.5);
 };
 if(Room.Joined&&Till&&Room.Typed>0){
  Line(FString::Printf(TEXT("%s   /   %d TL"),Card?TEXT("POS"):TEXT("Para üstü"),Room.Typed),19,Mint);
  Line(Card?FString::Printf(TEXT("Tutar %d TL"),Game.Due()):FString::Printf(TEXT("Tutar %d TL   /   Nakit %d TL"),Game.Due(),Game.Tender),46,Cream);
 }else if(Card){
  Line(Till?TEXT("POS   /   Kartlı ödeme"):Game.TapTime<.94?TEXT("Kart okunuyor…"):TEXT("Onaylandı"),19,Mint);
  Line(FString::Printf(TEXT("%s   /   %d TL"),*Game.Basket(),Game.Due()),46,Cream);
 }else{
 Line(Till?TEXT("KASA"):Game.Pay==Halic::Shop::Payment::Offered?TEXT("Nakit ödeme"):TEXT("Para üstü bekliyorum"),19,Gold);
 Line(FString::Printf(TEXT("Tutar %d TL   /   Nakit %d TL"),Game.Due(),Game.Tender),46,Cream);
 }
 HUD->DrawRect(Game.AtTill?Gold:Cream,W*.5-2,H*.5-2,4,4);
}
