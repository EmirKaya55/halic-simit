#pragma once
#include "ProceduralMeshComponent.h"

namespace Halic
{
// Flat faces use the same vertex-color material as the display simits.
struct PropMesh
{
 TArray<FVector> Points,Normals;
 TArray<int32> Indices;
 TArray<FColor> Colors;
 void Face(FVector A,FVector B,FVector C,FVector D,FColor Color,bool Inside=false){
  const int Base=Points.Num();
  const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
  for(const FVector& V:{A,B,C,D}){Points.Add(V);Normals.Add(N);Colors.Add(Color);}
  for(int I:{0,2,1,0,3,2})Indices.Add(Base+I);
  if(Inside)Face(D,C,B,A,FColor(Color.R*3/4,Color.G*3/4,Color.B*3/4));
 }
 void Block(FVector Center,FVector Size,FColor Color,double Angle=0){
  const FRotator Rot(0,Angle,0);
  const FVector X=Rot.RotateVector(FVector(Size.X*.5,0,0)),Y=Rot.RotateVector(FVector(0,Size.Y*.5,0)),Z(0,0,Size.Z*.5);
  auto Side=[&](FVector U,FVector V,FVector W){
   for(int S:{-1,1}){
    const FVector P=Center+W*S,T=U*S;
    Face(P-T-V,P+T-V,P+T+V,P-T+V,Color);
   }
  };
  Side(X,Y,Z);Side(Y,Z,X);Side(Z,X,Y);
 }
 void Build(UProceduralMeshComponent* Mesh,UMaterialInterface* Paint)const{
  Mesh->CreateMeshSection(0,Points,Indices,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
  Mesh->SetMaterial(0,Paint);
 }
};

struct ServingStation
{
 UProceduralMeshComponent *Bag=nullptr,*Jaw[2]{},*Parcels[12]{};
 UStaticMeshComponent* Bread=nullptr;
 UStaticMeshComponent* InBag[2]{};
 FVector Tray,BagBase,BreadOffset;
 bool Packed[12]{};
 template<class T> static T* Part(AActor* Owner){
  auto* C=NewObject<T>(Owner);
  C->SetupAttachment(Owner->GetRootComponent());
  C->SetMobility(EComponentMobility::Movable);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetGenerateOverlapEvents(false);
  C->SetCanEverAffectNavigation(false);
  C->RegisterComponent();
  return C;
 }
 void Create(UWorld* W,AActor* Display,double CartY){
  auto* Source=Display->FindComponentByClass<UStaticMeshComponent>();
  if(!Source||!Source->GetStaticMesh()||!Source->GetMaterial(0))return;
  auto* Owner=W->SpawnActor<AActor>();
  if(!Owner)return;
  auto* Root=NewObject<USceneComponent>(Owner);
  Owner->SetRootComponent(Root);Root->RegisterComponent();
  auto* Paint=Source->GetMaterial(0);
  // The showcase starts at CartY and runs towards +Y. Ground is at Z=180.
  const FVector Top(-5835,CartY-159,289);
  Tray=Top+FVector(-17,7,0);BagBase=Top+FVector(18,6,0);
  PropMesh Table,Paper;
  const FColor Cream(246,220,167),Wine(140,48,59),Brass(211,151,71),Steel(190,207,212);
  Table.Block({0,0,-2},{76,50,4},Cream);
  Table.Block({0,0,-9},{73,47,10},Wine);
  Table.Block({0,0,-14},{74,48,1.5},Brass);
  for(int X:{-32,32})for(int Y:{-19,19})Table.Block(FVector(X,Y,-61.5),{5,5,95},Wine);
  Table.Block({0,0,-83},{68,42,3},Brass);
  Table.Block({-17,7,.35},{29,28,.7},Steel);
  for(int I=0;I<4;I++)Table.Block(FVector(18,-14,.3+.5*I),{24,9,.5},I%2?Cream:Brass,2*I);
  auto* Shelf=Part<UProceduralMeshComponent>(Owner);
  Table.Build(Shelf,Paint);Shelf->SetWorldLocation(Top);

  // Open kraft bag. The side pleats taper into a square bottom.
  const FColor Kraft(221,166,103),Fold(193,131,76),Lip(240,193,131);
  Paper.Block({0,0,.2},{23,22,.4},{151,94,53});
  for(int S:{-1,1}){
   const double X=11.5*S,Y=11.*S;
   auto Band=[&](double Low,double High,FColor Tint){
    Paper.Face({X,-Y,Low},{X,Y,Low},{X,Y,High},{X,-Y,High},Tint,true);
   };
   Band(0,1.6,Fold);Band(1.6,2,Wine);Band(2,20.9,Kraft);
   Band(20.9,21.2,Fold);Band(21.2,23,Lip);
   Paper.Block({X,0,22.8},{.55,22,.4},Cream);
   const double Pleat=8.8*S;
   auto Gusset=[&](double Low,double High,double MidLow,double MidHigh,FColor Left,FColor Right){
    Paper.Face({X,Y,Low},{0,MidLow,Low},{0,MidHigh,High},{X,Y,High},Left,true);
    Paper.Face({0,MidLow,Low},{-X,Y,Low},{-X,Y,High},{0,MidHigh,High},Right,true);
   };
   Gusset(0,5,Y,Pleat,{169,108,61},Fold);
   Gusset(5,21.2,Pleat,Pleat,Fold,{210,147,86});
   Gusset(21.2,22.6,Pleat,Pleat,{214,153,91},Lip);
   Gusset(22.6,23,Pleat,Pleat,Lip,Cream);

   // Two-colour bakery stamp with a scalloped braid and sesame flecks.
   auto Stamp=[X,S](double I,double Radius,double Offset){
    const double A=UE_DOUBLE_PI*I/24.;
    return FVector(X+Offset*S,S*Radius*FMath::Cos(A),11.5+Radius*FMath::Sin(A));
   };
   for(int I=0;I<48;I++){
    const double Outer=I%2?5.35:5.65,Next=11.-Outer;
    Paper.Face(Stamp(I,3,.08),Stamp(I,Outer,.08),Stamp(I+1,Next,.08),Stamp(I+1,3,.08),Wine);
    Paper.Face(Stamp(I,6.6,.08),Stamp(I,6.85,.08),Stamp(I+1,6.85,.08),Stamp(I+1,6.6,.08),Wine);
    if(I%3==0)
     Paper.Face(Stamp(I-.45,3.7,.14),Stamp(I-.3,4.5,.14),Stamp(I+.45,4.9,.14),Stamp(I+.3,4.1,.14),Cream);
   }
  }
  Bag=Part<UProceduralMeshComponent>(Owner);Paper.Build(Bag,Paint);
  Bag->SetWorldLocation(BagBase);
  for(auto& Parcel:Parcels){
   Parcel=Part<UProceduralMeshComponent>(Owner);Paper.Build(Parcel,Paint);
   Parcel->SetWorldScale3D({.52,.88,1});Parcel->SetVisibility(false);
  }
  for(int I=0;I<2;I++){
   PropMesh Tong;
   const double Side=I?1.:-1.;
   const FColor Chrome(232,240,236),Slate(95,119,132),Lacquer(178,62,61);
   // Eight-sided sections run from the hinge to the scalloped spoon.
   // The pin uses the same profile rotated onto the vertical axis.
   auto Band=[&](FVector A,FVector B,FColor Finish,bool Pin=false){
    auto Rim=[Pin](FVector Section,int K){
     const double T=(K+.5)*UE_DOUBLE_PI/4.;
     const double X=Section.Y*FMath::Cos(T),Z=Section.Z*FMath::Sin(T);
     return Pin?FVector(X,-Z,Section.X):FVector(X,Section.X,Z);
    };
    for(int K=0;K<8;K++){
     if(B.Y==0)Tong.Face(Rim(B,K+1),Rim(A,K+1),Rim(A,K),Rim(B,K),Finish);
     else Tong.Face(Rim(A,K),Rim(B,K),Rim(B,K+1),Rim(A,K+1),Finish);
    }
   };
   if(I==0){
    Band({-1.55,0,0},{-1.55,1.5,1.5},Slate,true);
    Band({-1.55,1.5,1.5},{1.55,1.5,1.5},Brass,true);
    Band({1.55,1.5,1.5},{1.77,1.22,1.22},Cream,true);
    Band({1.77,1.22,1.22},{1.77,.62,.62},Brass,true);
    Band({1.77,.62,.62},{1.91,0,0},Slate,true);
   }
   Band({.25,.45,.7},{2.6,.75,.87},Slate);
   Band({2.6,.75,.87},{3.1,1.12,1.24},Brass);
   Band({3.1,1.12,1.24},{5,1.22,1.36},Lacquer);
   Band({5,1.22,1.36},{11,.97,1.1},Wine);
   Band({11,.97,1.1},{11.6,1.06,1.19},Brass);
   Band({11.6,1.06,1.19},{12.1,.53,.75},Chrome);
   for(int J=0;J<4;J++)
    Tong.Block({0,5.7+J*1.32,1.13-J*.053},{1.04,.26,.15},Brass,Side*22);
   Band({12.1,.53,.75},{20,.38,.64},Steel);
   Band({20,.38,.64},{23,.46,1.14},Chrome);
   Band({23,.46,1.14},{24.6,.61,1.94},Steel);
   Band({24.6,.61,1.94},{27.2,.62,2.05},Chrome);
   Band({27.2,.62,2.05},{28.6,.47,1.56},Steel);
   Band({28.6,.47,1.56},{29.2,0,0},Slate);
   for(int J=-2;J<=2;J++){
    const double Reach=1.62-.15*J*J;
    Tong.Block({-.69*Side,26.+J,0},{.65,.57,2*Reach},Steel,Side*J*7);
    Tong.Block({.57*Side,26.+J,0},{.12,.33,1.45*Reach},Slate);
   }
   Jaw[I]=Part<UProceduralMeshComponent>(Owner);Tong.Build(Jaw[I],Paint);
  }
  for(auto& Ring:InBag){
   Ring=Part<UStaticMeshComponent>(Owner);
   Ring->SetStaticMesh(Source->GetStaticMesh());Ring->SetMaterial(0,Paint);
   Ring->SetCastShadow(false);
  }
  Bread=Part<UStaticMeshComponent>(Owner);
  Bread->SetStaticMesh(Source->GetStaticMesh());Bread->SetMaterial(0,Paint);
  const auto Bounds=Source->GetStaticMesh()->GetBounds();
  const auto E=Bounds.BoxExtent;
  const FVector Axis=E.X<E.Y&&E.X<E.Z?FVector::ForwardVector:E.Y<E.Z?FVector::RightVector:FVector::UpVector;
  const FQuat Flat=FQuat::FindBetweenNormals(Axis,FVector::UpVector);
  const double Scale=9./FMath::Max(1.,double(E.GetMax()));
  Bread->SetWorldScale3D(FVector(Scale));Bread->SetWorldRotation(Flat);
  BreadOffset=Flat.RotateVector(Bounds.Origin*Scale);BreadScale=Scale;FlatRotation=Flat;
  for(int I=0;I<2;I++){
   PropMesh Hand;
   const double S=I?1.:-1.;
   const FColor Skin(204,137,90),Light(230,163,109),Cuff(232,192,117),WineRed(118,36,42);
   auto Section=[&](double A,double B,double Width,double Radius,FColor Tint){
    auto Edge=[&](double X,int K){
     const double T=(K+.5)*UE_DOUBLE_PI/4;
     return FVector(X,Width*FMath::Cos(T),Radius*FMath::Sin(T));
    };
    for(int K=0;K<8;K++){
     Hand.Face(Edge(A,K),Edge(A,K+1),Edge(B,K+1),Edge(B,K),Tint,true);
     Hand.Face(Edge(B,K),Edge(B,K+1),{B,0,0},{B,0,0},Tint,true);
    }
   };
   Section(-28,-4,5.4,5.1,WineRed);Section(-5,-3,5.6,5.3,Cuff);
   Section(-3,5,4.1,4.4,Skin);
   for(int J=0;J<4;J++){
    double Z=2.85-J*1.9;
    double Length=J==3?2.5:J==1?3.7:3.25;
    Hand.Block({4.4,S*2,Z},{Length,3.1,1.72},Skin,12*S);
    Hand.Block({5.9,-S*.6,Z},{2.1,3.8,1.68},Light,-S*8);
    Hand.Block({4.65,-S*3,Z},{3.4,1.7,1.58},Light,S*18);
   }
   Hand.Block({1.9,-3.3*S,3.6},{5.7,2.8,2.6},Skin,-26*S);
   Hand.Block({4.7,-4.1*S,3.1},{3.3,2.3,2.15},Light,9*S);
   Grips[I]=Part<UProceduralMeshComponent>(Owner);Hand.Build(Grips[I],Paint);
   Grips[I]->SetCastShadow(false);
  }
  ResetTools();
 }
 UProceduralMeshComponent* Grips[2]{};
 double Gait=0,SpeedBlend=0;
 bool Tongs=false,Sack=false;
 void ResetTools(){
  Tongs=Sack=false;
  if(!Bread)return;
  Bread->SetVisibility(false);
  for(auto* Ring:InBag)Ring->SetVisibility(false);
  for(int I=0;I<2;I++){
   Grips[I]->SetVisibility(false);
   Jaw[I]->SetWorldScale3D(FVector(1));
   Jaw[I]->SetWorldLocationAndRotation(Tray+FVector(0,-12,3),FRotator(0,I?-19:19,0));
  }
  Bag->SetWorldScale3D(FVector(1));
  Bag->SetWorldLocationAndRotation(BagBase,FRotator::ZeroRotator);
 }
 void PoseTools(const FVector& Eye,FRotator View,const TipOrder& Order,double Now,FVector Pick){
  if(!Bread)return;
  constexpr double K=.48;
  // Move the grips and their props in the same local frame. Preserve the exact pick target.
  const double Swing=SpeedBlend*FMath::Sin(Gait);
  const FVector Sway(.45*SpeedBlend*FMath::Cos(Gait*2),1.55*Swing,
    .38*FMath::Sin(Now*2.2)+1.15*SpeedBlend*FMath::Sin(Gait*2));
  auto At=[&](FVector V){return Eye+View.RotateVector((V+Sway)*K);};
  const double Reach=Order.Active()?1.-FMath::SmoothStep(0.,.34,Now-Order.PickedAt):0.;
  const double Progress=Order.Bagging?FMath::Clamp(1.-(Order.ReadyAt-Now)/TipOrder::WrapSeconds,0.,1.):0.;
  const double Across=FMath::SmoothStep(0.,.48,Progress)-FMath::SmoothStep(.67,1.,Progress);
  const double Drop=FMath::SmoothStep(.52,.87,Progress);
  const FVector Base(61,-28+2*Across,-32+4*Across);
  const FVector Hold=FMath::Lerp(FVector(63,20,-10),Base+FVector(0,0,30),Across);
  const FVector Center=FMath::Lerp(At(Hold),Pick,Reach)+View.RotateVector({0,0,6*FMath::Sin(Reach*UE_DOUBLE_PI*.5)+2*FMath::Sin(Across*UE_DOUBLE_PI*.5)});
  const double Angle=19.+3.*(Order.Active()&&Progress<.52?1.:0.);
  const double Yaw=-110.-Across*31.;
  const FQuat Aim=View.Quaternion()*FRotator(-3*Across,Yaw+Swing,4*Swing-6*Across).Quaternion();
  const double Scale=FMath::Lerp(K,1.,Reach);
  const FVector Pivot=Center-Aim.RotateVector(FVector(0,26*FMath::Cos(FMath::DegreesToRadians(Angle))*Scale,0));
  if(Sack){
   Bag->SetWorldScale3D(FVector(K));
   Bag->SetWorldLocationAndRotation(At(Base),View);
  }else{
   Bag->SetWorldScale3D(FVector(1));
   Bag->SetWorldLocationAndRotation(BagBase,FRotator::ZeroRotator);
  }
  for(int I=0;I<2;I++){
   Jaw[I]->SetWorldScale3D(FVector(Tongs?Scale:1.));
   if(Tongs)Jaw[I]->SetWorldLocationAndRotation(Pivot,Aim*FRotator(0,I?-Angle:Angle,0).Quaternion());
   else Jaw[I]->SetWorldLocationAndRotation(Tray+FVector(0,-12,3),FRotator(0,I?-19:19,0));
   Grips[I]->SetVisibility(I?Tongs:Sack);
  }
  Grips[0]->SetWorldLocationAndRotation(At(Base+FVector(-14,-7,9)),View.Quaternion()*FRotator(20,14,0).Quaternion());
  Grips[0]->SetWorldScale3D(FVector(K));
  Grips[1]->SetWorldLocationAndRotation(Pivot+Aim.RotateVector(FVector(0,4,-2)*Scale),Aim*FRotator(20,90,0).Quaternion());
  Grips[1]->SetWorldScale3D(FVector(Scale));
  for(int N=0;N<2;++N){
   auto* Ring=InBag[N];
   Ring->SetVisibility(N<Order.Previous);
   if(N<Order.Previous){
    Ring->SetWorldScale3D(FVector(BreadScale*K));
    Ring->SetWorldLocationAndRotation(At(Base+FVector(0,0,4+N*6))-View.RotateVector(BreadOffset*K),View.Quaternion()*FlatRotation);
   }
  }
  Bread->SetVisibility(Order.Active());
  if(Order.Active()){
   const FVector Location=Progress<.52?Center:At(Base+FVector(0,0,30-(26-Order.Previous*6)*Drop));
   Bread->SetWorldScale3D(FVector(BreadScale*Scale));
   Bread->SetWorldLocationAndRotation(Location-View.RotateVector(BreadOffset*Scale),View.Quaternion()*FlatRotation);
  }
 }
 double BreadScale=1;
 FQuat FlatRotation=FQuat::Identity;
 void Carry(int Index,AActor* Hand,bool Holding){
  if(!Bread)return;
  auto* Parcel=Parcels[Index];
  const bool ShowParcel=Holding&&Packed[Index];
  if(ShowParcel){
   Hand->SetActorHiddenInGame(true);
   Parcel->SetWorldLocationAndRotation(Hand->GetActorLocation()-FVector(0,0,21),Hand->GetActorRotation());
  }
  if(Parcel->IsVisible()!=ShowParcel)Parcel->SetVisibility(ShowParcel);
  if(!Holding)Packed[Index]=false;
 }
};
}
