void DrawPos(AHUD* HUD,UCanvas* Canvas,float W,float H){
 using namespace HalicUI;
 const bool CafeMode=Game.DeskOpen;
 const int Sum=CafeMode?Game.DeskSum:Game.Selected;
 const FString& Error=CafeMode?Game.DeskError:Game.TillError;
 const float S=Game.PosScale(W,H),X=W*.5f-210*S,Y=H*.5f-280*S;
 auto Box=[&](float L,float T,float A,float B,FLinearColor Color){HUD->DrawRect(Color,X+L*S,Y+T*S,A*S,B*S);};
 auto Text=[&](FString Str,float L,float T,float Size,float Width,FLinearColor Color,float Align=.5f){
  FTextItem Item(Str,Size*S,true,Color);
  auto B=Item.Fit(Canvas,Width*S);
  Canvas->DrawItem(Item,X+L*S-Align*B.X,Y+T*S-B.Y*.5);
 };
 HUD->DrawRect(FLinearColor(.003,.007,.01,.6),0,0,W,H);
 Box(0,0,420,560,Ink);Box(0,0,420,5,Mint);
 Text(TEXT("Haliç   /   POS"),30,36,22,188,Cream,0);
 Text(TEXT("Kartlı ödeme"),390,36,15,150,Mint,1);
 Box(30,65,360,102,FLinearColor(.021,.134,.127));
 Text((CafeMode?Game.DeskLabel():Game.Basket()),49,90,15,150,Muted,0);
 Text(FString::Printf(TEXT("Satış   %d TL"),(CafeMode?Game.CurrentBill().Price():Game.Due())),371,90,15,150,Cream,1);
 Text(TEXT("Girilen tutar"),49,133,16,137,Cream,0);
 Text(FString::Printf(TEXT("%d TL"),Sum),371,130,30,175,Mint,1);
 Text(Error.IsEmpty()?TEXT("Tutarı girip onayla"):Error,210,186,15,365,Error.IsEmpty()?Muted:Gold);
 const int Hover=Game.PosHit(HUD->GetOwningPlayerController());
 for(int I=0;I<12;I++){
  int Key=I<9?I+1:I==9?10:I==10?0:11;
  float L=30+123*(I%3),T=206+70*(I/3);
  Box(L,T,114,61,Key==Hover?Cream:Key==11?Mint:Key==10?Gold:Border);
  Text(Key==10?FString(TEXT("Sil")):Key==11?FString(TEXT("Onayla")):FString::FromInt(Key),L+57,T+30,Key>9?18:24,105,Key==Hover||Key>9?Ink:Cream);
 }
 Text(TEXT("Enter   Onayla     /     Backspace   Sil"),210,507,15,370,Cream);
 Text(TEXT("E   Cihazı kapat     /     Esc   Duraklat"),210,536,14,370,Muted);
}
