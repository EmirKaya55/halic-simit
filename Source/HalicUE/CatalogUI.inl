void DrawCatalog(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 const float S=FMath::Min(W/530.f,H/658.f);
 const float X=W*.5f-243*S,Y=H*.5f-310*S;
 Game.ScreenOrigin={X,Y};Game.ScreenSize={486*S,620*S};
 float MX,MY;
 const int Hover=HUD->GetOwningPlayerController()->GetMousePosition(MX,MY)?Game.PhoneHit({MX,MY}):0;
 const bool Order=Game.Page==Halic::Shop::App::Order;
 auto Box=[&](float L,float T,float A,float B,FLinearColor C){HUD->DrawRect(C,X+L*S,Y+T*S,A*S,B*S);};
 auto Text=[&](FString Str,float L,float T,float Size,float Width,FLinearColor C,float Align=0){
  FTextItem Item(Str,Size*S,true,C);auto B=Item.Fit(Canvas,Width*S);
  Canvas->DrawItem(Item,X+L*S-Align*B.X,Y+T*S-B.Y*.5);
 };
 HUD->DrawRect(FLinearColor(.002,.007,.009,.65),0,0,W,H);
 Box(0,0,486,620,Ink);Box(0,0,486,4,Gold);
 Text(Order?TEXT("Sipariş"):TEXT("Geliştirme"),23,34,24,222,Cream);
 Text(FString::Printf(TEXT("%d TL   /   %d puan"),Game.Cash,Game.Goods.Points),463,34,17,218,Gold,1);
 Text(TEXT("Sonraki seviye puanı"),24,73,15,250,Muted);
 Text(FString::Printf(TEXT("%d / 500 TL"),Game.Goods.Progress),462,73,15,179,Mint,1);
 Box(24,94,438,7,Border);Box(24,94,438*Game.Goods.Progress/500.f,7,Mint);
 for(int I=0;I<=5;++I){
  const auto& Product=Game.Item(I);
  const float T=124+55.8f*I;
  const bool Picked=I==Game.SelectedRow;
  Box(20,T,446,51,Picked?FLinearColor(.025,.197,.17):Hover==10+I?Border:FLinearColor(.022,.059,.072));
  Box(20,T,5,51,Picked?Gold:FLinearColor::FromSRGBColor(Product.Color));
  Text(I?Product.Name:Order?TEXT("Simit"):TEXT("Vitrin"),37,T+17,16,175,Cream);
  FString Sub,Right;
  if(!I){
   Sub=FString::Printf(TEXT("%d / %d simit"),Game.Stock,Game.Capacity());
   Right=Order?Game.Offer():Game.CartLevel==2?FString(TEXT("Tam kapasite")):FString::Printf(TEXT("%d cm · %d simit · %d TL"),240+48*Game.CartLevel,Game.CapacityAt(Game.CartLevel+1),Game.UpgradePrice());
  }else{
   Sub=FString::Printf(TEXT("Stok %d   ·   Satış %d TL"),Game.Goods.Units[I],Game.Book.Price[I]);
   Right=!Game.Has(I)?FString(Order?TEXT("Kilitli"):TEXT("1 puan")):!Order?FString(TEXT("Açık")):Game.Goods.Delivery==I?FString(TEXT("Kuryede")):FString::Printf(TEXT("%d adet   /   %d TL"),Game.PackSize,Game.PackSize*Product.Buy);
  }
  Text(Sub,37,T+36,13,205,Muted);Text(Right,450,T+25,15,207,Picked?Gold:Mint,1);
 }
 const int Row=Game.SelectedRow;
 FString Caption=Order?TEXT("Sipariş ver"):Row?TEXT("Ürünü aç"):TEXT("Vitrini genişlet");
 if(Row&&Order&&!Game.Has(Row))Caption=TEXT("Geliştirmede aç");
 if(Row&&!Order&&Game.Has(Row))Caption=TEXT("Sipariş ekranına git");
 Box(20,484,446,56,Hover==5?Cream:Gold);
 Text(Caption,243,512,18,412,Ink,.5);
 Text(Game.Clock<Game.Until?Game.Notice:Order?TEXT("Ürünü seç ve sipariş ver"):TEXT("Her 500 TL satış için 1 puan"),243,467,14,436,Cream,.5);
 Box(0,558,241,62,Hover==4?Border:FLinearColor(.02,.10,.10));
 Box(245,558,241,62,Hover==3?Border:FLinearColor(.02,.10,.10));
 Text(TEXT("‹  Geri"),120,588,16,194,Cream,.5);Text(TEXT("P   Kapat"),365,588,16,194,Cream,.5);
}
