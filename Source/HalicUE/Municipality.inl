// Municipal service building. The permit belongs to the business.
bool Licensed=false,Ticket=false;
int Fines=0;
static constexpr int Fine=50;
FVector Hall=FVector::ZeroVector;
UProceduralMeshComponent* PermitDesk=nullptr;
bool AtHall(FVector2D P)const{
 FVector2D D=P-FVector2D(Hall);
 return PermitDesk&&D.X<=-96&&D.X>=-322&&FMath::Abs(D.Y)<138;
}
void IssuePermit(FVector2D P){
 if(!AtHall(P)||Closed||AtTitle||Pushing||Licensed)return;
 Licensed=true;Say(TEXT("Seyyar satış ruhsatı alındı"));Save();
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
 B(0,0,254,250,466,508,Stone);
 B(0,0,18,260,480,36,Blue);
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
 B(-132,0,120,12,160,182,Blue);
 B(-140,0,151,6,144,99,Glass);
 B(-148,0,220,86,193,10,Blue);B(-193,0,217,5,193,14,Brass);
 B(-144,0,270,12,414,50,Blue);
 B(-142,0,450,10,62,48,Blue);
 for(int J=-2;J<=2;J++)B(-150,J*9,447,6,5,32-6*FMath::Abs(J),Brass);
 Desk.Block({-155,0,54},{50,157,108},Blue);
 Desk.Block({-159,0,109},{64,167,7},Brass);
 Desk.Block({-163,5,114},{26,41,3},Trim);
 auto* Paint=Station.Bag->GetMaterial(0);
 M.Build(ServingStation::Part<UProceduralMeshComponent>(Building),Paint);
 PermitDesk=ServingStation::Part<UProceduralMeshComponent>(Building);Desk.Build(PermitDesk,Paint);
 for(int I=0;I<2;I++){
  auto* Sign=ServingStation::Part<UTextRenderComponent>(Building);
  Sign->SetRelativeLocationAndRotation(I?FVector(-181,0,62):FVector(-152,0,270),FRotator(0,180,0));
  Sign->SetHorizontalAlignment(EHTA_Center);Sign->SetVerticalAlignment(EVRTA_TextCenter);
  Sign->SetWorldSize(I?20:32);Sign->SetText(FText::FromString(I?TEXT("RUHSAT"):TEXT("BELEDİYE")));
  auto* Wall=ServingStation::Part<UBoxComponent>(Building);
  Wall->SetRelativeLocation(I?FVector(-154,0,56):FVector(0,0,250));
  Wall->SetBoxExtent(I?FVector(31,80,56):FVector(134,236,250));
  Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
  Wall->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 }
}
