// The cafe has its own lock and amount so the cart can trade concurrently.
bool DeskOpen=false;
int DeskSum=0;
FString DeskError;
static constexpr int NoDeskInput=-99;
UProceduralMeshComponent *CafeDrawer=nullptr,*CafePaper=nullptr,*CafePlastic=nullptr,*CafeLed=nullptr;
int CafeBuyer()const{
 for(int I=0;I<TableCount();I++)if(Dining.Seats[I].AtRegister())return I;
 return -1;
}
bool UnpaidCafe()const{
 for(const auto& D:Dining.Seats)if(D.AtRegister()||D.Step==PhaseD::Eating)return true;
 return false;
}
const DiningSeat& CurrentBill()const{return Dining.Seats[FMath::Max(0,CafeBuyer())];}
int DeskToken()const{
 const int I=CafeBuyer();
 if(I<0)return 0;
 const auto& D=Dining.Seats[I];
 return (D.Round<<8)|(I<<5)|int(D.Step);
}
static bool NearCafeDesk(FVector2D P){
 auto Delta=P-FVector2D(CafeBase());
 return Delta.X>=285&&Delta.X<=500&&FMath::Abs(Delta.Y)<=112;
}
bool DeskFocus(FVector2D P,int Player)const{
 if(!NearCafeDesk(P)||CafeBuyer()<0||Tray(Player)>=0)return false;
 const auto& D=CurrentBill();
 if(D.Step==PhaseD::WalkToPay||D.Step==PhaseD::Tapping)return false;
 if(D.Desk())return D.Carrier==Player+1;
 const int Focus=DiningFocus(P);
 return Focus<0||(P-FVector2D(CafeBase())-FVector2D(460,0)).Size()<(P-DiningSpot(Focus)).Size();
}
void FinishBill(DiningSeat& D){
 const int Price=D.Price(),Expense=D.Food?12:3;
 Book.Revenue+=Price;Book.Purchases+=Expense;Firm.Cost+=Expense;
 Cash+=Price-Expense;Cafe.Net+=Price-Expense;
 Book.Customers++;Earn(Price);
 D.Move(PhaseD::ExitCafe,4);
 Say(FString::Printf(TEXT("%s ödendi   •   +%d TL net"),Dish(D.Food),Price-Expense));
}
void DeskAction(FVector2D P,int Player,int Token,int Key){
 if(LocalSlot||AtTitle||Closed||!OnDuty||Player<0||Player>3||!Token||Token!=DeskToken()||!DeskFocus(P,Player))return;
 auto& D=Dining.Seats[CafeBuyer()];
 if(D.Desk()){
  if(Key==-1)D.Release();
  else if(Key==(D.Card()?D.Price():D.PaidNote()-D.Price())){
   if(D.Card())D.Move(PhaseD::Tapping,2);
   else D.Move(PhaseD::Change);
  }else return;
 }else if(D.Step==PhaseD::Change&&Key==-2)FinishBill(D);
 else if(Key==0&&(D.Step==PhaseD::CashDue||D.Step==PhaseD::CardDue)){
  D.Move(D.Card()?PhaseD::CardDesk:PhaseD::CashDesk);
  D.Carrier=Player+1;
 }else return;
 Save();
}
void SetDesk(APlayerController* PC,bool Open){
 if(DeskOpen==Open)return;
 DeskOpen=Open;DeskSum=0;DeskError.Reset();SetPaymentCursor(PC,Open);
}
void SyncDesk(APlayerController* PC){
 bool Active=CafeBuyer()>=0&&CurrentBill().Desk()&&CurrentBill().Carrier==LocalSlot+1;
 SetDesk(PC,Active&&!TillOpen&&!PhoneOpen&&!Closed&&NearCafeDesk(XY(PC->GetPawn())));
}
FString DeskLabel()const{
 return FString::Printf(TEXT("Masa %d   /   %s"),CafeBuyer()+1,Dish(CurrentBill().Food));
}
int DeskButton(int K){
 const auto& D=CurrentBill();
 bool Card=D.Card();
 if(K<0)return NoDeskInput;
 DeskError.Reset();
 if(K==(Card?11:6)){
  if(DeskSum==(Card?D.Price():D.PaidNote()-D.Price()))return DeskSum;
  DeskError=Card?TEXT("Tutar yanlış. Hesabı kontrol et."):TEXT("Para üstü yanlış. Tekrar hesapla.");
 }else if(K==(Card?10:5))DeskSum=Card?DeskSum/10:0;
 else if(Card&&K<10&&DeskSum<100)DeskSum=DeskSum*10+K;
 else if(!Card&&K<5){
  if(DeskSum+Bills[K]<=D.PaidNote())DeskSum+=Bills[K];
  else DeskError=TEXT("Seçim alınan nakdi aşıyor.");
 }
 return NoDeskInput;
}
int DeskInput(APlayerController* PC){
 if(PhoneOpen||TillOpen||Pushing||!DeskFocus(XY(PC->GetPawn()),LocalSlot))return NoDeskInput;
 auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 const auto& D=CurrentBill();
 if(D.Step==PhaseD::Change)return Press(EKeys::R)?-2:NoDeskInput;
 if(Press(EKeys::E))return DeskOpen?-1:0;
 if(!DeskOpen)return NoDeskInput;
 const bool Card=D.Card();
 if(Press(EKeys::LeftMouseButton))return DeskButton(Card?PosHit(PC):TillHit(PC));
 if(Press(EKeys::Enter))return DeskButton(Card?11:6);
 if(Press(EKeys::BackSpace))return DeskButton(Card?10:5);
 const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
 const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
 for(int I=Card?0:1;I<=(Card?9:5);I++)if(Press(Digits[I])||Press(Pad[I]))return DeskButton(Card?I:I-1);
 return NoDeskInput;
}
void BuildCafeDesk(AActor* A){
 // Reuse the cart's register and reader geometry without its mounting brackets.
 auto Copy=[&](UProceduralMeshComponent* Source,FVector Pos,bool Trim=false){
  auto* M=ServingStation::Part<UProceduralMeshComponent>(A);
  auto Section=*Source->GetProcMeshSection(0);
  if(Trim){
   auto& T=Section.ProcIndexBuffer;
   for(int I=T.Num()-3;I>=0;I-=3){
    bool Low=false;
    for(int J=0;J<3;J++)Low|=Section.ProcVertexBuffer[T[I+J]].Position.Z< -14;
    if(Low)T.RemoveAt(I,3);
   }
  }
  M->SetProcMeshSection(0,Section);M->SetMaterial(0,Source->GetMaterial(0));
  M->SetRelativeLocation(Pos);return M;
 };
 Copy(Register,{510,-21,115},true);
 CafeDrawer=Copy(Drawer,{510,-21,115});
 Copy(Terminal,{501,26,114},true);
 CafeLed=Copy(Light,{501,26,117});CafeLed->SetRelativeRotation(FRotator(17,0,0));
 CafePaper=Copy(Note,{});CafePlastic=Copy(BankCard,{});
 for(auto* M:{CafePaper,CafePlastic,CafeLed})M->SetVisibility(false);
}
void PoseCafeDesk(){
 int I=CafeBuyer();
 const auto& D=CurrentBill();
 const bool Here=I>=0&&D.Step!=PhaseD::WalkToPay;
 const bool Reading=Here&&D.Step==PhaseD::Tapping;
 CafeDrawer->SetRelativeLocation({Here&&D.Step==PhaseD::CashDesk?492.:510.,-21,115});
 CafePaper->SetVisibility(Here&&(D.Step==PhaseD::CashDue||D.Step==PhaseD::Change));
 CafePlastic->SetVisibility(Here&&D.Card());
 CafeLed->SetVisibility(Reading&&D.Time<1.15);
 double Tap=Reading?FMath::SmoothStep(0.,.8,2.-D.Time)*FMath::SmoothStep(0.,.5,double(D.Time)):0;
 CafePaper->SetRelativeLocationAndRotation({D.Step==PhaseD::Change?469.:431.,-17,133},FRotator(-30,0,0));
 CafePlastic->SetRelativeLocationAndRotation(FMath::Lerp(FVector(431,-17,133),FVector(504,26,125),Tap),FRotator(-65*Tap,0,0));
}
