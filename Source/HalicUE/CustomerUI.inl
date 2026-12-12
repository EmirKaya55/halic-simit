void DrawCustomerRequests(AHUD* HUD,UFont* Font,float W,float H){
 auto* PC=HUD->GetOwningPlayerController();
 if(!PC||!PC->GetPawn()||(Halic::Shop::XY(PC->GetPawn())-Halic::SalesCounter).SizeSquared()>FMath::Square(750.))return;

 struct Bubble {
  FBox2D Box;
  FVector2D Anchor;
  FString Message;
  FLinearColor Color;
  float Scale;
 };
 TArray<Bubble,TInlineAllocator<12>> Bubbles;
 const TCHAR* OrderLines[]={TEXT("Bir simit alabilir miyim?"),TEXT("Bir simit lütfen."),TEXT("Bana bir simit verir misiniz?")};
 const FLinearColor Ink(.009f,.025f,.036f,.96f),Cream(1,.95f,.83f),Gold(1,.69f,.28f),Mint(.48f,1,.68f);
 const float Unit=FMath::Clamp(H/800.f,.65f,1.65f);
 const float Padding=8*Unit,Margin=12*Unit;

 for(int Slot=0;Slot<12;Slot++){
  const int i=(Slot+FMath::Max(0,Game.FocusBuyer))%12;
  const bool Selected=i==Game.FocusBuyer;
  const auto& Request=Game.Requests[i];
  if(Request.VisibleUntil<=Game.Clock)continue;
  const AActor* Buyer=Game.Buyers[i];
  if(!IsValid(Buyer)||Buyer->IsHidden())continue;
  FVector2D Anchor;
  if(!PC->ProjectWorldLocationToScreen(Buyer->GetActorLocation()+FVector(0,0,180),Anchor,true)
     ||Anchor.X<0||Anchor.X>W||Anchor.Y<0||Anchor.Y>H*.82f)continue;

  const bool Empty=Game.Tip.AvailableFor(i,Game.Stock)==0&&!Request.Bought;
  FString Message=Request.Bought?TEXT("Teşekkürler!"):Empty?TEXT("1 simit · Stok yok"):OrderLines[i%UE_ARRAY_COUNT(OrderLines)];
  if(Selected)Message=!Game.Tip.Active()?TEXT("1 simit · F hazırla"):
   !Game.Tip.Ready(Game.Clock)?TEXT("Paketleniyor…"):
   Request.PreviousDistance>Halic::ServeRange?TEXT("Simit hazır"):TEXT("R · Teslim et");
  float TextW=0,TextH=0;
  HUD->GetTextSize(Message,TextW,TextH,Font,1.f);
  const float Scale=FMath::Min(20*Unit/FMath::Max(1.f,TextH),(W-2*(Margin+Padding))/FMath::Max(1.f,TextW));
  if(Scale<=0)continue;

  const FVector2D Size(TextW*Scale+2*Padding,TextH*Scale+2*Padding);
  const double X=FMath::Clamp(Anchor.X-Size.X*.5,double(Margin),W-Margin-Size.X);
  const double Y=Anchor.Y-Size.Y-Margin;
  for(int Lane=0;Lane<3;Lane++){
   const FVector2D Top(X,Y-Lane*(Size.Y+Margin));
   if(Top.Y<H*.115f)break;
   const FBox2D Box(Top,Top+Size);
   if(Bubbles.ContainsByPredicate([&Box,Padding](const Bubble& Other){return Other.Box.ExpandBy(Padding).Intersect(Box);}))continue;
   Bubbles.Add({Box,Anchor,MoveTemp(Message),Request.Bought?Mint:(Selected||Empty)?Gold:Cream,Scale});
   break;
  }
 }
 for(const Bubble& Entry:Bubbles){
  const auto& Box=Entry.Box;
  const float PointerX=FMath::Clamp(Entry.Anchor.X,Box.Min.X+Padding,Box.Max.X-Padding);
  HUD->DrawLine(PointerX,Box.Max.Y,Entry.Anchor.X,Entry.Anchor.Y,Ink,3*Unit);
 }
 for(const Bubble& Entry:Bubbles){
  const auto& Box=Entry.Box;
  HUD->DrawRect(Ink,Box.Min.X,Box.Min.Y,Box.GetSize().X,Box.GetSize().Y);
  HUD->DrawText(Entry.Message,Entry.Color,Box.Min.X+Padding,Box.Min.Y+Padding,Font,Entry.Scale);
 }
}
