// Screen-space glow follows the projected contour of each interaction.
void DrawInteractionHints(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 auto* PC=HUD->GetOwningPlayerController();
 if(!PC||!PC->GetPawn()||Room.Picking||Room.Overlay||Room.Paused||Room.Backing)return;
 const auto P=Game.XY(PC->GetPawn());
 const float S=FMath::Clamp(FMath::Min(W/1120.f,H/750.f),.82f,1.65f);
 const float Pulse=.85f+.12f*FMath::Sin(float(Game.Clock*3.4));
 TArray<FBox2D> Taken;
 TArray<TFunction<void()>> Tags;
 auto Stroke=[&](FVector2D A,FVector2D B,float Width,float Alpha){
  const FVector2D Delta=B-A;
  if(Delta.SizeSquared()<.1)return;
  FCanvasTileItem Strip(A-FVector2D(0,Width*.5),FVector2D(Delta.Size(),Width),FLinearColor(1,.66,.16,Alpha));
  Strip.BlendMode=SE_BLEND_Translucent;
  Strip.PivotPoint=FVector2D(0,.5);
  Strip.Rotation=FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X)),0);
  Canvas->DrawItem(Strip);
 };
 auto Mark=[&](TArray<FVector> WorldPoints,FString Key,FString Verb){
  TArray<FVector2D> Points;
  FBox2D Bounds(ForceInit);
  for(auto V:WorldPoints){
   FVector2D Pt;
   if(!PC->ProjectWorldLocationToScreen(V,Pt,true))continue;
   if(Pt.X< -W||Pt.X>2*W||Pt.Y< -H||Pt.Y>2*H)continue;
   Points.Add(Pt);Bounds+=Pt;
  }
  if(Points.Num()<3)return;
  FVector2D Mid=Bounds.GetCenter();
  if(Mid.X<0||Mid.X>W||Mid.Y<0||Mid.Y>H)return;
  Points.Sort([](const FVector2D& A,const FVector2D& B){return A.X==B.X?A.Y<B.Y:A.X<B.X;});
  TArray<FVector2D> Hull;
  for(int Pass=0;Pass<2;Pass++){
   const int Start=Hull.Num();
   for(int I=0;I<Points.Num();I++){
    const auto& V=Points[Pass?Points.Num()-1-I:I];
    while(Hull.Num()>=Start+2&&FVector2D::CrossProduct(Hull.Last()-Hull.Last(1),V-Hull.Last())<=0)Hull.Pop();
    Hull.Add(V);
   }
   Hull.Pop();
  }
  if(Hull.Num()<3)return;
  auto Glow=[&](float Thickness,float Alpha){
   for(int I=0;I<Hull.Num();I++){
    auto A=Hull[I],B=Hull[(I+1)%Hull.Num()];
    Stroke(A,B,Thickness*S,Alpha*Pulse);
   }
  };
  Glow(11,.08);Glow(5,.19);Glow(1.65,.82);
  if(Key.IsEmpty())return;
  Tags.Add([&,Key,Verb,Bounds,Mid](){
  FTextItem Button(Key,14*S,true,Ink),Label(Verb,14*S,true,Cream);
  const auto K=Button.Fit(Canvas,84*S),L=Label.Fit(Canvas,166*S);
  float Cap=K.X+16*S,BW=Cap+L.X+26*S,BH=33*S;
  float X=FMath::Clamp(float(Mid.X)-BW*.5f,8*S,W-BW-8*S);
  float Y=FMath::Clamp(float(Bounds.Min.Y)-BH-13*S,103*S,H-142*S-BH);
  for(int I=0;I<7;I++){
   float Top=Y+(I%2?1:-1)*((I+1)/2)*(BH+6*S);
   if(Top<100*S||Top+BH>H-124*S)continue;
   FBox2D Rect(FVector2D(X,Top),FVector2D(X+BW,Top+BH));
   if(Taken.ContainsByPredicate([&](const FBox2D& R){return R.Intersect(Rect);}))continue;
   Taken.Add(Rect.ExpandBy(3*S));
   Stroke(FVector2D(X+BW*.5,Top+BH*.5),FVector2D(Mid.X,Bounds.Min.Y),S,.58);
   HUD->DrawRect(Ink,X,Top,BW,BH);
   HUD->DrawRect(Gold,X+4*S,Top+4*S,Cap,BH-8*S);
   Canvas->DrawItem(Button,X+12*S,Top+(BH-K.Y)*.5);
   Canvas->DrawItem(Label,X+Cap+14*S,Top+(BH-L.Y)*.5);
   break;
  }
  });
 };
 auto Box=[&](FVector Center,FVector Ext,FString Key,FString Verb){
  TArray<FVector> Corners;
  for(int I=0;I<8;I++)Corners.Add(Center+Ext*FVector(I&1?1:-1,I&2?1:-1,I&4?1:-1));
  Mark(Corners,Key,Verb);
 };
 auto Mesh=[&](UProceduralMeshComponent* M,FString Key,FString Verb){
  if(!M||!M->IsVisible())return;
  TArray<FVector> V;
  for(int I=0;I<M->GetNumSections();I++){
   auto* Section=M->GetProcMeshSection(I);
   if(!Section)continue;
   auto& Data=Section->ProcVertexBuffer;
   for(int J=0;J<Data.Num();J+=FMath::Max(1,Data.Num()/110))
    V.Add(M->GetComponentTransform().TransformPosition(Data[J].Position));
  }
  Mark(V,Key,Verb);
 };
 auto Collect=[&](){
 const auto Offset=FVector(Game.CartOffset,0);
 if(!Game.Visiting()&&!Game.Pushing){
  const int Pet=Game.PetFocus(PC);
  if(Pet>=0){
   for(const auto& A:Life.Wildlife.Flock)if(A.Id==Pet)Mesh(A.Body,TEXT("K"),TEXT("Sev   ·   H  Simit ver"));
  }else for(const auto& A:Life.Wildlife.Flock)if(A.Kind==3&&PC->GetControlRotation().Vector().Dot((A.Body->GetComponentLocation()-PC->GetPawn()->GetActorLocation()).GetSafeNormal())>.95){Mesh(A.Body,TEXT("T"),TEXT("Simit at"));break;}
 }
 if(Game.CafeActive()&&Game.InCafeRoom(P)){
  using PhaseD=Halic::Shop::PhaseD;
  int Focus=Game.DiningFocus(P);
  const bool Checkout=Game.DeskFocus(P,Game.LocalSlot);
  if(Game.CafeBuyer()>=0&&Game.CurrentBill().Step!=PhaseD::WalkToPay){
   const auto& Bill=Game.CurrentBill();
   FString Status=Bill.Card()?TEXT("POS"):TEXT("Nakit al");
   if(Bill.Desk())Status=TEXT("İşlemde");
   if(Bill.Step==PhaseD::Tapping)Status=Bill.Time>1.15?TEXT("Okunuyor"):TEXT("Onaylandı");
   if(Bill.Step==PhaseD::Change)Status=TEXT("Üstünü ver");
   Box(Game.CafeBase()+FVector(498,Bill.Card()?26.:-21.,122),{16,16,13},
       Checkout?(Bill.Step==PhaseD::Change?TEXT("R"):TEXT("E")):TEXT("Kasa"),
       FString::Printf(TEXT("%s • %d TL"),*Status,Bill.Step==PhaseD::Change?Bill.PaidNote()-Bill.Price():Bill.Price()));
  }
  for(int I=0;I<Game.TableCount();I++){
   auto& D=Game.Dining.Seats[I];
   using Surface=Halic::Shop::SurfaceState;
   auto& Dirt=Game.Surfaces[I];
   if(Dirt.State!=Surface::Clean){
    bool Ready=Dirt.State==Surface::Crumbs;
    bool Can=Game.CanClear(I,P,Game.LocalSlot)&&!Checkout&&(Ready||Focus==I);
    FString Verb=Ready?TEXT("Basılı tut • Masayı sil"):Dirt.State==Surface::Glass?TEXT("Bardağı topla"):TEXT("Tabağı topla");
    if(Dirt.Cleaner){
     Can=Dirt.Cleaner==Game.LocalSlot+1;
     Verb=FString::Printf(TEXT("Siliniyor  %%%d"),int(Dirt.Progress*100));
    }
    Box(FVector(Game.DiningSpot(I),265),{22,34,6},Can?FString(Ready?TEXT("C"):TEXT("E")):FString::Printf(TEXT("M%d"),I+1),Verb);
    continue;
   }
   if(D.Step<PhaseD::WaitingOrder||D.Step>=PhaseD::Eating)continue;
   FString Food=Game.Dish(D.Food);
   FString Status=D.Step==PhaseD::WaitingOrder?TEXT("Sipariş al"):D.Step==PhaseD::Ordered?Food:
    D.Step==PhaseD::Cooking?Food+TEXT(" hazırlanıyor"):D.Step==PhaseD::ReadyDish?Food+TEXT(" hazır"):
    D.Carrier==Game.LocalSlot+1?Food+TEXT(" servis et"):TEXT("Servis yolda");
   const FString Num=FString::Printf(TEXT("M%d"),I+1);
   bool Use=Focus==I&&Game.DineCode(P,Game.LocalSlot);
   Box(FVector(Game.DiningSpot(I),270),{26,36,8},Use?TEXT("E"):Num,Use?Num+TEXT(" ")+Status:Status);
   if(Game.MachineJob(D.Food)!=I)continue;
   FString Verb=D.Step==PhaseD::Cooking?FString::Printf(TEXT("%s • %.1f sn"),*Food,D.Time):
    D.Step==PhaseD::ReadyDish?Food+TEXT(" al"):D.Food?TEXT("Tost yap"):TEXT("Çay doldur");
   bool Pick=!Checkout&&Focus==Halic::Shop::MaxTables+D.Food&&Game.DineCode(P,Game.LocalSlot);
   Box(FVector(Game.DiningSpot(Halic::Shop::MaxTables+D.Food),317),{18,36,22},Pick?TEXT("E"):Num,Verb);
  }
  if(Focus>=0||Game.CafeBuyer()>=0)return;
 }
 if(Game.AtCafe(P)&&!Game.LocalSlot){
  Box({-3366,Halic::Bakery,298},{6,60,10},Game.CafeActive()&&Game.InCafeRoom(P)&&Game.OnDuty?TEXT("M"):TEXT("E"),Game.Cafe.Flags?TEXT("Dükkânı yönet"):TEXT("Satılık dükkân"));return;
 }
 if(Game.AtHall(P)){
  Box(Game.Hall+FVector(0,-60,177),{15,24,12},Game.Licensed?TEXT("OK"):TEXT("E"),Game.Licensed?TEXT("Ruhsat geçerli"):Game.Cash<10?TEXT("10 TL gerekiyor"):TEXT("Ruhsat al · 10 TL"));return;
 }
 if(!Game.Licensed&&Game.PermitDesk){
  const FVector Sign=Game.Hall+FVector(0,155,560);
  Box(Sign,{5,25,9},TEXT("→"),FString::Printf(TEXT("Belediye · %.0f m"),(P-FVector2D(Sign)).Size()/100));
 }
 const bool Guest=Room.Joined;
 const bool Near=Game.AtDisplay(PC);
 auto Buyer=[&](FString Verb){
  Box(Game.Buyers[Game.Waiting]->GetActorLocation()+FVector(0,0,103),{19,24,45},TEXT("R"),Verb);
 };
 if(!Game.MyService())return;
 if(Game.Paying()){
  if(Game.CollectAtRegister(P))Mesh(Game.Register,TEXT("E"),TEXT("Ödemeyi al"));
  else if(Game.Pay==Halic::Shop::Payment::Counting&&Game.InTillRange(P)){
   if(Game.CardOrder())Mesh(Game.Terminal,TEXT("E"),TEXT("POS"));
   else Mesh(Game.Register,TEXT("E"),TEXT("Kasayı aç"));
  }else if(!Game.CardOrder()&&(Game.InCashRange(P)||Game.InTillRange(P))){
   if(Game.Pay==Halic::Shop::Payment::Offered)Mesh(Game.Note,TEXT("E"),TEXT("Parayı al"));
   else if(Game.Pay==Halic::Shop::Payment::Returning)Buyer(TEXT("Üstünü ver"));
  }
  return;
 }
 const FVector GlassGrip=FVector(-5844,Halic::Cart,308)+Offset;
 if(Game.Pushing){Box(GlassGrip,{3,44,4},TEXT("G"),TEXT("Bırak"));return;}
 if(Game.Stocking){
  if(Near)Box(GlassGrip+FVector(0,0,26),{2,92+Game.Wing(),30},TEXT("E"),TEXT("Basılı tut · Diz"));
  return;
 }
 if(Game.NearCourier(P)){
  const auto Crate=Game.Runner[11]->GetComponentsBoundingBox(true);
  Box(Crate.GetCenter(),Crate.GetExtent(),TEXT("E"),TEXT("Teslim al"));return;
 }
 if(Game.AtBakery(P)&&!Game.Stock&&Game.State==Halic::Job::Idle){
  Box({-3890,Halic::Bakery+358,290},{24,48,10},TEXT("E"),TEXT("Sipariş ver"));return;
 }
 if(Near&&(Game.Goods.Unlocked&60)&&(Game.AimCooler(PC)||((Game.WantsDrink()||Game.BoxLeft)&&!Game.CoolerOpen))){
  Mesh(Game.Latch,TEXT("E"),Game.CoolerOpen?TEXT("Dolabı kapat"):TEXT("Dolabı aç"));
  if(!Game.CoolerReady())return;
 }
 if(Near&&(Game.WantsDrink()||(!Game.Tip.Active()&&Game.BoxLeft))){
  const int Id=Game.WantsDrink()?Game.Extra():Game.BoxDrink;
  const auto Slot=Game.BottleSlot(Id,Game.Goods.Units[Id]-int(Game.WantsDrink()));
  Box(Slot+FVector(0,0,6),{5,5,7},TEXT("F"),Game.WantsDrink()?TEXT("İçeceği al"):TEXT("Dolaba diz"));
  if(Game.WantsDrink()||Game.AimCooler(PC))return;
 }
 if(!Near&&!Game.ByTools)return;
 if(Game.Tip.Active()&&!Game.Tip.Bagging&&Near){
  Mesh(Game.Station.Bag,TEXT("Sol tık"),TEXT("Keseye koy"));return;
 }
 if(Game.CanHandOver&&Game.Filled()){Buyer(TEXT("Teslim et"));return;}
 if(Game.ByTools&&!Game.Tip.Active()){
  if(!Game.Station.Tongs){
   Mesh(Game.Station.Jaw[0],TEXT("1"),TEXT("Maşa"));
   Mesh(Game.Station.Jaw[1],TEXT(""),TEXT(""));
  }
  if(!Game.Station.Sack)Mesh(Game.Station.Bag,TEXT("2"),TEXT("Kese"));
 }
 if(!Near)return;
 if(Game.OpenGlass&&Game.Lift>=.99&&Game.NeedNext()&&Game.Station.Tongs&&Game.Station.Sack&&Game.Stock>=Game.Requested()&&Game.Stock>Game.Tip.Reserved()){
  auto R=Game.Rings[Game.Stock-1-Game.Tip.Reserved()]->GetComponentsBoundingBox(true);
  Box(R.GetCenter(),R.GetExtent(),TEXT("F"),TEXT("Simit al"));
 }else if(!Game.Tip.Active()&&!Game.ToolTarget){
  if(!Game.OpenGlass){
   bool Clean=Life.Dirt&&Game.Lift<.01;
   Box(GlassGrip+FVector(0,0,33),{1,96+Game.Wing(),33},TEXT("E"),Clean?TEXT("Aç   ·   C  Sil"):TEXT("Camı aç"));
  }else Mesh(Game.Pull,TEXT("E"),TEXT("Camı kapat"));
 }
 if(!Guest&&Game.CanGripCart(PC)){
  Box(GlassGrip-FVector(0,0,53),{4,48,6},TEXT("G"),TEXT("Arabayı tut"));
 }
 };
 Collect();
 for(auto& DrawTag:Tags)DrawTag();
}
