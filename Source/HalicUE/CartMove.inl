// Included in Shop. Kent, Cam and Iskele each contain scenery as well as cart faces.
// Rebuild stationary collision without leaving a cart-shaped obstacle behind.
FVector2D CartOffset=FVector2D::ZeroVector;
bool Pushing=false;
TWeakObjectPtr<APlayerController> CartDriver;
TArray<TWeakObjectPtr<AActor>> CartParts;
FBox CartBounds{ForceInit};
TArray<FBox> Beyoglu;
FVector2D GripPoint=FVector2D::ZeroVector;

struct CartSection {
 TArray<FVector> Points,Normals;
 TArray<FProcMeshTangent> Tangents;
 TArray<FColor> Colors;
 TArray<FVector2D> UV;
 TArray<int32> Indices;
 TMap<uint32,int32> Vertices;
 void Add(const FStaticMeshLODResources& LOD,uint32 Index){
  if(const int32* Found=Vertices.Find(Index)){Indices.Add(*Found);return;}
  const auto& Buffers=LOD.VertexBuffers;
  const auto& Surface=Buffers.StaticMeshVertexBuffer;
  const auto T=Surface.VertexTangentX(Index),N=Surface.VertexTangentZ(Index);
  const int32 Local=Points.Add(FVector(Buffers.PositionVertexBuffer.VertexPosition(Index)));
  Vertices.Add(Index,Local);
  Indices.Add(Local);
  Normals.Add(FVector(N.X,N.Y,N.Z));
  Tangents.Emplace(FVector(T.X,T.Y,T.Z),N.W<0);
  UV.Add(Surface.GetNumTexCoords()?FVector2D(Surface.GetVertexUV(Index,0)):FVector2D::ZeroVector);
  Colors.Add(Buffers.ColorVertexBuffer.GetNumVertices()>Index?Buffers.ColorVertexBuffer.VertexColor(Index):FColor::White);
 }
 void Build(UProceduralMeshComponent* Part,int Section,UMaterialInterface* Paint,bool Collision)const{
  if(Indices.IsEmpty())return;
  Part->CreateMeshSection(Section,Points,Indices,Normals,UV,Colors,Tangents,Collision);
  Part->SetMaterial(Section,Paint);
 }
};
UProceduralMeshComponent *Pane=nullptr,*Pull=nullptr;
FVector PaneHome;
bool OpenGlass=false;
double Lift=0;
void SlideGlass(double Dt){
 if(!Pane||!Pull)return;
 Lift=FMath::Clamp(Lift+(OpenGlass?1.:-1.)*Dt/.52,0.,1.);
 const FVector Shift(CartOffset,66.*FMath::SmoothStep(0.,1.,Lift));
 Pane->SetWorldLocation(PaneHome+Shift);
 Pull->SetWorldLocation(FVector(-5844,Cart,308)+Shift);
}
// Rebuild only the movable faces from their original positions. The two
// ends translate outwards while the wheels and central sign stay rigid.
struct StretchPanel {
 UProceduralMeshComponent* Mesh;
 int32 Section;
 TArray<FVector> Original,Travel;
};
TArray<StretchPanel> Panels;
UBoxComponent* CartHull=nullptr;
FTransform ShelfPose[3];
FBox ShelfBounds[3];
void ArrangeInventory(){
 // Keep each mesh on its shelf, centered over the same depth and baseline.
 const int Columns=Capacity()/3;
 const double Pitch=(184.+2.*Wing())/Columns;
 for(int I=0;I<Capacity();++I){
  const int Row=I/Columns;
  const auto& Box=ShelfBounds[Row];
  const double Scale=FMath::Min(1.,(Pitch-.6)/FMath::Max(1.,Box.GetSize().Y));
  FTransform Pose=ShelfPose[Row];
  const FVector Center=Box.GetCenter();
  const FVector Destination(Center.X,Cart+(I%Columns-(Columns-1)*.5)*Pitch,Box.Min.Z+Box.GetExtent().Z*Scale);
  Pose.SetScale3D(Pose.GetScale3D()*Scale);
  Pose.SetLocation(Destination+FVector(CartOffset,0)+(Pose.GetLocation()-Center)*Scale);
  Rings[I]->SetActorTransform(Pose);
 }
}
double AppliedWing=0;
static constexpr double WingStep=24.;
double Wing()const{return WingStep*CartLevel;}
void RegisterPanel(UProceduralMeshComponent* Mesh,int32 Section,bool Handle=false){
 const auto* Source=Mesh->GetProcMeshSection(Section);
 if(!Source||Source->ProcVertexBuffer.IsEmpty())return;
 auto& Panel=Panels.AddDefaulted_GetRef();
 Panel.Mesh=Mesh;Panel.Section=Section;
 const FTransform Transform=Mesh->GetComponentTransform();
 for(const auto& Vertex:Source->ProcVertexBuffer){
  const FVector P=Transform.TransformPosition(Vertex.Position);
  const double D=P.Y-Cart;
  double Weight=FMath::Clamp(D/96.,-1.,1.);
  if(P.Z<300)Weight=(P.Z<216||FMath::Abs(D)>71.)?FMath::Sign(D):0.;
  if(Handle)Weight=FMath::Abs(D)>80?FMath::Sign(D):0.;
  Panel.Original.Add(Vertex.Position);
  Panel.Travel.Add(Transform.InverseTransformVector(FVector(0,Weight,0)));
 }
}
void FitCart(){
 if(!CartHull||AppliedWing==Wing())return;
 for(auto& Panel:Panels){
  auto Data=*Panel.Mesh->GetProcMeshSection(Panel.Section);
  Data.SectionLocalBox.Init();
  for(int I=0;I<Data.ProcVertexBuffer.Num();++I){
   auto& Point=Data.ProcVertexBuffer[I].Position;
   Point=Panel.Original[I]+Panel.Travel[I]*Wing();
   Data.SectionLocalBox+=Point;
  }
  Panel.Mesh->SetProcMeshSection(Panel.Section,Data);
 }
 const double Change=Wing()-AppliedWing;
 CartHull->SetBoxExtent({54,107+Wing(),96});
 ArrangeInventory();
 for(auto& Rail:DisplayRails)if(Rail.IsValid()){
  FVector Scale=Rail->GetRelativeScale3D();
  Scale.Y*= (96.+Wing())/(96.+AppliedWing);
  Rail->SetRelativeScale3D(Scale);
 }
 if(Station.Bag){
  const FVector Shift(0,-Change,0);
  Station.Bag->GetOwner()->AddActorWorldOffset(Shift);
  Station.Tray+=Shift;Station.BagBase+=Shift;
 }
 AppliedWing=Wing();
 SlideGlass(0);
}
// Smooth the collision copy only. Keep the original paving, road markings
// and kerbs visible. No faces are added over water or gaps in the map.
static constexpr double WalkZ=180.;
static constexpr double Kerb=13.;
static bool PavingHeight(double Z){return FMath::Abs(Z-WalkZ)<=Kerb;}
static void BuildWalkSurface(const CartSection& Source,UProceduralMeshComponent* Surface,int Section,const FTransform& Transform){
 if(Source.Indices.IsEmpty())return;
 TArray<FVector> Points=Source.Points;
 TArray<int32> Indices;
 Indices.Reserve(Source.Indices.Num());
 for(auto& V:Points){
  FVector P=Transform.TransformPosition(V);
  if(PavingHeight(P.Z)){
   P.Z=WalkZ;
   V=Transform.InverseTransformPosition(P);
  }
 }
 // Thin vertical seams collapse when both edges meet at pavement height.
 for(int I=0;I<Source.Indices.Num();I+=3){
  const int32* Tri=Source.Indices.GetData()+I;
  const FVector A=Points[Tri[0]],B=Points[Tri[1]],C=Points[Tri[2]];
  if(!FVector::CrossProduct(B-A,C-A).IsNearlyZero(1.e-8))Indices.Append(Tri,3);
 }
 if(!Indices.IsEmpty())Surface->CreateMeshSection(Section,Points,Indices,{}, {}, {}, {},true);
}
void InitCart(UWorld* W){
 UStaticMeshComponent* Sources[3]{};
 for(TActorIterator<AStaticMeshActor> It(W);It;++It){
  auto* C=It->GetStaticMeshComponent();
  UStaticMesh* M=C->GetStaticMesh();
  if(!M)continue;
  if(M->GetFName()==TEXT("Kent"))Sources[0]=C;
  if(M->GetFName()==TEXT("Cam"))Sources[1]=C;
  if(M->GetFName()==TEXT("Iskele"))Sources[2]=C;
 }
 for(auto* C:Sources){
  if(!C)return;
  UStaticMesh* M=C->GetStaticMesh();
  if(!M->bAllowCPUAccess||!M->GetRenderData()||!M->GetRenderData()->LODResources.Num())return;
 }
 auto* Body=W->SpawnActor<AActor>();
 auto* Surroundings=W->SpawnActor<AActor>();
 if(!Body||!Surroundings)return;
 for(auto* Owner:{Body,Surroundings}){
  auto* Root=NewObject<USceneComponent>(Owner);
  Owner->SetRootComponent(Root);
  Root->RegisterComponent();
 }
 // The roof is the widest part (166 x 263 cm). Exclude paving, railings
 // and any triangle with even one vertex outside this isolated model.
 const FBox Region(FVector(-5885,Cart-134,175),FVector(-5715,Cart+134,486));
 for(auto* Source:Sources){
  const auto Transform=Source->GetComponentTransform();
  const auto& LOD=Source->GetStaticMesh()->GetRenderData()->LODResources[0];
  const auto Buffer=LOD.IndexBuffer.GetArrayView();
  auto* Fixed=ServingStation::Part<UProceduralMeshComponent>(Surroundings);
  auto* Mobile=ServingStation::Part<UProceduralMeshComponent>(Body);
  auto* Surface=ServingStation::Part<UProceduralMeshComponent>(Surroundings);
  Surface->SetWorldTransform(Transform);
  Surface->SetVisibility(false);
  Surface->SetCastShadow(false);
  Surface->SetCollisionObjectType(Source->GetCollisionObjectType());
  Surface->SetCollisionResponseToChannels(Source->GetCollisionResponseToChannels());
  Surface->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  for(auto* Mesh:{Fixed,Mobile}){
   Mesh->SetWorldTransform(Transform);
   Mesh->SetCastShadow(Source->CastShadow);
  }
  if(Source==Sources[1]){
   Pane=ServingStation::Part<UProceduralMeshComponent>(Body);
   Pane->SetWorldTransform(Transform);PaneHome=Transform.GetLocation();
   Pane->SetCastShadow(false);
   Pull=ServingStation::Part<UProceduralMeshComponent>(Body);
   PropMesh Rail;
   const FColor Brass(210,148,64),Red(135,37,38);
   Rail.Block({0,0,0},{2,192,3},Brass);
   for(int S:{-1,1}){
    Rail.Block({-2,14.*S,2},{6,2,4},Brass);
    Rail.Block({0,94.*S,32},{1.5,1.5,65},Brass);
   }
   Rail.Block({-5,0,2},{3,31,3},Red);
   Rail.Build(Pull,Rings[0]->FindComponentByClass<UStaticMeshComponent>()->GetMaterial(0));
   SlideGlass(0);RegisterPanel(Pull,0,true);
  }
  int Moved=0;
  for(int S=0;S<LOD.Sections.Num();++S){
   const auto& Section=LOD.Sections[S];
   CartSection Still,Moving,Glass;
   for(uint32 T=0;T<Section.NumTriangles;T++){
    const uint32 First=Section.FirstIndex+3*T;
    FVector V[3];
    bool Inside=true;
    for(int J=0;J<3;J++){
     V[J]=Transform.TransformPosition(FVector(LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(Buffer[First+J])));
     if(!Region.IsInside(V[J]))Inside=false;
    }
    if(Source==Sources[0]&&V[0].Y>10500&&V[0].Y<19000&&FMath::Abs(V[0].X)<15500){
     FBox Facade(V,3);
     const FVector Size=Facade.GetSize();
     // Select one of the two triangles on each harbour-facing wall.
     if(Size.Y<1&&Size.X>510&&Size.X<1750&&Size.Z>480&&Size.Z<2440&&
        V[0].X+V[1].X+V[2].X<3*Facade.GetCenter().X&&
        FVector::CrossProduct(V[1]-V[0],V[2]-V[0]).Y>0)Beyoglu.Add(Facade);
    }
    // Old bakery displays, bakers and lettering share baked city meshes.
    bool Furniture=true,Lettering=true;
    for(const FVector& P:V){
     Furniture&=P.X>-3825&&P.X<-3228&&FMath::Abs(P.Y-Bakery)<470&&P.Z>179.4&&P.Z<444;
     Lettering&=P.X>-3895&&P.X<-3869&&FMath::Abs(P.Y-Bakery)<360&&P.Z>445&&P.Z<516;
    }
    // Replace only the old entrance steps and planters. Keep street grade and upper floors.
    bool StepsAtHall=true,StepsAtDepot=true;
    for(const auto& P:V){
     StepsAtHall&=FMath::Abs(P.X-Council.X)<236&&P.Y>-8150&&P.Y<-7530&&P.Z>120&&P.Z<475;
     StepsAtDepot&=FMath::Abs(P.X-Warehouse.X)<235&&P.Y>-8000&&P.Y<-7380&&P.Z>120&&P.Z<475;
    }
    if(Furniture||Lettering||StepsAtHall||StepsAtDepot)continue;
    if(Inside){
     ++Moved;
     for(const auto& P:V)CartBounds+=P;
    }
    bool Front=Inside&&Source==Sources[1];
    if(Front)for(const auto& P:V)Front&=FMath::Abs(P.X+5841.)<4.;
    auto& Target=Front?Glass:Inside?Moving:Still;
    for(int J=0;J<3;J++)Target.Add(LOD,Buffer[First+J]);
   }
   auto* Paint=Source->GetMaterial(Section.MaterialIndex);
   Still.Build(Fixed,S,Paint,false);
   BuildWalkSurface(Still,Surface,S,Transform);
   Moving.Build(Mobile,S,Paint,false);
   if(!Moving.Indices.IsEmpty())RegisterPanel(Mobile,S);
   if(!Glass.Indices.IsEmpty()){
    Glass.Build(Pane,S,Paint,false);
    RegisterPanel(Pane,S);
   }
  }
  if(!Moved){
   Body->Destroy();Surroundings->Destroy();CartBounds=FBox(ForceInit);
   return;
  }
 }
 for(auto* Source:Sources){
  Source->SetVisibility(false);
  Source->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 }
 auto* Hull=ServingStation::Part<UBoxComponent>(Body);
 CartHull=Hull;
 Hull->SetBoxExtent({54,107,96});
 Hull->SetWorldLocation({-5800,Cart,278});
 Hull->SetCollisionResponseToAllChannels(ECR_Ignore);
 Hull->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Hull->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 CartParts.Add(Body);
 BuildOutlets(Body);
 for(int Row=0;Row<3;++Row){
  ShelfPose[Row]=Rings[Row*8]->GetActorTransform();
  ShelfBounds[Row]=Rings[Row*8]->GetComponentsBoundingBox(true);
 }
 for(auto* Ring:Rings){
  Ring->GetRootComponent()->SetMobility(EComponentMobility::Movable);
  CartParts.Add(Ring);
 }
 for(auto& Rail:DisplayRails)if(Rail.IsValid())CartParts.Add(Rail->GetOwner());
 if(Station.Bag)CartParts.Add(Station.Bag->GetOwner());
}

