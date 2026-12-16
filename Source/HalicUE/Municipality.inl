// Municipal service building. The permit belongs to the business.
bool Licensed=false,Ticket=false;
int Fines=0;
static constexpr int Fine=50;
FVector Hall=FVector::ZeroVector;
UProceduralMeshComponent* PermitDesk=nullptr;
static constexpr int PermitPrice=10;
UProceduralMeshComponent* Doors[2]{};
UBoxComponent* DoorBounds[2]{};
double DoorTravel=0;
bool InEntrance(FVector P)const{
 const auto Delta=P-Hall;
 return FMath::Abs(Delta.X+139)<191&&FMath::Abs(Delta.Y)<149;
}
void SlideHall(bool Open,double Dt){
 if(!Doors[0])return;
 DoorTravel=FMath::Clamp(DoorTravel+(Open?1.:-1.)*Dt*3.8,0.,1.);
 for(int J=0;J<2;J++){
  FVector P(-139,(J?1.:-1.)*(39+79*FMath::SmoothStep(0.,1.,DoorTravel)),0);
  Doors[J]->SetRelativeLocation(P);
  DoorBounds[J]->SetRelativeLocation(P+FVector(0,0,104));
 }
}
bool AtHall(FVector2D P)const{
 FVector2D D=P-FVector2D(Hall);
 return PermitDesk&&D.X<=32&&D.X>=-94&&FMath::Abs(D.Y)<114;
}
void IssuePermit(FVector2D P){
 if(!AtHall(P)||Closed||AtTitle||Pushing||Licensed)return;
 if(Cash<PermitPrice){Say(TEXT("Ruhsat için 10 TL gerekiyor"));return;}
 Cash-=PermitPrice;Firm.Investment+=PermitPrice;
 Licensed=true;Say(TEXT("Ruhsat alındı · 10 TL ödendi"));Save();
}
void WriteTicket(){
 if(Ticket||Licensed||!Checking())return;
 Ticket=true;Fines+=Fine;
 const int PaidNow=FMath::Min(Cash,Fine);
 Cash-=PaidNow;
 Firm.Debt=int32(FMath::Min<int64>(2147483647,int64(Firm.Debt)+Fine-PaidNow));
 News=Street::Missed;NewsLeft=13;Save();
}
void LoadPermit(uint32 Bits){
 Licensed=(Bits&(1u<<12))!=0;Ticket=(Bits&(1u<<13))!=0;
 Fines=int((Bits>>14)&255)*Fine;
}
void BuildHall(){
 // Search deterministic paved sites with a clear approach on the plaza side.
 FCollisionQueryParams Q(SCENE_QUERY_STAT(CivicSite),false,World->GetFirstPlayerController()->GetPawn());
 auto Clear=[&](FVector P){
  if(World->OverlapBlockingTestByChannel(P+FVector(-60,0,265),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(214,255,249)),Q))return false;
  for(int X:{-265,-120,115})for(int Y:{-210,0,210}){
   FHitResult H;
   const FVector A=P+FVector(X,Y,0);
   if(!World->LineTraceSingleByChannel(H,A+FVector(0,0,70),A-FVector(0,0,20),ECC_Pawn,Q)||!PavingHeight(H.ImpactPoint.Z))return false;
  }
  return true;
 };
 const FVector Reserved[]={{-5800,Cart,0},{-6210,-2750,0},{-4970,-3550,0},{-5450,-4630,0},{-5300,-4010,0},{-3960,Bakery,0}};
 double Best=1.e9;
 for(int X=-7100;X<=-3750;X+=90)for(int Y=-5700;Y<=600;Y+=90){
  const FVector P(X,Y,WalkZ);
  const double Score=FVector::Dist2D(P,FVector(-5550,-2800,0));
  if(Score>=Best)continue;
  bool Busy=false;
  for(auto R:Reserved)if(FMath::Abs(X-R.X)<382&&FMath::Abs(Y-R.Y)<510)Busy=true;
  if(X>-6100&&Y< -4450&&Y> -5130)Busy=true;
  if(!Busy&&Clear(P)){Best=Score;Hall=P;}
 }
 if(!Hall.Z)return;
 auto* Building=World->SpawnActor<AActor>();
 auto* Root=NewObject<USceneComponent>(Building);
 Building->SetRootComponent(Root);Root->RegisterComponent();
 Building->SetActorLocation(Hall);
 PropMesh M,Desk;
 const FColor Stone(235,218,181),Trim(255,243,215),Blue(28,70,94),Glass(66,122,146),Roof(141,63,44),Brass(242,187,81);
 auto B=[&](double X,double Y,double Z,double W,double D,double H,FColor C){M.Block({X,Y,Z},{W,D,H},C);};
 B(0,0,370,250,466,276,Stone);
 B(120,0,116,10,466,232,Stone);
 for(int S:{-1,1}){
  B(0,226*S,116,250,14,232,Stone);
  B(-119,156*S,116,12,154,232,Stone);
  B(-125,156*S,18,16,154,36,Blue);
 }
 for(int Z:{239,488,510})B(0,0,Z,275,490,12,Trim);
 for(int S:{-1,1}){
  for(int I=0;I<10;I++)B(S*(68.-I*6.9),0,521+I*6,141-I*13.8,496,7,Roof);
  for(int Y:{-216,-91,91,216}){
   B(S*126,Y,247,17,21,470,Trim);
   for(int Z:{36,464})B(S*128,Y,Z,26,33,22,Trim);
  }
  for(int Y:{-155,-51,51,155})for(int Z:{128,357}){
   if(S<0&&Z==128&&FMath::Abs(Y)<90)continue;
   B(S*127,Y,Z,9,79,136,Blue);B(S*132,Y,Z,4,66,122,Glass);
   B(S*135,Y,Z,3,5,126,Trim);B(S*135,Y,Z+24,3,70,5,Trim);
   B(S*133,Y,Z-69,19,90,8,Trim);
  }
  for(int X:{-65,65})for(int Z:{128,357}){
   B(X,S*234,Z,85,7,133,Blue);B(X,S*239,Z,72,4,120,Glass);
   B(X,S*242,Z,5,3,124,Trim);B(X,S*242,Z+24,78,3,4,Trim);
  }
 }
 B(-123,0,221,20,160,25,Stone);
 B(-148,0,220,86,193,10,Blue);B(-193,0,217,5,193,14,Brass);
 B(-144,0,270,12,414,50,Blue);
 B(-142,0,450,10,62,48,Blue);
 for(int J=-2;J<=2;J++)B(-150,J*9,447,6,5,32-6*FMath::Abs(J),Brass);
 auto* Paint=Station.Bag->GetMaterial(0);
 const FColor Oak(147,83,48),Dark(39,41,50),Skin(224,158,115),Teal(35,102,112);
 // Reception desk, writing pad, pen holder, monitor and a stamp.
 Desk.Block({62,0,51},{52,174,102},Oak);
 Desk.Block({35,0,56},{3,152,55},Blue);
 Desk.Block({61,0,104},{62,184,6},Brass);
 Desk.Block({61,0,108},{63,185,4},Oak);
 Desk.Block({55,-6,111},{30,42,2},Trim);
 for(int I=0;I<4;I++)Desk.Block({47.+I*4,-5,112.2},{.7,23,.5},Blue);
 Desk.Block({53,57,114},{21,33,7},Blue);
 Desk.Block({55,57,128},{4,7,24},Dark);
 Desk.Block({57,57,139},{5,46,30},Dark);
 Desk.Block({49,-48,113},{10,10,6},Dark);
 Desk.Block({49,-48,119},{5,5,8},Roof);
 Desk.Block({44,-68,118},{9,9,16},Teal);
 for(int I=-1;I<=1;I++)Desk.Block({44.+I*2,-68,128.+I*2},{1,1,12},I?Brass:Roof);
 PermitDesk=ServingStation::Part<UProceduralMeshComponent>(Building);Desk.Build(PermitDesk,Paint);
 // Clerk faces the entrance.
 B(93,0,119,24,40,56,Blue);
 B(80,0,133,3,17,23,Trim);
 B(77,0,131,3,5,24,Roof);
 B(78,14,132,2,9,6,Brass);
 B(92,0,149,14,14,10,Skin);
 B(92,0,166,24,26,29,Skin);
 B(94,0,180,28,30,8,Dark);
 B(102,0,171,7,29,17,Dark);
 B(79,0,174,5,28,4,Dark);
 B(78,0,163,6,4,5,Skin);
 B(79,0,157,2,8,1,Oak);
 for(int S:{-1,1}){
  B(91,S*23,129,15,11,33,Blue);
  B(79,S*23,115,25,10,10,Blue);
  B(63,S*23,115,12,9,8,Skin);
  B(94,S*14,165,6,4,8,Skin);
  B(78,S*6,167,3,11,8,Dark);B(76,S*6,167,2,8,5,Trim);B(74,S*6,167,2,3,4,Dark);
  B(0,216*S,104,236,6,208,Trim);
  B(5,208*S,48,148,7,91,Oak);
  B(-36,174*S,23,99,47,43,Teal);
  B(-36,197*S,64,99,9,52,Teal);
  B(102,152*S,87,27,104,174,Oak);
  for(int J=0;J<4;J++){
   B(87,152*S,31+J*38,4,97,33,Dark);
   for(int K=0;K<10;K++){
    B(81,152*S-42+K*9,31+J*38,14,7,28,(K+J)%3?Teal:Roof);
    B(73,152*S-42+K*9,35+J*38,1,5,7,Trim);
   }
  }
 }
 B(115,0,165,4,142,124,Trim);
 B(111,0,204,4,126,28,Blue);
 B(-40,0,1,137,145,2,Teal);
 B(-40,0,2,129,136,1,Brass);
 B(-40,0,3,124,131,1,Teal);
 B(-8,0,229,88,132,6,Trim);
 auto* Lamp=NewObject<UPointLightComponent>(Building);Lamp->SetupAttachment(Root);Lamp->SetMobility(EComponentMobility::Movable);Lamp->RegisterComponent();
 Lamp->SetRelativeLocation({-21,0,202});Lamp->SetAttenuationRadius(340);
 Lamp->SetCastShadows(false);Lamp->SetIntensity(1650);Lamp->SetLightColor(FLinearColor(1,.90,.78));
 M.Build(ServingStation::Part<UProceduralMeshComponent>(Building),Paint);
 for(int I=0;I<2;I++){
  auto* Sign=ServingStation::Part<UTextRenderComponent>(Building);
  Sign->SetRelativeLocationAndRotation(I?FVector(32,0,56):FVector(-152,0,270),FRotator(0,180,0));
  Sign->SetHorizontalAlignment(EHTA_Center);Sign->SetVerticalAlignment(EVRTA_TextCenter);
  Sign->SetWorldSize(I?18:32);Sign->SetText(FText::FromString(I?TEXT("RUHSAT"):TEXT("BELEDİYE")));
 }
 auto Barrier=[&](FVector P,FVector Ext){
  auto* Wall=ServingStation::Part<UBoxComponent>(Building);
  Wall->SetRelativeLocation(P);Wall->SetBoxExtent(Ext);
  Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
  Wall->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  return Wall;
 };
 Barrier({0,0,366},{135,235,133});
 Barrier({120,0,115},{14,236,115});
 Barrier({74,0,71},{44,95,71});
 for(int J=0;J<2;J++){
  double S=J?1.:-1.;
  Barrier({0,S*224,115},{134,15,115});
  Barrier({-118,S*157,115},{17,79,115});
  Barrier({0,S*183,77},{102,35,77});
  PropMesh Leaf;
  Leaf.Block({0,0,104},{6,78,208},Blue);
  Leaf.Block({0,0,125},{7,65,135},Glass);
  Leaf.Block({0,0,114},{8,74,5},Brass);
  Leaf.Block({0,-28*S,99},{12,4,35},Brass);
  Doors[J]=ServingStation::Part<UProceduralMeshComponent>(Building);Leaf.Build(Doors[J],Paint);
  DoorBounds[J]=Barrier({-139,S*39,104},{4,39,104});
 }
 SlideHall(false,0);
}
