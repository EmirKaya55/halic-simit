// The customer keeps their place until the change is handed back.
enum class Payment : uint8 { None, Offered, Counting, Returning };
Payment Pay=Payment::None;
int Tender=0,Selected=0,LockedTip=0;
bool TillOpen=false,AtTill=false,ByBuyer=false,TillTest=false;
FString TillError;
UProceduralMeshComponent *Register=nullptr,*Drawer=nullptr,*Note=nullptr;
double Slide=0;
static constexpr int Bills[5]={5,10,20,50,100};
bool Paying()const{return Pay!=Payment::None;}
int Due()const{return Requested()*Book.QuotePrice[0]+AddOnPrice();}
FVector TillPoint()const{return FVector(-5865,Cart+96+Wing(),318)+FVector(CartOffset,0);}
void BuildRegister(){
 auto* Owner=Station.Bag->GetOwner();
 auto* Paint=Station.Bag->GetMaterial(0);
 auto Make=[&](PropMesh& P){
  auto* C=ServingStation::Part<UProceduralMeshComponent>(Owner);
  P.Build(C,Paint);return C;
 };
 PropMesh M,D,B;
 const FColor Wine(140,36,39),Dark(28,42,47),Cream(248,222,174),Gold(222,153,61),Mint(91,233,173);
 // Counter shelf, two brackets and a retro register with a raised display.
 M.Block({2,0,-14},{45,51,3},Wine);
 M.Block({2,0,-12},{46,52,1.4},Gold);
 for(int S:{-1,1}){
  M.Block({14,S*17.,-24},{8,3,19},Wine);
  M.Block({4,S*17.,-18},{22,3,6},Wine);
 }
 M.Block({1,0,-7},{35,43,8},Dark);
 M.Block({1,0,-2},{36,44,2},Cream);
 M.Block({9,0,4},{16,41,11},Wine);
 M.Block({9,0,11},{17,42,3},Cream);
 M.Block({-8,0,0},{17,40,3},Wine);
 for(int I=0;I<3;++I)for(int J=0;J<8;++J)
  M.Block({-13.+5*I,-15.75+4.5*J,2.+I*.6},{4,3.6,2.+I},J==7?Gold:J<2?Dark:Cream);
 M.Block({9,0,17},{4,6,11},Dark);
 M.Block({9,0,24},{6,35,12},Wine);
 M.Block({5.8,0,24},{1,33,10},Gold);
 M.Block({5.1,0,24},{1,32,9},Dark);
 for(int J=0;J<4;++J){
  const double Y=J*6.-8.;
  for(int K:{-1,1}){
   M.Block({4.5,Y+2*K,24},{.4,.55,5.5},Mint);
   M.Block({4.5,Y,24.+3*K},{.4,4,.55},Mint);
  }
 }
 M.Block({4.5,7,21},{.4,.8,.8},Mint);
 D.Block({-4,0,-7},{27,41,2},Dark);
 D.Block({-17,0,-7},{2,42,7},Wine);
 D.Block({-18.5,0,-7},{2,13,1.6},Gold);
 for(int J=0;J<5;++J)D.Block({-7,-16.+J*8,-5},{12,6,2},J%2?Cream:Mint);
 Register=Make(M);Drawer=Make(D);
 B.Block({0,0,0},{.28,16,7.8},{76,153,119});
 B.Block({0,0,0},{.32,15,7},Cream);
 B.Block({0,0,0},{.37,14.4,6.4},{104,185,146});
 B.Block({0,4,0},{.42,1,6.6},Gold);
 B.Block({0,-5,0},{.43,1,5},Dark);
 B.Block({0,-4,0},{.47,.5,5},Cream);
 Note=Make(B);Note->SetVisibility(false);Note->SetCastShadow(false);
 PositionTill(0);
}
void PositionTill(double Dt){
 Slide=FMath::Clamp(Slide+(TillOpen&&!CardOrder()?1.:-1.)*Dt*5.,0.,1.);
 Terminal->SetWorldLocation(PosPoint());Light->SetWorldLocation(PosPoint()+FVector(0,0,3));
 Register->SetWorldLocation(TillPoint());
 Drawer->SetWorldLocation(TillPoint()-FVector(18*Slide,0,0));
}
void SetTill(APlayerController* PC,bool Open){
 if(Open==TillOpen)return;
 TillOpen=Open;TillError.Reset();
 SetPaymentCursor(PC,Open);
}
void SetPaymentCursor(APlayerController* PC,bool Open){
 PC->SetIgnoreLookInput(Open);PC->SetIgnoreMoveInput(Open);
 PC->SetShowMouseCursor(Open);
 if(Open){
  PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  int W,H;PC->GetViewportSize(W,H);PC->SetMouseLocation(W/2,H/2);
 }else PC->SetInputMode(FInputModeGameOnly());
}
uint32 PaymentBits()const{
 return (CardOrder()?(1u<<26):0u)|(Paying()?(uint32(Pay)<<5)|(uint32(Tender)<<7)|(uint32(LockedTip)<<15)|(uint32(Selected)<<18):0u);
}
void RestorePayment(uint32 Bits){
 if(Waiting>=0)Requests[Waiting].Card=(Bits&(1u<<26))!=0;
 Pay=Payment((Bits>>5)&3);
 if(!Paying())return;
 Tender=(Bits>>7)&255;LockedTip=(Bits>>15)&7;Selected=(Bits>>18)&255;
 Station.Packed[Waiting]=true;
 Holding[Waiting]=Clock+8;
 for(int I=0;I<Requested();I++)Rings[Stock-1-I]->SetActorHiddenInGame(true);
}
void OfferPayment(){
 if(!Filled()||Paying())return;
 // Delivery completes the server's task. The first valid payment action claims the sale.
 ServiceOwner=-1;
 Pay=Payment::Offered;
 Tender=Due()==15?20:50;
 const int Roll=FMath::RandRange(1,100);
 if(Roll>90)Tender=200;
 else if(Roll>65)Tender=100;
 else if(Roll>35)Tender=50;
 if(Tender<=Due())Tender=Due()<50?50:100;
 if(CardOrder()){Pay=Payment::Counting;Tender=0;TapTime=0;}
 LockedTip=Bonus();Selected=0;
 Station.Packed[Waiting]=true;Holding[Waiting]=Clock+8;
 Station.ResetTools();Tip={};CanHandOver=false;Until=0;
 Save();
}
void TillButton(APlayerController* PC,int Key){
 if(!TillOpen||Pay!=Payment::Counting)return;
 TillError.Reset();
 if(Key>=0&&Key<5){
  if(Selected+Bills[Key]<=Tender)Selected+=Bills[Key];
  else TillError=TEXT("Seçtiğin tutar alınan parayı aşıyor.");
 }else if(Key==5)Selected=0;
 else if(Key==6){
  if(Selected+Due()!=Tender){
   TillError=TEXT("Para üstü yanlış. Hesabını tekrar kontrol et.");
   return;
  }
  SetTill(PC,false);Pay=Payment::Returning;Save();
 }
}
float TillScale(float W,float H)const{return FMath::Min(W/630.f,H/470.f);}
int TillHit(APlayerController* PC)const{
 int W,H;PC->GetViewportSize(W,H);
 float X,Y;if(W<=0||H<=0||!PC->GetMousePosition(X,Y))return -1;
 const float S=TillScale(W,H);
 X=(X-W*.5f)/S+285;Y=(Y-H*.5f)/S+204;
 if(Y>=185&&Y<266&&X>=25&&X<545){
  int I=int((X-25)/106);
  if(X-25-I*106<96)return I;
 }
 if(Y>=310&&Y<362){
  if(X>=25&&X<210)return 5;
  if(X>=220&&X<545)return 6;
 }
 return -1;
}
// The counter separates the pawn from the customer's root on the far side.
bool InCashRange(FVector2D P)const{
 if(Waiting<0)return false;
 if((P-XY(Buyers[Waiting])).Size()<=225.+Wing())return true;
 FVector2D Local=P-FVector2D(-5800,Cart)-CartOffset;
 Local.Y-=FMath::Clamp(Local.Y,-107.-Wing(),107.+Wing());
 return Local.Size()<=190.;
}
void TakeCash(int Cashier=0){
 if(Pay!=Payment::Offered||CardOrder()||Waiting<0)return;
 ServiceOwner=Cashier;Pay=Payment::Counting;
 Say(FString::Printf(TEXT("%d TL alındı   ·   Sağdaki kasaya geç"),Tender));
 Save();
}
// Resolve payment device access from the pawn, independent of camera pitch and zoom.
bool InTillRange(FVector2D P)const{
 return (P-FVector2D(CardOrder()?PosPoint():TillPoint())).Size()<=235.;
}
bool CollectAtRegister(FVector2D P)const{
 return !CardOrder()&&Pay==Payment::Offered&&InTillRange(P)&&
        (!InCashRange(P)||(P-FVector2D(TillPoint())).Size()<=150.);
}
bool StartCheckout(FVector2D P,int Cashier){
 if(!InTillRange(P)||(ServiceOwner>=0&&ServiceOwner!=Cashier))return false;
 if(CollectAtRegister(P))TakeCash(Cashier);
 else if(Pay==Payment::Counting&&CardOrder())ServiceOwner=Cashier;
 return Pay==Payment::Counting&&ServiceOwner==Cashier;
}
void PaymentInput(APlayerController* PC,bool Use,bool Give){
 if(!MyService())return;
 AtTill=InTillRange(XY(PC->GetPawn()));
 ByBuyer=InCashRange(XY(PC->GetPawn()));
 if(TillOpen){
  if(Use){SetTill(PC,false);return;}
  if(CardOrder()){PosInput(PC);return;}
  const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::BackSpace,EKeys::Enter};
  for(int I=0;I<7;I++)if(PC->WasInputKeyJustPressed(Keys[I])){TillButton(PC,I);return;}
  if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))TillButton(PC,TillHit(PC));
 }else if(Use&&AtTill&&LocalSlot==0&&StartCheckout(XY(PC->GetPawn()),0)){
  SetTill(PC,true);
 }else if(Pay==Payment::Offered&&ByBuyer&&Use){
  TakeCash();
 }else if(Pay==Payment::Counting&&AtTill&&Use&&ServiceOwner==LocalSlot)SetTill(PC,true);
 else if(!CardOrder()&&Pay==Payment::Returning&&(ByBuyer||AtTill)&&Give)Sell(Waiting);
}
int Printed=0;
UProceduralMeshComponent* Numerals=nullptr;
void PrintAmount(int Amount){
 if(Printed==Amount)return;
 Printed=Amount;
 if(!Numerals)Numerals=ServingStation::Part<UProceduralMeshComponent>(Note->GetOwner());
 PropMesh Numbers;
 const FColor Ink(26,64,57);
 const int Mask[]={63,6,91,79,102,109,125,7,127,111};
 const FString Digits=FString::FromInt(Amount);
 for(int I=0;I<Digits.Len();++I){
  double Y=2.32*(I-(Digits.Len()-1)*.5);
  int Code=Mask[Digits[I]-'0'];
  auto Stroke=[&](int Bit,double Offset,double Height,bool Horizontal){
   if(Code&(1<<Bit))Numbers.Block({-.26,Y+Offset,Height},{.06,Horizontal?1.65:.34,Horizontal?.34:1.65},Ink);
  };
  Stroke(0,0,1.8,true);Stroke(1,.85,.9,false);Stroke(2,.85,-.9,false);
  Stroke(3,0,-1.8,true);Stroke(4,-.85,-.9,false);Stroke(5,-.85,.9,false);Stroke(6,0,0,true);
 }
 Numbers.Build(Numerals,Station.Bag->GetMaterial(0));
}
double ArmReach=0;
void ShowMoney(APlayerController* PC,double Dt){
 BankCard->SetVisibility(Paying()&&CardOrder());
 if(Paying()&&CardOrder()){
  Note->SetVisibility(false);
  if(Numerals)Numerals->SetVisibility(false);
  TapCard(Dt);return;
 }
 if(Paying()&&Pay!=Payment::Offered&&!MyService()){
  Holding[Waiting]=Clock+8;
  Note->SetVisibility(false);
  if(Numerals)Numerals->SetVisibility(false);
  Station.Grips[1]->SetVisibility(false);
  return;
 }
 Note->SetVisibility(Paying()&&!TillOpen);
 if(Numerals)Numerals->SetVisibility(Paying()&&!TillOpen);
 if(!Paying()){ArmReach=0;return;}
 PrintAmount(Pay==Payment::Returning?Selected:Tender);
 Holding[Waiting]=Clock+8;
 FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
 if(Pay==Payment::Offered){
  auto* Forearm=Walkers[Waiting].Part[5];
  const FVector Elbow=Forearm->GetActorLocation();
  const FVector Dir=(Eye-Elbow).GetSafeNormal();
  ArmReach=FMath::Min(1.,ArmReach+Dt*3.4);
  const FQuat Reach=FQuat::FindBetweenNormals(-FVector::UpVector,Dir);
  Forearm->SetActorRotation(FQuat::Slerp(Forearm->GetActorQuat(),Reach,FMath::SmoothStep(0.,1.,ArmReach)));
  const FVector Palm=Forearm->GetActorTransform().TransformPosition(FVector(0,0,-100));
  const FRotator Facing=(Palm-Eye).Rotation();
  Note->SetWorldLocationAndRotation(Palm+Facing.RotateVector(FVector(-4,5,2)),Facing);
 }else{
  const FVector Paper=Eye+View.RotateVector(FVector(38,14,-12));
  const FQuat Rotation=View.Quaternion()*FRotator(-16,-12,-8).Quaternion();
  Note->SetWorldLocationAndRotation(Paper,Rotation);
  auto* Grip=Station.Grips[1];
  Grip->SetVisibility(!TillOpen);
  Grip->SetWorldScale3D(FVector(.58));
  Grip->SetWorldLocationAndRotation(Paper+Rotation.RotateVector(FVector(-1,7,-3)),View.Quaternion()*FRotator(22,-32,0).Quaternion());
 }
 Numerals->SetWorldTransform(Note->GetComponentTransform());
}