void PlaceCart(FVector2D Offset){
 if(CartParts.IsEmpty()||Offset.ContainsNaN())return;
 const FVector Delta(Offset-CartOffset,0);
 for(auto& Part:CartParts)if(Part.IsValid())Part->AddActorWorldOffset(Delta);
 Station.Tray+=Delta;
 Station.BagBase+=Delta;
 CartOffset=Offset;
 if(State==Job::Waiting){
  Pos+=FVector2D(Delta);
  Pose();
 }
}

bool CanGripCart(APlayerController* PC)const{
 if(CartParts.IsEmpty()||PhoneOpen||Stocking||Tip.Active()||!PC||!PC->GetPawn())return false;
 const FVector P=PC->GetPawn()->GetActorLocation();
 const FVector2D D=FVector2D(P)-FVector2D(CartBounds.GetCenter())-CartOffset;
 // Grip either broad face or an end, without reaching through the display.
 const double X=FMath::Abs(D.X),Y=FMath::Abs(D.Y);
 return FMath::Abs(P.Z-275.)<42.&&((X>=68&&X<=178&&Y<=145+Wing())||(X<=130&&Y>=120+Wing()&&Y<=224+Wing()));
}
void ReleaseCart(){
 if(CartDriver.IsValid())CartDriver->SetIgnoreMoveInput(false);
 CartDriver.Reset();
 Pushing=false;
}
mutable FString PathDiagnostic;
bool CartPathClear(AActor* Pawn,FVector Delta,double Extra=0)const{
 const double Extension=Wing()+Extra;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(HalicPush),false,Pawn);
 for(const auto& Part:CartParts)if(Part.IsValid())Query.AddIgnoredActor(Part.Get());
 for(auto* Piece:Runner)Query.AddIgnoredActor(Piece);
 const FVector Center=CartBounds.GetCenter()+FVector(CartOffset,0);
 const FVector Shelf=Station.Tray+FVector(17,-7-Extra,-40);
 auto Blocked=[&](FVector P,FVector Half){
  FHitResult Hit;
  const bool Block=World->SweepSingleByChannel(Hit,P,P+Delta,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(Half),Query);
  if(Block&&NoSave)PathDiagnostic=FString::Printf(TEXT("PushBlock %s %s %s"),*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString());
  return Block;
 };
 if(Blocked(Center+FVector(0,0,13),{56,110+Extension,133})||
    ((Goods.Unlocked&60)&&Blocked(CoolerCenter(),{13,70,24}))||
    (Has(1)&&Blocked(FVector(-5879,Cart,401)+FVector(CartOffset,0),{27,87,21}))||
    Blocked(Center+FVector(0,0,145),{83,132+Extension,8})||
    (Station.Bag&&Blocked(Shelf+FVector(0,0,4),{38,25,58})))return false;
 auto Supported=[&](FVector P){
  P.Z=WalkZ+Kerb+5.;
  FHitResult Ground;
  const bool Floor=World->LineTraceSingleByChannel(Ground,P,P-FVector(0,0,2.*Kerb+10.),ECC_Pawn,Query)&&
   Ground.ImpactNormal.Z>.9&&PavingHeight(Ground.ImpactPoint.Z);
  if(!Floor&&NoSave)PathDiagnostic=FString::Printf(TEXT("PushFloor %s %s %s"),*P.ToString(),*GetNameSafe(Ground.GetActor()),*Ground.ImpactPoint.ToString());
  return Floor;
 };
 for(int X:{-45,45})for(int Y:{-90,90})
  if(!Supported(Center+Delta+FVector(X,Y+FMath::Sign(Y)*Extension,0)))return false;
 return !Station.Bag||Supported(Shelf+Delta);
}

