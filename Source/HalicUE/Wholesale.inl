// Shared cargo scooter. A load is paid for once, then held off the shelves until unloading.
FVector2D Depot=FVector2D::ZeroVector,BikePos=FVector2D(-6080,Cart+305);
double BikeYaw=0;
int Rider=-1,Freight=0,LoadCount=0,ChoiceId=0,Lot=24;
AActor* Scooter=nullptr;
UProceduralMeshComponent* CargoMesh=nullptr;
FVector2D Stand()const{return FVector2D(-5800,Cart)+CartOffset;}
bool AtDepot(FVector2D P)const{return !Depot.IsNearlyZero()&&(P-Depot).Size()<345;}
bool OnBike()const{return Rider==LocalSlot;}
// Pool remaining discounts by product and recognize them as units sell.
int Savings[6]{};
void UseDiscount(int Id,int N,bool Sale){
 int Left=Id?Goods.Units[Id]:Stock;
 if(!Left)return;
 int Share=Id?(Savings[Id]*N+Left/2)/Left:FMath::Min(Savings[0],2*N);
 Savings[Id]-=Share;
 if(Sale)Goods.Today[0]+=Share;
}
int Rebate(int N)const{return N>=24?20:N==12?15:10;}
int WholesaleCost(int Id,int N)const{return (Item(Id).Buy*N*(100-Rebate(N))+50)/100;}
FString BulkError(int Id,int N)const{
 if(Id<0||Id>5)return TEXT("Geçersiz ürün");
 if(LoadCount||Stocking||State!=Job::Idle)return TEXT("Önce mevcut teslimatı tamamla");
 if(!Id){
  if(Stock)return TEXT("Önce vitrindeki simitleri sat");
  if(N<24||N>Capacity()||N%12)return TEXT("Vitrin kapasitesi yetersiz");
 }else{
  if(!Has(Id))return TEXT("Önce telefondan ürünü aç");
  if((N!=6&&N!=12)||Goods.Units[Id]+N>12)return TEXT("Rafta yeterli boş yer yok");
  if(Id>=2&&BoxLeft)return TEXT("Önce içecek kolisini diz");
 }
 int Price=WholesaleCost(Id,N);
 if(Cash<Price)return TEXT("Yetersiz bakiye");
 if(Id&&Cash-Price+Stock*Book.Price[0]<240)return TEXT("Simit için 240 TL ayır");
 return {};
}
bool FreightAction(int Who,FVector2D P,int Cmd,int Id,int N){
 if(Closed||AtTitle||!Scooter||Who<0||Who>3)return false;
 if(Cmd==18){
  if(Rider==Who){BikePos=P;Rider=-1;}
  else if(Rider<0&&(BikePos-P).Size()<=185&&!(Who==0&&Pushing)){
   Rider=Who;BikePos=P;
  }else return false;
 }else if(Rider!=Who)return false;
 else if(Cmd==19){
  if(!AtDepot(P)||!BulkError(Id,N).IsEmpty())return false;
  int Price=WholesaleCost(Id,N);
  Cash-=Price;Book.Purchases+=Price;LoadCount=N;Freight=Id;
  if(!Id)PaidBatch=N;
 }else if(Cmd==20){
  if(!LoadCount||(P-Stand()).Size()>315)return false;
  Savings[Freight]+=LoadCount*Item(Freight).Buy-WholesaleCost(Freight,LoadCount);
  if(Freight)Goods.Units[Freight]+=LoadCount;
  else{PaidBatch=LoadCount;BeginStocking();}
  LoadCount=Freight=0;Rider=-1;
 }else return false;
 BikePos=P;Save();return true;
}
// Reuse the retired checksum fields in v14. The final checksum covers them all.
void StoreBike(Record& R)const{
 R.CRC10=uint32(Savings[0]);
 for(int I=1;I<=5;I++)R.CRC10|=uint32(Savings[I])<<(7+5*(I-1));
 R.CRC11=0x42530000u|uint32((Rider+1)<<10|Freight<<6|LoadCount);
 R.V7Checksum=uint32(FMath::RoundToInt(BikePos.X)+100000);
 R.V8Checksum=uint32(FMath::RoundToInt(BikePos.Y)+100000);
 R.OldCRC=uint32(FMath::RoundToInt(FRotator::ClampAxis(BikeYaw)));
}
void ReadBike(const Record& R,bool Network){
 if((R.CRC11>>16)!=0x4253)return;
 Savings[0]=R.CRC10&127;
 for(int I=1;I<=5;I++)Savings[I]=(R.CRC10>>(7+5*(I-1)))&31;
 BikePos=FVector2D(double(R.V7Checksum)-100000,double(R.V8Checksum)-100000);
 BikeYaw=R.OldCRC;Rider=Network?int((R.CRC11>>10)&7)-1:-1;
 LoadCount=R.CRC11&63;Freight=(R.CRC11>>6)&7;
}
bool ValidBike(const Record& R)const{
 if((R.CRC11>>16)!=0x4253)return true;
 int Id=(R.CRC11>>6)&7,N=R.CRC11&63;
 if(((R.CRC11>>10)&7)>4||Id>5||R.V7Checksum>200000||R.V8Checksum>200000||R.OldCRC>360)return false;
 if(R.Items.Today[0]<0||R.Items.Today[0]>100000)return false;
 if(!N)return !Id;
 if(R.Order||R.Unloading)return false;
 if(!Id)return !R.Count&&N>=24&&N<=CapacityAt((R.AtCart>>12)&3)&&N%12==0;
 return (N==6||N==12)&&(R.Items.Unlocked&(1<<Id))&&R.Items.Units[Id]<=12-N;
}
int BikeKey(APlayerController* PC){
 if(!Scooter||PhoneOpen||TillOpen||DeskOpen||Pushing||Closed)return 0;
 if(PC->WasInputKeyJustPressed(EKeys::J))return 18;
 if(!OnBike())return 0;
 if(LoadCount)return PC->WasInputKeyJustPressed(EKeys::U)?20:0;
 if(!AtDepot(XY(PC->GetPawn())))return 0;
 if(PC->WasInputKeyJustPressed(EKeys::I)){
  ChoiceId=(ChoiceId+1)%6;Lot=ChoiceId?6:24;
 }
 if(PC->WasInputKeyJustPressed(EKeys::O))Lot=ChoiceId?(Lot==6?12:6):(Lot>=Capacity()?24:Lot+12);
 return PC->WasInputKeyJustPressed(EKeys::U)?19:0;
}
void Ride(APlayerController* PC,double Dt){
 if(!OnBike()||PhoneOpen||DeskOpen||TillOpen||Closed)return;
 APawn* Pawn=PC->GetPawn();
 BikeYaw=PC->GetControlRotation().Yaw;
 // Electric assist follows the same pawn sweeps as normal movement.
 if(PC->IsInputKeyDown(EKeys::W)&&!PC->IsInputKeyDown(EKeys::S)){
  FVector D=FRotator(0,BikeYaw,0).Vector()*FMath::Min(.05,Dt)*235.;
  Pawn->AddActorWorldOffset(D,true);
 }
 BikePos=XY(Pawn);
}
void PoseBike(){
 if(!Scooter)return;
 Scooter->SetActorLocationAndRotation(FVector(BikePos,WalkZ),FRotator(0,BikeYaw,0));
 CargoMesh->SetVisibility(LoadCount>0);
}
void BuildDepot(){
 if(!Station.Bag)return;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(DepotSite),false,World->GetFirstPlayerController()->GetPawn());
 auto Clear=[&](FVector2D P,double X,double Y){
  FVector Base(P,WalkZ);
  if(World->OverlapBlockingTestByChannel(Base+FVector(0,0,160),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(X,Y,148)),Q))return false;
  for(double I:{-X,X})for(double J:{-Y,Y}){
   FHitResult Hit;FVector A=Base+FVector(I,J,0);
   if(!World->LineTraceSingleByChannel(Hit,A+FVector(0,0,60),A-FVector(0,0,30),ECC_Pawn,Q)||!PavingHeight(Hit.ImpactPoint.Z))return false;
  }
  return true;
 };
 Depot=Warehouse;
 for(int I=0;I<12;I++){
  double A=I*UE_DOUBLE_PI/6;
  FVector2D P=Stand()+FVector2D(-FMath::Cos(A),FMath::Sin(A))*375;
  if(Clear(P,104,62)){BikePos=P;break;}
 }
 auto Make=[&](FVector2D P){
  auto* A=World->SpawnActor<AActor>();auto* Root=NewObject<USceneComponent>(A);
  A->SetRootComponent(Root);Root->RegisterComponent();A->SetActorLocation(FVector(P,WalkZ));return A;
 };
 auto* Stall=Make(Depot);Scooter=Make(BikePos);
 Stall->SetActorLocationAndRotation(FVector(Depot,226),FRotator(0,-90,0));
 auto* Paint=Station.Bag->GetMaterial(0);
 PropMesh M,B,C;
 const FColor Teal(19,100,99),Ivory(255,231,177),Orange(242,114,33),Dark(27,38,47),Wood(173,96,49),Box(222,162,86);
 auto Crate=[&](PropMesh& Mesh,FVector P){
  Mesh.Block(P,{40,51,32},Box);Mesh.Block(P,{42,7,33},Ivory);
  Mesh.Block(P+FVector(0,0,7),{41,52,4},Wood);
 };
 // Recessed loading bay with a low stepped apron along the pavement.
 M.Block({158,0,123},{132,344,260},Teal);
 M.Block({156,0,250},{145,374,13},Ivory);
 for(int J=0;J<4;J++){
  const double X=J?-128.-44.*J:0., Width=J?44.:300.;
  const double Z=-11.*J;
  M.Block({X,0,Z-34},{Width,366,68},FColor(185,168,145));
  auto* Floor=ServingStation::Part<UBoxComponent>(Stall);
  Floor->SetRelativeLocation({X,0,Z-34});Floor->SetBoxExtent({Width*.5,183,34});
  Floor->SetCollisionResponseToAllChannels(ECR_Ignore);Floor->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Floor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 }
 M.Block({0,0,46},{178,324,92},Teal);
 M.Block({0,0,95},{194,336,8},Wood);
 for(int S:{-1,1}){
  for(int T:{-1,1})M.Block({S*78.0,T*149.0,165},{10,10,178},Wood);
  for(int I=-2;I<=2;I++)Crate(M,{S*34.0,I*54.0,115});
  M.Block({S*94.0,0,199},{10,330,50},Dark);
  if(S>0)continue;
  auto* Sign=ServingStation::Part<UTextRenderComponent>(Stall);
  Sign->SetRelativeLocationAndRotation({S*101.0,0,199},FRotator(0,S>0?0:180,0));
  Sign->SetHorizontalAlignment(EHTA_Center);Sign->SetVerticalAlignment(EVRTA_TextCenter);
  Sign->SetWorldSize(32);Sign->SetText(FText::FromString(TEXT("TOPTANCI")));
 }
 for(int I=-5;I<=5;I++){
  M.Block({0,I*34.0,250},{240,34,12},I%2?Orange:Ivory);
  for(int S:{-1,1})M.Block({S*115.0,I*34.0,237},{10,34,16},I%2?Orange:Ivory);
 }
 M.Build(ServingStation::Part<UProceduralMeshComponent>(Stall),Paint);
 auto* Wall=ServingStation::Part<UBoxComponent>(Stall);
 Wall->SetRelativeLocation({65,0,116});Wall->SetBoxExtent({157,162,116});
 Wall->SetCollisionResponseToAllChannels(ECR_Ignore);Wall->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 // Two rear wheels and a single steering wheel.
 for(FVector Hub:{FVector(55,0,19),FVector(-55,29,19),FVector(-55,-29,19)}){
  for(int I=0;I<20;I++){
   auto Rim=[&](int J,double Y){double A=J*UE_DOUBLE_PI/20;return Hub+FVector(19*FMath::Cos(A),Y,19*FMath::Sin(A));};
   B.Face(Rim(I,-5),Rim(I,5),Rim(I+1,5),Rim(I+1,-5),Dark,true);
   for(int S:{-1,1}){
    auto Disc=[&](int J){return Hub+(Rim(J,0)-Hub)*.48+FVector(0,S*5,0);};
    B.Face(Disc(I),Rim(I,S*5),Rim(I+1,S*5),Disc(I+1),Dark,true);
   }
  }
  B.Block(Hub,{18,10,18},Ivory);B.Block(Hub,{9,13,9},Orange);
 }
 B.Block({0,0,21},{107,40,10},Teal);B.Block({0,0,27},{70,34,3},Dark);
 B.Block({49,0,71},{8,8,99},Orange);B.Block({49,0,122},{6,68,6},Teal);
 B.Block({52,0,106},{12,19,13},Dark);B.Block({59,0,106},{4,15,9},Ivory);
 B.Block({-55,0,43},{52,69,8},Orange);
 for(int S:{-1,1}){
  B.Block({49,S*27.0,122},{8,20,8},Dark);B.Block({-55,S*32.0,57},{52,4,23},Teal);
  B.Block({-81,S*23.0,48},{4,12,7},FColor(227,43,26));
 }
 B.Block({-79,0,56},{5,66,22},Teal);Crate(C,{-55,0,64});
 B.Build(ServingStation::Part<UProceduralMeshComponent>(Scooter),Paint);
 CargoMesh=ServingStation::Part<UProceduralMeshComponent>(Scooter);C.Build(CargoMesh,Paint);PoseBike();
}
