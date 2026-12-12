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
  const FVector Top(-5790,CartY-69,289);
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

  // Open kraft bag with folded side gussets, rolled rim and a printed ring.
  Paper.Block({0,0,.2},{23,22,.4},Brass);
  for(int S:{-1,1}){
   const double X=11.5*S,Y=11.*S;
   Paper.Face({X,-11,0},{X,11,0},{X,11,23},{X,-11,23},{213,155,89},true);
   Paper.Face({-11.5,Y,0},{0,Y,0},{0,Y*.86,23},{-11.5,Y,23},{183,121,68},true);
   Paper.Face({0,Y,0},{11.5,Y,0},{11.5,Y,23},{0,Y*.86,23},{205,141,76},true);
   Paper.Block({X,0,22},{.55,22,2},Cream);
   auto Stamp=[X,S](int I,double Radius){
    const double A=UE_DOUBLE_PI*I/8.;
    return FVector(X+.08*S,Radius*FMath::Cos(A),11+Radius*FMath::Sin(A));
   };
   for(int I=0;I<16;I++)Paper.Face(Stamp(I,3),Stamp(I,5),Stamp(I+1,5),Stamp(I+1,3),Wine,true);
  }
  Bag=Part<UProceduralMeshComponent>(Owner);Paper.Build(Bag,Paint);
  Bag->SetWorldLocation(BagBase);
  for(auto& Parcel:Parcels){
   Parcel=Part<UProceduralMeshComponent>(Owner);Paper.Build(Parcel,Paint);
   Parcel->SetWorldScale3D({.52,.88,1});Parcel->SetVisibility(false);
  }
  for(int I=0;I<2;I++){
   PropMesh Tong;
   Tong.Block({0,13,0},{1,26,1.7},Steel);
   Tong.Block({0,6,0},{1.75,12,2.4},Wine);
   Tong.Block({0,0,0},{2.6,2.6,2.8},Brass);
   Tong.Block({0,26,0},{1.3,5,3.5},Steel);
   for(int J=-1;J<=1;J++)Tong.Block(FVector(I?-.65:.65,26+J*1.7,0),{.7,1,3},Cream);
   Jaw[I]=Part<UProceduralMeshComponent>(Owner);Tong.Build(Jaw[I],Paint);
  }
  Bread=Part<UStaticMeshComponent>(Owner);
  Bread->SetStaticMesh(Source->GetStaticMesh());Bread->SetMaterial(0,Paint);
  const auto Bounds=Source->GetStaticMesh()->GetBounds();
  const auto E=Bounds.BoxExtent;
  const FVector Axis=E.X<E.Y&&E.X<E.Z?FVector::ForwardVector:E.Y<E.Z?FVector::RightVector:FVector::UpVector;
  const FQuat Flat=FQuat::FindBetweenNormals(Axis,FVector::UpVector);
  const double Scale=9./FMath::Max(1.,double(E.GetMax()));
  Bread->SetWorldScale3D(FVector(Scale));Bread->SetWorldRotation(Flat);
  BreadOffset=Flat.RotateVector(Bounds.Origin*Scale);
  Update(Display,0,false,0);
 }
 // The first display ring is represented by the serving tray until sale.
 // No changes to stock or the original mesh transform are needed.
 void Update(AActor* Display,int Count,bool Active,double Progress){
  if(!Bread)return;
  if(!Display->IsHidden())Display->SetActorHiddenInGame(true);
  auto Phase=[Progress](double Start,double End){return FMath::SmoothStep(Start,End,Progress);};
  const double Grip=Phase(0,.14)-Phase(.67,.78);
  const double Travel=Phase(.28,.61);
  const double Height=Phase(.11,.38);
  const FVector Pick=Tray+FVector(0,0,3.3),Over=BagBase+FVector(0,0,3.3);
  const FVector Center=FMath::Lerp(Pick,Over,Travel)+FVector(0,0,Height*27);
  Bread->SetVisibility(Count>0);
  Bread->SetWorldLocation(Center-BreadOffset-FVector(0,0,Phase(.68,1)*27));
  const double Angle=28-5.8*Grip;
  const FVector Pivot=FMath::Lerp(Center,Pick+FVector(0,0,27),Phase(.76,.89))-FVector(0,0,27*Phase(.89,1))-FVector(0,26*FMath::Cos(FMath::DegreesToRadians(Angle)),0);
  for(int I=0;I<2;I++)Jaw[I]->SetWorldLocationAndRotation(Pivot,FRotator(0,I?-Angle:Angle,0));
  Bag->SetWorldScale3D(FVector(Active&&Progress>=1?.91:1.,1,1));
 }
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
