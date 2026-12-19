void DrawBusiness(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 using App=Halic::Shop::App;
 const auto PageId=Game.Page;
 const auto& B=Game.Book;
 float S=FMath::Min(W/530.f,H/658.f),X=W*.5f-243*S,Y=H*.5f-310*S;
 Game.ScreenOrigin={X,Y};Game.ScreenSize={486*S,620*S};
 float MX,MY;
 int Hover=HUD->GetOwningPlayerController()->GetMousePosition(MX,MY)?Game.PhoneHit({MX,MY}):0;
 auto Box=[&](float L,float T,float A,float D,FLinearColor C){HUD->DrawRect(C,X+L*S,Y+T*S,A*S,D*S);};
 auto Txt=[&](FString V,float L,float T,float Size,float Width,FLinearColor C,float Align=0){
  FTextItem Text(V,Size*S,true,C);auto Ext=Text.Fit(Canvas,Width*S);
  Canvas->DrawItem(Text,X+L*S-Align*Ext.X,Y+T*S-Ext.Y*.5);
 };
 auto Money=[](int N){return FString::Printf(TEXT("%d TL"),N);};
 auto Button=[&](int Id,FString V,float L,float T,float A,float D,bool Enabled=true){
  Box(L,T,A,D,!Enabled?Border:Hover==Id?Cream:Gold);
  Txt(V,L+A*.5,T+D*.5,16,A-10,Enabled?Ink:Muted,.5);
 };
 const FLinearColor Coral(.98,.38,.25),Ocean(.018,.126,.125);
 HUD->DrawRect(FLinearColor(.002,.007,.009,.63),0,0,W,H);
 Box(0,0,486,620,Ink);Box(0,0,486,4,Gold);
 const TCHAR* Titles[]={TEXT("Banka"),TEXT("Yorumlar"),TEXT("Hava durumu"),TEXT("Günlük görevler"),TEXT("Fiyatlar"),TEXT("İşletme"),TEXT("Şubeler ve üretim"),TEXT("Meydan dükkânı"),TEXT("Tabela yazısı")};
 Txt(Titles[int(PageId)-3],22,40,24,295,Cream);
 Txt(FString::Printf(TEXT("%d. gün"),Game.Day),462,40,16,130,Gold,1);
 auto Pair=[&](FString A,FString V,float T){
  Txt(A,33,T,16,255,Muted);Txt(V,453,T,18,150,Cream,1);
 };
 if(PageId==App::CafeMenu){
  Box(20,65,446,70,Ocean);
  Txt(Game.Cafe.Flags?FString(Game.Cafe.Name):FString(TEXT("SATILIK   /   Eski pastane")),32,85,18,420,Cream);
  Txt(FString::Printf(TEXT("Kasa %d TL    •    Bugünkü dükkân kazancı %d TL"),Game.Cash,Game.Cafe.Net),32,114,15,420,Mint);
  const TCHAR* Names[]={TEXT("Dükkânı satın al"),TEXT("2 ceviz masa"),TEXT("4 sandalye"),TEXT("Dekorasyon • bitkiler ve tablolar"),TEXT("Çay makinesi"),TEXT("Tost makinesi")};
  for(int I=0;I<6;I++){
   bool Owned=Game.Cafe.Flags&(1<<I);
   Button(90+I,FString(Names[I])+(Owned?TEXT("   ✓"):FString::Printf(TEXT("    /    %d TL"),Game.CafePrice(I))),20,143+48*I,446,41,!Owned&&(Game.Cafe.Flags||!I));
  }
  Button(96,TEXT("Dükkân adını değiştir"),20,431,446,41,Game.Cafe.Flags!=0);
  for(int J=0;J<2;J++){
   bool Done=Game.Cafe.Flags&(64<<J);
   FString Title=FString::Printf(TEXT("Teras %d • +2 masa"),J+1);
   Title+=Done?TEXT(" ✓"):FString::Printf(TEXT(" / %d TL"),Game.CafePrice(6+J));
   Button(97+J,Title,20+226*J,479,220,41,!Done&&Game.CanExpandCafe(J));
  }
  if(Game.Clock>=Game.Until)Txt((Game.Cafe.Flags&7)==7?FString::Printf(TEXT("%d masa • Terasa masa ve sandalyeler dahil"),Game.TableCount()):FString(TEXT("Teras için önce masa ve sandalye al")),243,538,14,445,Mint,.5);
 }else if(PageId==App::CafeName){
  Box(20,75,446,65,Ocean);
  Txt(Game.Draft.IsEmpty()?TEXT("Adını seç • En fazla 16 karakter"):Game.Draft,243,107,21,420,Cream,.5);
  auto Keys=Game.Cafe.Letters();
  for(int I=0;I<Keys.Len();I++)Button(100+I,Keys.Mid(I,1),23+40*(I%11),165+48*(I/11),36,43);
  Button(144,TEXT("Sil"),23,382,213,48);Button(145,TEXT("Temizle"),249,382,214,48);
  Button(146,TEXT("Tabelaya uygula"),23,451,440,50);
 }else if(PageId==App::Branches){
  const auto& F=Game.Firm;
  Box(20,65,446,70,Ocean);
  Txt(FString::Printf(TEXT("Kasa %d TL   •   %d araba   •   %d çalışan   •   %d şube"),Game.Cash,F.Carts,F.Staff,F.Count()),32,85,16,420,Cream);
  Txt(FString::Printf(TEXT("Gün sonu   /   Kira %d   Elektrik %d   Kalan maaş %d TL"),F.Rent(),F.Power(),F.Wages()-35*F.Paid),32,114,14,420,Mint);
  auto Action=[&](int I,FString V,bool Active){Button(70+I,V,20,143+42*I,446,37,Active);};
  Action(0,TEXT("Simit arabası satın al   /   240 TL"),F.Carts<3);
  Action(1,TEXT("Çalışan işe al   /   Günlük 35 TL"),F.Staff<F.Carts);
  Action(2,FString::Printf(TEXT("Maaşları şimdi öde   /   %d TL"),35*(F.Staff-F.Paid)),F.Paid<F.Staff);
  const TCHAR* Sites[]={TEXT("İskele"),TEXT("Meydan"),TEXT("Sahil")};
  for(int I=0;I<3;++I){
   bool Active=F.Open&(1<<I);
   Action(3+I,Active?FString::Printf(TEXT("%s   •   Açık   /   Bugün %d simit satıldı"),Sites[I],F.Units[I]):FString::Printf(TEXT("%s tezgâhını aç   /   15 TL günlük gider"),Sites[I]),!Active&&F.Count()<F.Staff);
  }
  Action(6,F.Oven?TEXT("Fırın açık   •   Şubelere üretim 6 TL/adet"):TEXT("Üretim fırını aç   /   600 TL + günlük 30 TL"),!F.Oven);
  Action(7,TEXT("24 simit üret   /   144 TL"),F.Oven&&!Game.Stock&&!Game.Stocking);
  Action(8,FString::Printf(TEXT("Devreden borcu öde   /   %d TL"),F.Debt),F.Debt>0);
 }else if(PageId==App::Bank){
  Box(20,77,446,111,Ocean);
  Pair(TEXT("Banka bakiyesi"),Money(B.Bank),110);Pair(TEXT("Kasadaki nakit"),Money(Game.Cash),156);
  Button(30,TEXT("50 TL yatır"),20,204,216,47);
  Button(31,TEXT("50 TL çek"),250,204,216,47);
  Txt(TEXT("Günlük net kâr  /  TL"),23,294,17,345,Gold);
  int Peak=FMath::Max(1,FMath::Abs(Game.DailyProfit()));
  for(int V:B.Profits)Peak=FMath::Max(Peak,FMath::Abs(V));
  Box(22,410,442,2,Border);
  for(int I=0;I<=B.Days;I++){
   int V=I?B.Profits[I-1]:Game.DailyProfit();
   float L=54+63*(B.Days-I),D=V*65.f/Peak;
   Box(L-15,410-FMath::Max(0.f,D),30,FMath::Max(2.f,FMath::Abs(D)),V<0?Coral:Mint);
   Txt(FString::FromInt(V),L,410-D+(V<0?14:-14),13,58,Cream,.5);
   Txt(I?FString::Printf(TEXT("G%d"),Game.Day-I):TEXT("Bugün"),L,510,12,60,I?Muted:Gold,.5);
  }
 }else if(PageId==App::Reviews){
  Box(20,76,446,81,Ocean);
  Txt(B.Reviews?FString::Printf(TEXT("%.1f / 5"),double(B.Stars)/B.Reviews):TEXT("Henüz puan yok"),35,116,25,225,Gold);
  Txt(FString::Printf(TEXT("%d yorum"),B.Reviews),448,116,16,175,Cream,1);
  const TCHAR* Notes[]={TEXT(""),TEXT("Bekledim ama sıram gelmedi."),TEXT("Biraz daha hızlı olabilirdi."),TEXT("Siparişim tam geldi."),TEXT("Hızlı servis, eline sağlık!"),TEXT("Vapura yetiştim, çok teşekkürler!")};
  for(int I=0;I<5;I++)if(B.Recent[I]){
   int N=B.Recent[I];float T=173+69*I;
   Box(20,T,446,62,Border);
   for(int J=0;J<5;J++){
    FVector2D Last;
    for(int K=0;K<=10;K++){
     float Angle=K*UE_PI/5-UE_PI*.5,R=K%2?3.3f:7.5f;
     FVector2D Pt(X+S*(42+19*J+R*FMath::Cos(Angle)),Y+S*(T+31+R*FMath::Sin(Angle)));
     if(K)HUD->DrawLine(Last.X,Last.Y,Pt.X,Pt.Y,J<N?Gold:Muted,1.6*S);
     Last=Pt;
    }
   }
   Txt(Notes[N],143,T+31,14,309,Cream);
  }
  if(!B.Reviews)Txt(TEXT("İlk müşterinin ardından yorumlar burada."),243,265,16,419,Muted,.5);
 }else if(PageId==App::Weather){
  int Hour=7+int(Game.Elapsed/20);
  Box(20,78,446,166,Ocean);
  Txt(TEXT("İSTANBUL   /   HALİÇ"),38,109,15,390,Mint);
  Txt(FString::Printf(TEXT("%d °C"),Game.Degrees(Hour)),38,177,40,190,Cream);
  Txt(Game.Forecast(Hour),448,180,19,210,Gold,1);
  for(int I=0;I<4;I++){
   int At=7+I*4;
   Pair(FString::Printf(TEXT("%02d.00   %s"),At,Game.Forecast(At)),FString::Printf(TEXT("%d °C"),Game.Degrees(At)),287+58*I);
  }
  Txt(TEXT("Oyun içi tahmin"),32,511,14,390,Muted);
 }else if(PageId==App::Tasks){
  Txt(FString::Printf(TEXT("Her görev +1 puan   /   Toplam %d puan"),Game.Goods.Points),23,95,16,430,Gold);
  const TCHAR* Names[]={TEXT("8 simit sat"),TEXT("5 müşteriye servis yap"),TEXT("15 TL bahşiş kazan")};
  for(int I=0;I<3;I++){
   float T=133+128*I;
   int N=Game.ProgressFor(I),Goal=Game.Goal(I);
   bool Done=B.Claimed&(1<<I);
   Box(20,T,446,113,Ocean);
   Txt(Names[I],36,T+31,17,260,Cream);
   Txt(FString::Printf(TEXT("%d / %d"),N,Goal),36,T+63,14,208,Muted);
   Box(36,T+87,245,7,Border);Box(36,T+87,245*FMath::Min(1.f,float(N)/Goal),7,Mint);
   Button(40+I,Done?TEXT("Alındı"):N>=Goal?TEXT("Ödülü al"):TEXT("Sürüyor"),306,T+32,144,49,!Done&&N>=Goal);
  }
 }else if(PageId==App::Prices){
  Txt(TEXT("Yeni siparişlerde geçerli   /   5 TL adım"),24,90,15,440,Muted);
  for(int I=0;I<6;I++){
   float T=115+64*I;bool Active=!I||Game.Has(I);
   Box(20,T,446,57,Border);
   Txt(Game.Item(I).Name,35,T+28,16,150,Cream);
   Txt(Active?Money(B.Price[I]):TEXT("Kilitli"),264,T+28,16,104,Active?Mint:Muted,.5);
   Button(50+2*I,TEXT("−"),334,T+6,53,45,Active&&B.Price[I]>Game.MinPrice(I));
   Button(51+2*I,TEXT("+"),397,T+6,53,45,Active&&B.Price[I]<Game.MaxPrice(I));
  }
 }else{
  Pair(TEXT("Satış + bahşiş"),Money(B.Revenue+Game.TipTotal),88);
  Pair(TEXT("Maliyet ve tüm giderler"),Money(Game.Expenses()),127);
  Pair(TEXT("Günlük net kâr"),Money(Game.DailyProfit()),166);
  Box(20,200,446,39,Ocean);
  Txt(TEXT("Ürün"),32,219,14,184,Mint);Txt(TEXT("Stok"),310,219,14,80,Mint,1);Txt(TEXT("Satılan"),447,219,14,105,Mint,1);
  for(int I=0;I<6;I++){
   float T=258+34*I;
   Txt(Game.Item(I).Name,32,T,16,190,Cream);
   Txt(I&&!Game.Has(I)?TEXT("Kilitli"):FString::FromInt(I?Game.Goods.Units[I]:Game.Stock),310,T,16,86,Gold,1);
   Txt(FString::FromInt(I?Game.Goods.Today[I]:Game.Sold),447,T,16,91,Cream,1);
  }
  Button(26,TEXT("Şubeler, maaşlar ve fırın   ›"),20,474,446,48);
 }
 if(Game.Clock<Game.Until)Txt(Game.Notice,243,538,14,442,Gold,.5);
 Button(4,TEXT("‹   Geri"),0,558,241,62);
 Button(3,TEXT("P   Kapat"),245,558,241,62);
}
