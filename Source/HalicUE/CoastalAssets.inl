// Keep the authored collision on KopruAgac. All imported meshes are visual only.
int ImportedTrees=0,RockCount=0,PotCount=0;
UStaticMesh* Scenery(const TCHAR* Path){
 return LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn);
}
void PlaceScenery(UStaticMesh* Model,FVector Location,double Yaw,FVector Scale){
 auto* C=NewObject<UStaticMeshComponent>(Root);
 C->SetupAttachment(Root->GetRootComponent());
 C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 C->SetCanEverAffectNavigation(false);
 C->SetStaticMesh(Model);
 C->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),Location,Scale));
 C->RegisterComponent();
}
void ShoreRocks(){
 auto* Rock=Scenery(TEXT("/Game/Halic/Sahil/Kayalik/Kayalik/StaticMeshes/Kayalik.Kayalik"));
 if(!Rock)return;
 // Stay clear of the passenger pier and mooring lanes.
 const auto Bounds=Rock->GetBoundingBox();
 for(int X:{-9700,-8750,-7800,-4100,-3260,-2420,-1580,-740,100,940,1780,2620,3460}){
  const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Bank(X+200)-Bank(X-200),400.));
  const FVector Scale=FVector(1130,395,139)/Bounds.GetSize();
  const FRotator Rot(0,Yaw+(RockCount%2)*180,0);
  const FVector Center(X,Bank(X)+124,43+9*FMath::Sin(X*.01));
  PlaceScenery(Rock,Center-Rot.RotateVector(Bounds.GetCenter()*Scale),Rot.Yaw,Scale);
  ++RockCount;
 }
}
