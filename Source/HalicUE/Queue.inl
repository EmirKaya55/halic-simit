// The city sequence drives traffic. Each pedestrian samples its own 54-second
// walking loop, so stopping one customer never pauses another vehicle.
struct Walker {
 AActor* Part[11]{};
 double Phase=0;
 bool Visits=false;
};
Walker Walkers[12];
TArray<uint8> Steps;
int Waiting=-1;
static constexpr double Patience=20.;
double Left()const{return Waiting<0?0.:FMath::Max(0.,Requests[Waiting].TipUntil-Clock);}
int Bonus()const{return FMath::Clamp(FMath::CeilToInt(Left()/4.),0,5);}
void SetupWalkers(){
 if(!FFileHelper::LoadFileToArray(Steps,*(FPaths::ProjectContentDir()/TEXT("Halic/Walk.bin")))||Steps.Num()!=3084048){
  Steps.Reset();return;
 }
 for(int I=0;I<12;I++){
  auto& Walker=Walkers[I];
  Walker.Phase=FMath::UnwindDegrees((2.25+4.5*I)*360./54.)*54./360.;
  for(int J=0;J<11;J++){
   Walker.Part[J]=Actors.FindRef(FName(*FString::Printf(TEXT("Yaya_%d_%d"),I,J)));
   if(!Walker.Part[J]){Steps.Reset();return;}
  }
 }
}
#include "Harbour.inl"
#include "Footpaths.inl"
void PlaceWalker(int I,bool Idle){
 auto& Walker=Walkers[I];
 const double Time=Walker.Phase;
 const double Frame=(Time<0?Time+54.:Time)*12;
 int A=FMath::FloorToInt(Frame)%648,B=(A+1)%648;
 const double Alpha=Frame-FMath::FloorToDouble(Frame);
 auto Sample=[&](int F,int J){
  const float* V=reinterpret_cast<const float*>(Steps.GetData())+((I*649+F)*11+J)*9;
  return FTransform(FRotator(V[4],V[5],V[3]),FVector(V[0],V[1],V[2]),FVector(V[6],V[7],V[8]));
 };
 // Passers-by use a separate lane, away from the serving point.
 const bool Customer=Walker.Visits||I==Waiting;
 FVector2D Forward(0,0);
 const FVector2D Foot=FootPosition(I,Time,Customer,Forward);
 FTransform Ref;Ref.Blend(Sample(A,0),Sample(B,0),Alpha);
 const double Stand=!Customer?0.:Idle?1.:1.-FMath::SmoothStep(0.,.28,FMath::Abs(Time));
 const FVector AnchorBase=Ref.GetLocation();
 const auto Facing=FVector(Forward,0).Rotation();
 const FQuat TurnToPath=FQuat::Slerp((Facing-Ref.Rotator()).Quaternion(),FQuat::Identity,Stand);
 for(int J=0;J<11;J++){
  FTransform Move;
  Move.Blend(Sample(A,J),Sample(B,J),Alpha);
  if(Stand>0.){
   FTransform Still=Sample(648,J);
   if(Time<-.3){
    const FRotator Turn(0,90,0);
    const FVector OriginPoint=Sample(A,0).GetLocation();
    const FVector Anchor(OriginPoint.X,OriginPoint.Y,180);
    Still.SetLocation(Anchor+Turn.RotateVector(Still.GetLocation()-FVector(SalesCounter,180)));
    Still.SetRotation(Turn.Quaternion()*Still.GetRotation());
   }
   FTransform Mixed;Mixed.Blend(Move,Still,Stand);Move=Mixed;
  }
  if(Stand>0&&(J==0||J==4||J==5||J>=9)){
   // Small shifts of weight about the waist, with both feet planted.
   const double Beat=Clock*2.15+I*1.7;
   const FVector Anchor=Time<-.3?Sample(A,0).GetLocation():Sample(648,0).GetLocation();
   const FQuat Lean=FRotator(.55*Stand*FMath::Sin(Beat*.65),1.7*Stand*FMath::Sin(Beat*.45),0).Quaternion();
   Move.SetLocation(Anchor+Lean.RotateVector(Move.GetLocation()-Anchor)+FVector(0,0,.45*Stand*FMath::Sin(Beat)));
   Move.SetRotation(Lean*Move.GetRotation());
  }
  const FVector Origin=FMath::Lerp(AnchorBase,Sample(648,0).GetLocation(),Time<-.3?0.:Stand);
  Move.SetLocation(FVector(Foot,Origin.Z)+TurnToPath.RotateVector(Move.GetLocation()-Origin));
  Move.SetRotation(TurnToPath*Move.GetRotation());
  Walker.Part[J]->SetActorTransform(Move,false,nullptr,ETeleportType::TeleportPhysics);
 }
}
int Requested()const{return Waiting>=0?Requests[Waiting].Quantity:0;}
int ChooseQuantity()const{
 const int Roll=FMath::RandRange(1,100);
 return FMath::Min(Stock,Roll<=45?1:Roll<=80?2:3);
}
void Depart(int I,bool Served){
 if(!Served&&Left()<=0&&Elapsed<Duration)Feedback(1);
 if(!Served&&Tip.Active())ShowInventory();
 auto& R=Requests[I];
 R.Bought=Served;R.VisibleUntil=Clock+1.15;
 R.TipUntil=0;
 Walkers[I].Phase=.001;Walkers[I].Visits=true;
 CustomerGone(Served);
 ServiceOwner=-1;Goods.Extra=0;Waiting=-1;FocusBuyer=-1;Tip={};CanHandOver=false;
}
void QueueStep(double Dt){
 if(Steps.IsEmpty())return;
 if(City.IsValid())HarbourStep(City->GetCurrentTime().AsSeconds());
 if(Waiting>=0&&!Paying()&&(Left()<=0||!Stock||Pushing||Stocking)){
  if(Tip.Active())Say(TEXT("Süre doldu · Simit stokta kaldı"));
  Depart(Waiting,false);
 }
 const bool Open=News!=Street::Missed&&Trading()&&Stock>0&&!Stocking&&!Pushing&&Waiting<0;
 bool Approaching=false;
 for(const auto& W:Walkers)if(W.Visits&&W.Phase<=0)Approaching=true;
 double Next[12];
 for(int I=0;I<12;I++){
  double T=Walkers[I].Phase;
  double End=T+Dt;
  if(T<=0){
   const double Lead=Rush()?3.:8.;
   if(Open&&!Approaching&&T<=-Lead&&End>-Lead&&Clock+Lead-.3>=NextBuyer){
    Walkers[I].Visits=true;Approaching=true;
   }
   if(I==Waiting)End=0;
   else if(Open&&End>=0&&Waiting<0&&Clock>=NextBuyer&&(Walkers[I].Visits||NoSave||Test)){
    End=0;Waiting=I;VIP=News==Street::Star;Near[I]=false;
    auto& R=Requests[I];R={};
    R.Quantity=NoSave?1:ChooseQuantity();
    R.Card=NoSave?CardTest:FMath::RandBool();ChooseExtra();
    R.TipUntil=Clock+Patience;R.VisibleUntil=R.TipUntil;
   }
  }
  if(End>=8)Walkers[I].Visits=false;
  Next[I]=End>=27.?End-54.:End;
 }
 for(int I=0;I<12;I++){
  const bool Idle=Next[I]==Walkers[I].Phase;
  Walkers[I].Phase=Next[I];
  PlaceWalker(I,Idle);
  if(Next[I]<-10)Near[I]=false;
 }
}