void MoveCart(APlayerController* PC,double Dt){
 const FVector2D Input(int(PC->IsInputKeyDown(EKeys::W))-int(PC->IsInputKeyDown(EKeys::S)),
                       int(PC->IsInputKeyDown(EKeys::D))-int(PC->IsInputKeyDown(EKeys::A)));
 DriveCart(PC,Dt,PC->WasInputKeyJustPressed(EKeys::G),Input);
}
void DriveCart(APlayerController* PC,double Dt,bool Toggle,FVector2D Input){
 APawn* Pawn=PC->GetPawn();
 if(Toggle){
  if(Pushing){ReleaseCart();return;}
  if(!CanGripCart(PC)){
   if(!PhoneOpen)Say(TEXT("Arabayı tutmak için önüne veya arkasına yaklaş"));
   return;
  }
  if(UPawnMovementComponent* Move=Pawn->GetMovementComponent())Move->StopMovementImmediately();
  GripPoint=XY(Pawn)-CartOffset;
  CartDriver=PC;
  PC->SetIgnoreMoveInput(true);
  Pushing=true;
 }
 if(!Pushing)return;
 if(!CanGripCart(PC)||CartDriver.Get()!=PC||(XY(Pawn)-CartOffset-GripPoint).Size()>20.){
  ReleaseCart();return;
 }
 if(Input.IsNearlyZero()||Dt<=0)return;
 const FVector Delta=FRotator(0,PC->GetControlRotation().Yaw,0).RotateVector(FVector(Input.GetSafeNormal()*Dt*155.,0));
 if(!CartPathClear(Pawn,Delta)){Say(TEXT("Yol kapalı veya zemin uygun değil"));return;}
 const FVector Before=Pawn->GetActorLocation();
 Pawn->MoveIgnoreActorAdd(CartParts[0].Get());
 Pawn->AddActorWorldOffset(Delta,true);
 Pawn->MoveIgnoreActorRemove(CartParts[0].Get());
 const FVector Step=Pawn->GetActorLocation()-Before;
 if(!Step.IsNearlyZero())PlaceCart(CartOffset+FVector2D(Step));
}
