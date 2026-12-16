// Build from the original cart before the main display is stretched or moved.
TWeakObjectPtr<AActor> Outlets[3];
int VisibleOutlets=0;
void SyncOutlets(){
 if(VisibleOutlets==Firm.Open)return;
 for(int I=0;I<3;++I)if(Outlets[I].IsValid()){
  bool Show=(Firm.Open&(1<<I))!=0;
  Outlets[I]->SetActorHiddenInGame(!Show);
  Outlets[I]->SetActorEnableCollision(Show);
 }
 VisibleOutlets=Firm.Open;
}
bool BranchGround(FVector P)const{
 FCollisionQueryParams Q;
 if(World->OverlapBlockingTestByChannel(P+FVector(-30,0,145),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(125,135,137)),Q))return false;
 for(int X:{-110,55})for(int Y:{-103,103}){
  FVector Foot=P+FVector(X,Y,0);
  FHitResult Hit;
  if(!World->LineTraceSingleByChannel(Hit,Foot+FVector(0,0,50),Foot-FVector(0,0,12),ECC_Pawn,Q)||!PavingHeight(Hit.ImpactPoint.Z))return false;
 }
 return true;
}
void BuildOutlets(AActor* Body){
 const FVector Sites[]={{-6210,-2750,WalkZ},{-4970,-3550,WalkZ},{-5450,-4630,WalkZ},{-5300,-4010,WalkZ}};
 TInlineComponentArray<UProceduralMeshComponent*> Parts(Body);
 for(int I=0;I<4;++I){
  FVector Site=Sites[I];
  for(int J=0;J<49&&!BranchGround(Site);++J)Site=Sites[I]+FVector((J%7-3)*65,(J/7-3)*65,0);
  if(!BranchGround(Site))continue;
  auto* Stand=World->SpawnActor<AActor>();
  if(!Stand)continue;
  if(I==3)RivalStand=Stand;else Outlets[I]=Stand;
  auto* Root=NewObject<USceneComponent>(Stand);
  Stand->SetRootComponent(Root);Root->RegisterComponent();
  const FVector Offset=Site-FVector(-5800,Cart,WalkZ);
  for(auto* Original:Parts){
   auto* Copy=ServingStation::Part<UProceduralMeshComponent>(Stand);
   Copy->SetWorldTransform(Original->GetComponentTransform());
   Copy->AddWorldOffset(Offset);
   for(int S=0;S<Original->GetNumSections();++S)if(auto* Section=Original->GetProcMeshSection(S)){
    if(Section->ProcIndexBuffer.IsEmpty())continue;
    Copy->SetProcMeshSection(S,*Section);
    Copy->SetMaterial(S,Original->GetMaterial(S));
   }
  }
  auto AddMesh=[&](AActor* Model,FTransform T){
   auto* Src=Model->FindComponentByClass<UStaticMeshComponent>();
   if(!Src)return;
   auto* Mesh=ServingStation::Part<UStaticMeshComponent>(Stand);
   Mesh->SetStaticMesh(Src->GetStaticMesh());
   for(int M=0;M<Src->GetNumMaterials();++M)Mesh->SetMaterial(M,Src->GetMaterial(M));
   T.AddToTranslation(Offset);Mesh->SetWorldTransform(T);
  };
  for(int N=0;N<24;++N)AddMesh(Rings[N],Rings[N]->GetActorTransform());
  for(int N=0;N<11;++N){
   const double* K=PoseData[N][48];
   AddMesh(Runner[N],FTransform(FRotator(K[4],K[5]+180,K[3]),FVector(-11600-K[0]-100,2*Cart-K[1],K[2]),FVector(K[6],K[7],K[8])));
  }
  PropMesh Sign;
  Sign.Block(Site+FVector(-53,0,57),{5,184,40},FColor(96,24,40));
  Sign.Build(ServingStation::Part<UProceduralMeshComponent>(Stand),Rings[0]->FindComponentByClass<UStaticMeshComponent>()->GetMaterial(0));
  const TCHAR* Names[]={TEXT("İSKELE"),TEXT("MEYDAN"),TEXT("SAHİL"),TEXT("RAKİP")};
  auto* Name=ServingStation::Part<UTextRenderComponent>(Stand);
  Name->SetWorldLocationAndRotation(Site+FVector(-56,-46,57),FRotator(0,180,0));
  Name->SetHorizontalAlignment(EHTA_Center);Name->SetVerticalAlignment(EVRTA_TextCenter);
  Name->SetWorldSize(17);Name->SetTextRenderColor(FColor(255,220,146));
  Name->SetText(FText::FromString(Names[I]));
  auto* Box=ServingStation::Part<UBoxComponent>(Stand);
  Box->SetBoxExtent({95,107,96});Box->SetWorldLocation(Site+FVector(-40,0,98));
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);
  Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Stand->SetActorHiddenInGame(true);Stand->SetActorEnableCollision(false);
 }
 auto* Officer=World->SpawnActor<AActor>();
 if(!Officer)return;
 Inspector=Officer;
 auto* BasePart=NewObject<USceneComponent>(Officer);
 Officer->SetRootComponent(BasePart);BasePart->RegisterComponent();
 PropMesh Uniform;
 FColor Navy(28,46,79),Blue(59,119,162),Gold(255,198,65),Skin(208,148,109);
 for(int J:{-1,1}){
  Uniform.Block({0,J*10.,225},{17,16,82},Navy);
  Uniform.Block({3,J*10.,185},{26,16,10},{28,26,28});
  Uniform.Block({0,J*26.,282},{14,12,56},Blue);
  Uniform.Block({0,J*26.,251},{12,10,13},Skin);
  Uniform.Block({11,J*5.,330},{2,3,3},Navy);
 }
 Uniform.Block({0,0,282},{25,40,60},Blue);
 Uniform.Block({0,0,260},{27,42,7},Navy);
 Uniform.Block({13,9,299},{2,6,7},Gold);
 Uniform.Block({0,0,327},{22,23,28},Skin);
 Uniform.Block({0,0,342},{26,27,9},Navy);
 Uniform.Block({13,0,339},{16,25,2},Navy);
 Uniform.Block({14,0,343},{2,6,5},Gold);
 Uniform.Build(ServingStation::Part<UProceduralMeshComponent>(Officer),Station.Bag->GetMaterial(0));
 auto* Badge=ServingStation::Part<UTextRenderComponent>(Officer);
 Badge->SetRelativeLocation({0,0,375});Badge->SetHorizontalAlignment(EHTA_Center);
 Badge->SetWorldSize(14);Badge->SetText(FText::FromString(TEXT("ZABITA")));
 Officer->SetActorHiddenInGame(true);
}
