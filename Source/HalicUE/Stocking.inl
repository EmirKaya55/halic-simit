// Stock counts placed rings. The remaining rings stay in the player's crate.
bool Stocking=false,StockingComplete=false;
double PlacementTime=0;
AStaticMeshActor* Carried=nullptr;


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
 Stocking=true;
 StockingComplete=false;
 PlacementTime=0;
}

bool AtDisplay(APlayerController* PC)const{
 FVector Eye;
 FRotator View;
 PC->GetPlayerViewPoint(Eye,View);
 FVector Target=(-Eye+FVector(-5800,Cart,336)+FVector(CartOffset,0));
 Target.Y-=FMath::Clamp(Target.Y,-Wing(),Wing());
 const FVector ToDisplay=Target;
 return ToDisplay.Size()<=175.&&FVector::DotProduct(View.Vector(),ToDisplay.GetSafeNormal())>.65;
}

void UpdateStocking(APlayerController* PC,bool Placing,double Dt){
 constexpr double Interval=.42;
 if(Placing){

  PlacementTime+=Dt;
  if(PlacementTime>=Interval){
   PlacementTime-=Interval;
   Rings[Stock++]->SetActorHiddenInGame(false);
   if(Stock==PaidBatch){
    Stocking=false;
    StockingComplete=true;
    Say(TEXT("Vitrin hazır"));
   }
  }
 }else PlacementTime=0;
 StockPose(PC,Placing);
}
void StockPose(APlayerController* PC,bool Placing){
 if(Placing&&!Carried)Carried=StockingProp(Rings[0]);
 if(!Carried)return;
 const bool HoldingRing=Stocking&&Placing&&PlacementTime>.01;
 Carried->SetActorHiddenInGame(!HoldingRing);
 if(HoldingRing){
  auto* Source=Rings[Stock]->FindComponentByClass<UStaticMeshComponent>();
  FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
  double T=FMath::SmoothStep(0.,.405,PlacementTime);
  FVector From=Eye+View.RotateVector(FVector(41,19,-29));
  FVector To=Source->Bounds.Origin;
  FVector Path=FMath::Lerp(From,To,T)+FVector(0,0,22*FMath::Sin(T*UE_DOUBLE_PI));
  FTransform PoseInHand=Source->GetComponentTransform();
  PoseInHand.AddToTranslation(Path-To);
  Carried->SetActorTransform(PoseInHand);
 }
}
