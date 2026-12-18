#pragma once
// All dimensions are centimetres. Soft normals on turned surfaces keep the
// existing vertex-colour material usable without a per-character texture.
namespace Halic {
struct Detail : PropMesh {
 static FColor Shade(FColor C,double S){
  auto V=[&](int A){return uint8(FMath::Clamp(int(A*S),0,255));};
  return {V(C.R),V(C.G),V(C.B),C.A};
 }
 struct Slice {double Z,X,Y,Shift=0;};
 void Lathe(FVector P,FColor Dye,std::initializer_list<Slice> Rows,int N=16){
  const auto* R=Rows.begin();
  const int Count=int(Rows.size()),Base=Points.Num();
  for(int K=0;K<Count;K++){
   auto A=R[FMath::Max(0,K-1)],B=R[FMath::Min(Count-1,K+1)];
   for(int I=0;I<N;I++){
    double T=2*UE_DOUBLE_PI*I/N,C=FMath::Cos(T),S=FMath::Sin(T);
    Points.Add(P+FVector(R[K].Shift+R[K].X*C,R[K].Y*S,R[K].Z));
    FVector Tangent(-R[K].X*S,R[K].Y*C,0);
    FVector Up(B.Shift-A.Shift+(B.X-A.X)*C,(B.Y-A.Y)*S,B.Z-A.Z);
    Normals.Add(FVector::CrossProduct(Tangent,Up).GetSafeNormal());
    Colors.Add(Dye);
    if(K){
     int J=Base+K*N+I,L=Base+K*N+(I+1)%N;
     Indices.Append({J-N,J,L,L,L-N,J-N});
    }
   }
  }
 }
 void Oval(FVector P,FVector R,FColor C,int N=10){
  Lathe(P,C,{{-R.Z,.01,.01},{-.84*R.Z,.54*R.X,.54*R.Y},{-.45*R.Z,.9*R.X,.9*R.Y},
   {0,R.X,R.Y},{.45*R.Z,.9*R.X,.9*R.Y},{.84*R.Z,.54*R.X,.54*R.Y},{R.Z,.01,.01}},N);
 }
 void Rod(FVector A,FVector B,double Radius,FColor C,int N=7){
  FVector U,V;(B-A).GetSafeNormal().FindBestAxisVectors(U,V);
  auto At=[&](int I){double T=I*2*UE_DOUBLE_PI/N;return (U*FMath::Cos(T)+V*FMath::Sin(T))*Radius;};
  for(int I=0;I<N;I++)Face(A+At(I),B+At(I),B+At(I+1),A+At(I+1),C);
 }
};
}
