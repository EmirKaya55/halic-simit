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

// Measure from the nearest part of the moving display, including extensions.
bool NearDisplay(FVector2D P)const{
 FVector2D D=P-FVector2D(-5800,Cart)-CartOffset;
 D.Y-=FMath::Clamp(D.Y,-107.-Wing(),107.+Wing());
 return D.Size()<=235.;
}
bool AtDisplay(APlayerController* PC)const{return NearDisplay(XY(PC->GetPawn()));}
bool NearCourier(FVector2D P)const{return State==Job::Waiting&&(P-Pos).Size()<=190.;}
static bool AtBakery(FVector2D P){
 // Keep orders inside the bakery, on either side of the counter.
 return P.X>=-3685&&P.X<=-3505&&FMath::Min(FMath::Abs(P.Y-Bakery+160),FMath::Abs(P.Y-Bakery-250))<135;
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
