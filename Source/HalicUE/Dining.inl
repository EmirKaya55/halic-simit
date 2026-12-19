// Table service runs on the host. A ticket owns its plate until delivery.
static FVector CafeBase(){return {-3850,Bakery,180};}
bool InCafeRoom(FVector2D P)const{
 P-=FVector2D(CafeBase());
 return P.X>(TableCount()>2?TableX(TableCount()-1)-191:12)&&P.X<610&&FMath::Abs(P.Y)<480;
}
static FVector2D DiningSpot(int N){
 return FVector2D(CafeBase())+FVector2D(N<MaxTables?TableX(N)-22:495.,(N%2?1.:-1.)*(N<MaxTables?300.:170.));
}
static const TCHAR* Dish(int Food){return Food?TEXT("Tost"):TEXT("Çay");}
static float CookTime(int Food){return Food?5.f:2.f;}
int Tray(int Player)const{
 for(int I=0;I<TableCount();I++)if(Dining.Seats[I].Step==PhaseD::Carry&&Dining.Seats[I].Carrier==Player+1)return I;
 return -1;
}
bool CafeActive()const{return (Cafe.Flags&7)==7&&(Cafe.Flags&48);}
void StepDining(double Dt){
 if(!CafeActive()||Closed||AtTitle||!OnDuty)return;
 for(int I=0;I<TableCount();I++){
  auto& D=Dining.Seats[I];
  if(D.Carrier==1){
   auto P=XY(World->GetFirstPlayerController()->GetPawn());
   if(!InCafeRoom(P)||(D.Desk()&&!NearCafeDesk(P)))D.Release();
  }
  D.Time=FMath::Max(0.f,D.Time-float(Dt));
  if(D.Time>0)continue;
  switch(D.Step){
   case PhaseD::Empty:
    if(Surfaces[I].State==SurfaceState::Clean&&Trading()&&Elapsed>=1.+5*I){
     D.Food=(Cafe.Flags&48)==48?(D.Round+I)%2:!!(Cafe.Flags&32);
     D.Round++;D.Move(PhaseD::Enter,5);
    }
    break;
   case PhaseD::Enter:D.Move(PhaseD::WaitingOrder);break;
   case PhaseD::Cooking:D.Move(PhaseD::ReadyDish);break;
   case PhaseD::Eating:
    if(CafeBuyer()<0){
     Surfaces[I].State=D.Food?SurfaceState::Plate:SurfaceState::Glass;
     D.Move(PhaseD::WalkToPay,4);
    }
    break;
   case PhaseD::WalkToPay:D.Move((Day+I+D.Round)%2?PhaseD::CardDue:PhaseD::CashDue);break;
   case PhaseD::Tapping:FinishBill(D);Save();break;
   case PhaseD::ExitCafe:
   case PhaseD::Leave:D.Move(PhaseD::Empty,(Cafe.Flags&8)?10:19);break;
   default:break;
  }
 }
}
int MachineJob(int Food)const{
 int Queued=-1;
 for(int I=0;I<TableCount();I++){
  const auto& D=Dining.Seats[I];
  if(D.Food!=Food)continue;
  if(D.Step==PhaseD::Cooking||D.Step==PhaseD::ReadyDish)return I;
  if(D.Step==PhaseD::Ordered&&Queued<0)Queued=I;
 }
 return Queued;
}
int DiningFocus(FVector2D P)const{
 if(!InCafeRoom(P)||!CafeActive()||Closed)return -1;
 int Best=-1;double Distance=175;
 for(int N=0;N<MaxTables+2;N++){
  if(N>=TableCount()&&N<MaxTables)continue;
  if(N>=MaxTables&&(!OnDuty||MachineJob(N-MaxTables)<0))continue;
  if(N<MaxTables&&Surfaces[N].State==SurfaceState::Clean&&(Dining.Seats[N].Step<PhaseD::WaitingOrder||Dining.Seats[N].Step>=PhaseD::Eating))continue;
  double R=(P-DiningSpot(N)).Size();
  if(R<Distance){Best=N;Distance=R;}
 }
 return Best;
}
int DineCode(FVector2D P,int Player)const{
 const int N=DiningFocus(P);
 if(N<0)return 0;
 if(N<MaxTables&&Surfaces[N].State!=SurfaceState::Clean){
  if(!CanClear(N,P,Player)||Surfaces[N].State==SurfaceState::Crumbs)return 0;
  return 0x10000|(int(Dining.Seats[N].Round)<<8)|(N<<5)|int(Surfaces[N].State);
 }
 const int I=N<MaxTables?N:MachineJob(N-MaxTables);
 const auto& D=Dining.Seats[I];
 if(N<MaxTables){
  if(D.Step!=PhaseD::WaitingOrder&&D.Carrier!=Player+1)return 0;
 }else if(D.Step==PhaseD::Cooking||Tray(Player)>=0)return 0;
 return (int(D.Round)<<8)|(I<<5)|int(D.Step);
}
void DineAction(FVector2D P,int Player,int Code){
 if(!Code||Player<0||Player>3||AtTitle||Closed||LocalSlot||Code!=DineCode(P,Player))return;
 int I=(Code>>5)&7;
 if(Code&0x10000){
  Surfaces[I].State=SurfaceState::Crumbs;
  Save();return;
 }
 auto& D=Dining.Seats[I];
 switch(D.Step){
  case PhaseD::WaitingOrder:D.Move(PhaseD::Ordered);break;
  case PhaseD::Ordered:D.Move(PhaseD::Cooking,CookTime(D.Food));break;
  case PhaseD::ReadyDish:D.Move(PhaseD::Carry);D.Carrier=Player+1;break;
  case PhaseD::Carry:D.Move(PhaseD::Eating,9);break;
  default:return;
 }
 Save();
}
struct DinerModel{
 UProceduralMeshComponent *Body=nullptr,*Thigh[2]{},*Leg[2]{},*ArmPart[2]{},*Fore[2]{},*Meal[2]{},*Saucer[2]{};
} Diners[MaxTables];
UProceduralMeshComponent *PressTop=nullptr,*TeaStream=nullptr;
void BuildDining(AActor* A){
 PressTop=TeaStream=nullptr;
 if(!CafeActive())return;
 const FColor Dark(37,41,55),White(250,238,211),Gold(246,184,78),Steel(181,191,196);
 auto Make=[&](const PropMesh& Shape){
  auto* M=ServingStation::Part<UProceduralMeshComponent>(A);
  Shape.Build(M,Station.Bag->GetMaterial(0));M->SetVisibility(false);return M;
 };
 for(int I=0;I<TableCount();I++){
  auto& V=Diners[I];
  BuildSurface(A,I);
  const FColor Shirt=I%2?FColor(182,65,49):FColor(38,105,150),Skin=I%2?FColor(202,141,96):FColor(239,182,136);
  const FColor Hair=I%2?FColor(66,40,34):FColor(96,69,45);
  Portrait M;
  M.Person(12+I%2);
  for(int K=0;K<2;K++){
   double S=K?1.:-1.;
   PropMesh Top,Bottom,Sleeve;
   Top.Block({0,0,-20},{15,15,41},Dark);
   Bottom.Block({0,0,-19},{14,14,40},Dark);
   Bottom.Block({5,0,-39},{24,15,9},Hair);
   Sleeve.Block({0,0,-12},{14,12,26},Shirt);
   PropMesh Forearm;
   Forearm.Block({0,0,-9},{12,11,20},Shirt);
   Forearm.Block({0,0,-20},{11,10,4},White);
   Forearm.Block({0,0,-25},{10,9,9},Skin);
   Forearm.Block({2,-S*5,-24},{5,4,8},Skin);
   V.Fore[K]=Make(Forearm);
   V.Thigh[K]=Make(Top);V.Leg[K]=Make(Bottom);V.ArmPart[K]=Make(Sleeve);
  }
  V.Body=Make(M);
  for(int J=0;J<2;J++){
   PropMesh Plate;
   Plate.Block({0,0,1},{J?24.:14.,J?26.:14.,2},White);
   V.Saucer[J]=Make(Plate);Plate=PropMesh{};
   if(J){
    Plate.Block({0,0,4},{17,19,4},Gold);
    Plate.Block({0,0,5},{18,20,1.5},FColor(245,215,109));
    Plate.Block({0,0,7},{17,19,3},FColor(215,138,58));
    for(int L=-2;L<=2;L++)Plate.Block({3.*L,0,8.6},{1,18,.4},Hair);
   }else{
    Plate.Block({0,0,4},{8,8,4},FColor(149,49,20));
    Plate.Block({0,0,8},{6,6,5},FColor(123,36,19));
    Plate.Block({0,0,12},{8,8,4},FColor(165,50,16));
    Plate.Block({0,0,14},{9,9,1},White);
    Plate.Block({0,0,14.6},{8,8,.3},FColor(107,30,14));
    Plate.Block({-3,0,11},{1,1,9},Steel,10);
   }
   V.Meal[J]=Make(Plate);
  }
 }
 PropMesh Lid,Stream;
 Lid.Block({-28,0,1},{57,85,7},Steel);
 Lid.Block({-57,0,6},{6,92,7},Dark);
 for(int Y=-39;Y<=39;Y+=6)Lid.Block({-28,double(Y),-3},{54,3,3},Dark);
 Stream.Block({0,0,-8},{1.6,1.6,16},FColor(157,50,16));
 PressTop=Make(Lid);TeaStream=Make(Stream);
}
void DrawDining(APlayerController* PC){
 if(Cafe.Flags)PoseCafeDesk();
 if(!CafeActive()||!PressTop)return;
 const FVector Origin=CafeBase();
 FVector Eye;FRotator Look;PC->GetPlayerViewPoint(Eye,Look);
 auto Pose=[&](UProceduralMeshComponent* Part,FVector P,FRotator R){
  Part->SetVisibility(true);Part->SetWorldLocationAndRotation(Origin+P,R);
 };
 double Shut=0;
 TeaStream->SetVisibility(false);
 for(int I=0;I<TableCount();I++){
  const auto& D=Dining.Seats[I];auto& V=Diners[I];
  const double S=I%2?1.:-1.;
  const double Shift=TableX(I)-224;
  DrawSurface(I);
  const bool Visible=D.Step!=PhaseD::Empty&&!Closed;
  V.Body->SetVisibility(Visible);
  for(int J=0;J<2;J++){
   V.Leg[J]->SetVisibility(Visible);V.Thigh[J]->SetVisibility(Visible);
   V.ArmPart[J]->SetVisibility(Visible);V.Fore[J]->SetVisibility(Visible);V.Meal[J]->SetVisibility(false);V.Saucer[J]->SetVisibility(false);
  }
  if(!Visible)continue;
  const bool Leaving=D.Step==PhaseD::Leave;
  double T=Leaving?D.Time:D.Step==PhaseD::Enter?5-D.Time:5;
  double Sit=FMath::SmoothStep(4.4,5.,T);
  double Yaw=S*90*(FMath::SmoothStep(2.,2.5,T)-FMath::SmoothStep(4.1,4.55,T));
  if(Leaving)Yaw+=180*(1-FMath::SmoothStep(3.9,4.55,T));
  double Swing=FMath::Sin(9*T)*(1-Sit);

  FVector Hip(FMath::Lerp(I<2?-216.:-740.,132.+Shift,FMath::Min(1.,T/2.25)),S*FMath::Clamp((T-2.25)*140,0.,300.),85-30*Sit+2*Swing*Swing);
  const bool Counter=D.AtRegister()||D.Step==PhaseD::ExitCafe;
  if(Counter){
   double Travel=D.Step==PhaseD::WalkToPay?4.-D.Time:4.;
   Sit=1-FMath::SmoothStep(0.,.55,Travel);
   double Across=FMath::Clamp((Travel-2.1)/1.9,0.,1.);
   // Keep walkers on the centre line through the doorway, then turn to the till.
   Hip={132+Shift+(282-Shift)*Across,S*(300-300*FMath::Clamp((Travel-.55)/1.55,0.,1.))-65*FMath::SmoothStep(0.,414.,132+Shift+(282-Shift)*Across),85-30*Sit};
   Yaw=46*FMath::SmoothStep(3.4,4.,Travel)-90*S*(FMath::SmoothStep(.2,.65,Travel)-FMath::SmoothStep(1.9,2.35,Travel));
   Swing=FMath::Sin(Travel*9)*(1-Sit)*FMath::Clamp(4.-Travel,0.,1.);
   if(D.Step==PhaseD::ExitCafe){
    Hip={414-(I<2?630.:1154.)*(1.-D.Time/4.),-65*FMath::SmoothStep(I<2?2.:2.65,4.,double(D.Time)),85};Yaw=180;Swing=FMath::Sin(D.Time*9);
   }
  }
  FRotator Rot(0,Yaw,0);
  FRotator Torso=Rot;
  Torso.Pitch=-Sit*(3+1.4*FMath::Sin(Clock*1.9+I))+1.6*Swing;
  Torso.Yaw+=Sit*3*FMath::Sin(Clock*1.25+I);
  Pose(V.Body,Hip,Torso);
  const double Bite=D.Step==PhaseD::Eating?FMath::Square(FMath::Sin(D.Time*UE_DOUBLE_PI/6.)):0;
  for(int K=0;K<2;K++){
   double Side=K?1.:-1.;
   FVector H=Hip+Rot.RotateVector({0,Side*10,0});
   FRotator Upper(90*Sit+24*Side*Swing,Yaw,0);
   Pose(V.Thigh[K],H,Upper);
   Pose(V.Leg[K],H+Upper.RotateVector({0,0,-40}),FRotator(-12*Side*Swing-10*Sit,Yaw,0));
   double Eat=K?Bite:0;
   const double Offer=D.AtRegister()&&D.Step!=PhaseD::WalkToPay&&K==1?1.:0.;
   const FVector Shoulder=Hip+Torso.RotateVector({0,Side*24,42});
   const FRotator SleeveRot(35*Sit-22*Side*Swing+28*Eat+62*Offer,Yaw,0);
   const FVector Elbow=Shoulder+SleeveRot.RotateVector({0,0,-24});
   Pose(V.ArmPart[K],Shoulder,SleeveRot);
   Pose(V.Fore[K],Elbow,FRotator(14+91*Sit+61*Eat-18*Side*Swing+112*Offer,Yaw-22*Side*Sit,0));
  }
  auto* Meal=V.Meal[D.Food];
  Meal->SetWorldScale3D(FVector::OneVector);
  auto* Saucer=V.Saucer[D.Food];
  if(D.Step==PhaseD::Cooking||D.Step==PhaseD::ReadyDish){
   double Done=1.-D.Time/CookTime(D.Food);
   if(D.Food){
    Pose(Meal,{524,170,120},FRotator::ZeroRotator);
    Shut=FMath::Min(1.,FMath::Min(Done,1-Done)*9);
   }else{
    Pose(Meal,{503,-191,112},FRotator::ZeroRotator);
    Meal->SetWorldScale3D({1,1,.28+.72*Done});
    if(D.Time>0)Pose(TeaStream,{503,-191,131},FRotator::ZeroRotator);
   }
  }else if(D.Step==PhaseD::Carry&&D.Carrier==LocalSlot+1&&!PhoneOpen&&!TillOpen){
   Pose(Meal,Eye-Origin+Look.RotateVector({53,18,-21}),FRotator(0,Look.Yaw,0));
  }else if(D.Step==PhaseD::Eating){
   FVector DishAt=FMath::Lerp(FVector(185+Shift,S*300+20,80),FVector(162+Shift,S*300+9,110),Bite);
   Pose(Saucer,{185+Shift,S*300+20,80},FRotator::ZeroRotator);
   Pose(Meal,DishAt,FRotator(D.Food?8*Bite:25*Bite,0,0));
  }
  if(D.Step!=PhaseD::Eating&&Meal->IsVisible()){
   Saucer->SetVisibility(true);
   Saucer->SetWorldLocationAndRotation(Meal->GetComponentLocation(),Meal->GetComponentRotation());
  }
 }
 if(Cafe.Flags&32)Pose(PressTop,{561,170,134},FRotator(-80*(1-Shut),0,0));
}
