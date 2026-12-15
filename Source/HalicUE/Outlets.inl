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
 const FVector Sites[]={{-6210,-2750,WalkZ},{-4970,-3550,WalkZ},{-5450,-4630,WalkZ}};
 TInlineComponentArray<UProceduralMeshComponent*> Parts(Body);
 for(int I=0;I<3;++I){
  FVector Site=Sites[I];
  for(int J=0;J<49&&!BranchGround(Site);++J)Site=Sites[I]+FVector((J%7-3)*65,(J/7-3)*65,0);
  if(!BranchGround(Site))continue;
  auto* Stand=World->SpawnActor<AActor>();
  if(!Stand)continue;
  Outlets[I]=Stand;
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
  const TCHAR* Names[]={TEXT("İSKELE"),TEXT("MEYDAN"),TEXT("SAHİL")};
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
}
