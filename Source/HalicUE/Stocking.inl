// Included in Shop. Only the presentation is staged. Stock and saves are authoritative.
bool Stocking=false;
bool StockingComplete=false;
double StockingStart=0;
int Placed=0;
AStaticMeshActor *Carried=nullptr,*Forearm=nullptr,*Sleeve=nullptr;

// Reuse the level's meshes and materials without moving static display or pedestrian actors.
AStaticMeshActor* StockingProp(AActor* Source){
 auto* Original=Source->FindComponentByClass<UStaticMeshComponent>();
 if(!Original||!Original->GetStaticMesh())return nullptr;
 FActorSpawnParameters Params;
 Params.ObjectFlags|=RF_Transient;
 Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* Prop=World->SpawnActor<AStaticMeshActor>(Params);
 if(!Prop)return nullptr;
 Prop->SetActorHiddenInGame(true);
 auto* Mesh=Prop->GetStaticMeshComponent();
 Mesh->SetMobility(EComponentMobility::Movable);
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->SetStaticMesh(Original->GetStaticMesh());
 for(int i=0;i<Original->GetNumMaterials();++i)Mesh->SetMaterial(i,Original->GetMaterial(i));
 return Prop;
}

void BeginStocking(){
 if(!Carried)Carried=StockingProp(Rings[0]);
 if(!Forearm)Forearm=StockingProp(Arm[0]);
 if(!Sleeve)Sleeve=StockingProp(Runner[9]);
 StockingStart=Clock;
 StockingComplete=false;
 Placed=0;
 Stocking=true;
}

void UpdateStocking(APlayerController* PC,bool Close){
 constexpr double Cycle=.46,Release=.62;
 const double Progress=(Clock-StockingStart)/Cycle;
 const int Index=int(Progress);
 const double PhaseInCycle=Progress-Index;
 auto* SlotMesh=Index<Stock?Rings[Index]->FindComponentByClass<UStaticMeshComponent>():nullptr;
 const bool Done=!Close||!Carried||!Forearm||!SlotMesh||Elapsed>=Duration;
 const int Visible=Done?Stock:Index+int(PhaseInCycle>=Release);
 while(Placed<Visible)Rings[Placed++]->SetActorHiddenInGame(false);
 if(Done){
  if(Carried)Carried->SetActorHiddenInGame(true);
  if(Forearm)Forearm->SetActorHiddenInGame(true);
  if(Sleeve)Sleeve->SetActorHiddenInGame(true);
  StockingComplete=Index>=Stock&&Placed>=Stock;
  Stocking=false;
  return;
 }

 FVector Eye;
 FRotator View;
 PC->GetPlayerViewPoint(Eye,View);
 const FTransform Camera(View,Eye);
 const FVector Pickup=Camera.TransformPosition(FVector(48,19,-20));
 const FVector ViewShoulder=Camera.TransformPosition(FVector(0,24,-29));
 const bool Returning=PhaseInCycle>=Release;
 const double T=Returning?(1.-PhaseInCycle)/(1.-Release):PhaseInCycle/Release;
 const double Reach=T*T*(3.-2.*T);
 const FVector Target=SlotMesh->Bounds.Origin;
 const FVector Center=FMath::Lerp(Pickup,Target,Reach)+FVector(0,0,(Returning?15.:10.)*4.*Reach*(1.-Reach));
 const FVector Shoulder=Center+(ViewShoulder-Center).GetClampedToMaxSize(74.);
 Carried->SetActorHiddenInGame(Returning);
 if(!Returning){
  FTransform Carry=SlotMesh->GetComponentTransform();
  Carry.AddToTranslation(Center-Target);
  Carried->SetActorTransform(Carry);
 }
 // Same wrist anchor as the customers' Lokma actors (local -Z, 100 mesh units).
 const FVector Grip=Center+(Shoulder-Center).GetSafeNormal()*SlotMesh->Bounds.BoxExtent.GetMax()*.78;
 const FVector Elbow=Sleeve?FMath::Lerp(Grip,Shoulder,.5)+Camera.TransformVector(FVector(0,5,-8)):Shoulder;
 const FVector ArmVector=Elbow-Grip;
 Forearm->SetActorTransform(FTransform(FRotationMatrix::MakeFromZ(ArmVector).ToQuat(),Elbow,FVector(1,1,ArmVector.Size()/100.)));
 Forearm->SetActorHiddenInGame(false);
 if(Sleeve){
  const FVector Upper=Shoulder-Elbow;
  Sleeve->SetActorTransform(FTransform(FRotationMatrix::MakeFromZ(Upper).ToQuat(),Shoulder,FVector(1,1,Upper.Size()/100.)));
  Sleeve->SetActorHiddenInGame(false);
 }
}
