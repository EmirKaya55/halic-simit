#pragma once
namespace Halic {
struct Portrait : Detail {
 struct Outfit {int Skin,Hair,Coat,Trim;};
 static FColor RGB(int C){return FColor(C>>16,(C>>8)&255,C&255);}
 static bool Kid(int I){return I==2||I==5||I==8;}
 static double Front(int I){return Kid(I)?14.25:12.65;}
 static double Lip(int I){return I>=12?60.:148.1;}
 static Outfit Wardrobe(int I){
  static const Outfit Looks[]={
   {0xd99768,0x342635,0xc85438,0xffe5ad},{0xf6bd8c,0x482a29,0x147d80,0xffcf64},
   {0xe8aa76,0x452b21,0xffb421,0x66b6cb},{0xb97852,0x291e27,0x754985,0xf4b776},
   {0xe1a073,0x4d3029,0x327269,0xe9e5c9},{0xf6bd93,0x773825,0xdf5d74,0xffecc1},
   {0xcd926b,0xbeb8a8,0x394c61,0xacc5c3},{0xf5b789,0x9f4525,0x317aaf,0xfbdfa3},
   {0xa96a4c,0x322125,0x4c984d,0xf7dd86},{0xb47751,0x322122,0x45628a,0xc3dbde},
   {0xd79868,0x38211a,0xe58c36,0xf7eaac},{0xf2b989,0xb16c32,0xac4760,0xeedcd9},
   {0xefb688,0x60452d,0x266996,0xf4cc94},{0xca8d60,0x422822,0xb64131,0xe9d7bc}};
  return Looks[I];
 }
 void Limb(int I,int Index){
  const auto L=Wardrobe(I);
  int Side=Index>5?-1:1,Part=(Index-1)%5;
  auto Cloth=RGB(L.Coat),Skin=RGB(L.Skin);
  Cloth.A=160;Skin.A=120;
  const FColor Pants=I%3==1?FColor(45,55,69,160):FColor(56,68,84,160);
  const FVector Zero=FVector::ZeroVector;
  if(Part==0)Lathe(Zero,Pants,{{-113,7.3,7.3},{-98,7.9,7.7},{-91,7.3,7.4},{-85,8,7.8},{-36,10.7,9.6},{-5,11.7,9.5},{8,10,9}});
  if(Part==1)Lathe(Zero,Pants,{{-109,7.2,7.6},{-101,7.4,7.5},{-96,6.7,6.9},{-88,7.65,7.72},{-78,7.,6.8},{-44,8.3,7.2,-.94},{-20,7.9,7.5},{7,7.2,7.1}});
  if(Part==2){
   Lathe(Zero,FColor(199,193,173),{{0,.1,.1,5},{.1,14.7,7.6,5},{2.4,15.,7.86,5}});
   Lathe(Zero,I%2?Shade(Cloth,.47):FColor(67,48,38),{{2,14.9,7.6,5},{6,14.3,7.4,5},{9,12,7.1,3},{12,8,6.8},{14,7,6.4},{14,.1,.1}});
   for(int J=0;J<3;J++)Rod({8.+2*J,-3,11.-J*.87},{8.+2*J,3,11.-J*.87},.34,FColor(204,198,185));
  }
  if(Part==3)Lathe(Zero,Cloth,{{-113,5.9,5.8},{-103,6.25,6.37},{-94,6.8,6.6},{-87,6.31,6.2},{-73,6.9,6.53},{-40,7.48,7.2},{-16,7.45,6.95},{-8,7.,6.45},{-2,6.,5.6},{3,4.,3.9},{5,.1,.1}});
  if(Part==4){
   auto Sleeve=(I==4||I==8)?Skin:Cloth;
   Lathe(Zero,Sleeve,{{-78,4.89,4.22},{-72,5.2,4.65},{-67,4.8,4.66},{-59,5.45,4.9},{-28,6.2,5.59},{-9,6.24,5.68},{9,5.92,5.55}});
   Lathe(Zero,Skin,{{-103,3.61,2.3},{-92,4.31,2.7},{-80,3.4,3},{-75,3.7,3.1}});
   for(int J=0;J<4;J++)Oval({(J-1.5)*1.86,-.45*Side,-109.},{1.,1.48,11.-FMath::Abs(J-1.6)*1.9},Skin,7);
   Oval({3.72,-2.02*Side,-95},{1.53,1.63,10},Skin);
  }
 }
 void Person(int I){
  const auto L=Wardrobe(I);
  FColor Skin=RGB(L.Skin),Hair=RGB(L.Hair),Coat=RGB(L.Coat),Trim=RGB(L.Trim);
  Skin.A=120;Coat.A=160;Trim.A=160;Hair.A=200;
  const FColor Gold(216,164,75),Ink(39,32,35),Ivory(249,238,219);
  const bool Child=Kid(I),Woman=I==1||I==3||I==5||I==7||I==10||I==11||I==12;
  const bool Cap=I==2||I==9;
  const double W=Woman?19.:21.,D=Front(I)-.65;
  const FVector P(0,0,Lip(I));
  auto O=[&](double X,double Y,double Z,double A,double B,double H,FColor C){Oval(P+FVector(X,Y,Z),{A,B,H},C);};
  auto Line=[&](FVector A,FVector B,double R,FColor C){Rod(P+A,P+B,R,C);};
  Lathe(P,Shade(Skin,.82),{{-18,7,7},{-10,5.2,5.1,-1},{-4,5.6,5.1,-1},{1,5.9,5.7,-1}});
  Lathe(P,Coat,{{-66,.1,.1},{-65,14,W},{-55,14,W},{-42,12,W*.86},{-27,15,W},{-20,13,W+3},{-16,11.6,W+2},{-13,9.6,16},{-11,7,8},{-12,.1,.1}});
  for(int S:{-1,1})O(0,S*(W-2),-20.4,9.,9.3,6.35,Coat);
  Lathe(P,Shade(Coat,.87),{{-15,10,11},{-10,10,10},{-9,7,7}});
  if(I==1||I==3||I==5||I==9)Lathe(P,Coat,{{-87,20,28},{-86,21,28},{-63,15,21},{-45,13,17}});
  if(I==4||I==8){
   for(int K=0;K<5;K++){
    double Z=-51+K*6;
    Lathe(P,Trim,{{Z,14.7,W+.25},{Z+2.4,15.1,W+.25}});
   }
  }else{
   for(int S:{-1,1}){
    Face(P+FVector(10,10*S,-13),P+FVector(14,9*S,-21),P+FVector(15.6,3*S,-31),P+FVector(15.45,.1*S,-23),Shade(Coat,1.18),true);
    Line({14.,S*2.,-28},{14.,S*2.,-62},.34,Shade(Coat,.69));
    Line({12.,S*9.,-52},{8.,S*15.,-48},.72,Shade(Coat,.68));
   }
   for(int J=0;J<5;J++)O(J==0?15.1:13.8,0,-29-7*J,.86,.89,.89,Gold);
  }
  if(I==0||I==1||I==3||I==7||I==11||I==12){
   Lathe(P,Trim,{{-20,13.8,13},{-17,15,16},{-13,13,14},{-10,10,10},{-9,6,6}});
   Line({12,-7,-14},{16,-5,-23},1.85,Trim);
  }
  // Sample a continuous face surface rather than stacking separate primitive
  // meshes at the nose, jaw and cheeks. Keep the same mouth anchor for speech.
  const int FaceStart=Points.Num();
  const double EyeY=D*.41,EyeZ=7.23;
  auto Gaus=[](double U,double Radius){return FMath::Exp(-FMath::Square(U/Radius));};
  auto Relief=[&](double Y,double Z){
   const double Side=FMath::Abs(Y);
   double Cheek=.34*Gaus(Side-5.5,3.6)*Gaus(Z-4.,2.7);
   double Orbit=Gaus(Side-EyeY,2.9)*Gaus(Z-EyeZ,1.6);
   double Bridge=Gaus(Y,1.37)*Gaus(Z-5.7,3.1);
   double Tip=Gaus(Y,1.61)*Gaus(Z-3.51,1.17);
   double Brow=.40*Gaus(Side-4.3,3.3)*Gaus(Z-9.1,.87);
   return Cheek-.41*Orbit+Bridge*(Child?.88:1.34)+Tip*(Child?1.82:2.57)+Brow;
  };
  auto Ring=[&](double Z){
   const double Chin=FMath::Sqrt(FMath::Clamp((Z+6.25)/6.25,0.,1.));
   const double Brow=FMath::Max(0.,Z-10.);
   const double Skull=FMath::Sqrt(FMath::Max(.001,1.-FMath::Square(Brow/12.5)));
   double Width=D*(.813+.177*FMath::SmoothStep(-1.,9.,Z));
   if(Z<0)Width=D*.823*FMath::Pow(Chin,Woman?.8:.63);
   double X=D-.13+.29*Gaus(Z-6,5.)-.10*Gaus(Z-2,1.);
   double Shift=Z<0?4.4*(1.-Chin):0.;
   return FVector(X*Skull*(Z<0?FMath::Pow(Chin,.53):1.),Width*Skull,Shift);
  };
  auto SkinAt=[&](double Y,double Z){
   auto R=Ring(Z);
   return R.Z+R.X*FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(Y/FMath::Max(.02,R.Y))))+Relief(Y,Z);
  };
  constexpr int Segs=56,Layers=49;
  for(int K=0;K<=Layers;K++){
   double Z=-6.25+28.74*K/Layers;
   const auto R=Ring(Z);
   for(int J=0;J<Segs;J++){
    double A=UE_DOUBLE_PI*2*J/Segs,X=R.X*FMath::Cos(A)+R.Z,Y=R.Y*FMath::Sin(A);
    const double Blush=Gaus(FMath::Abs(Y)-5.9,3)*Gaus(Z-3.6,2.2);
    if(FMath::Cos(A)>0)X+=Relief(Y,Z);
    auto Tint=Shade(Skin,1.-.16*Gaus(Z+5.8,2.)-.043*Gaus(Z-6.9,1.4));
    Tint.G=uint8(Tint.G*(1.-.105*Blush));Tint.B=uint8(Tint.B*(1.-.09*Blush));Tint.A=120;
    Points.Add(P+FVector(X,Y,Z));Colors.Add(Tint);Normals.Add(FVector::UpVector);
   }
  }
  for(int K=0;K<=Layers;K++)for(int J=0;J<Segs;J++){
   int N=FaceStart+K*Segs+J,T=FaceStart+K*Segs+(J+1)%Segs;
   const FVector Side=Points[T]-Points[FaceStart+K*Segs+(J+Segs-1)%Segs];
   const FVector Vertical=Points[N+(K<Layers?Segs:0)]-Points[N-(K?Segs:0)];
   Normals[N]=K?FVector::CrossProduct(Side,Vertical).GetSafeNormal():-FVector::UpVector;
   if(K)Indices.Append({N-Segs,N,T,T,T-Segs,N-Segs});
  }
  FColor Iris=I%3==0?RGB(0x475a54):RGB(0x644132);
  for(int S:{-1,1}){
   double Y=S*EyeY;
   O(0,S*D,5,2.2,1.47,3.38,Skin);
   O(.59,S*(D+1.1),5,1.2,.60,2.03,Shade(Skin,.78));
   if(Woman&&!Child)O(.8,S*(D+1),1.8,.59,.61,.91,Gold);
   // Curved almond-shaped eye whites with separate lids, irises and catchlights.
   auto Lid=[&](double T,bool Top){
    double U=Y+S*T*2.14,Z=EyeZ+.14*T+(Top?.98:-.70)*(1.-T*T);
    return FVector(SkinAt(U,Z)+.23,U,Z);
   };
   for(int J=0;J<12;J++){
    double T=J/6.-1.,V=T+1./6;
    auto A=Lid(T,true),B=Lid(V,true),C=Lid(V,false),E=Lid(T,false);
    Face(P+A,P+B,P+C,P+E,FColor(230,217,198),true);
    Line(A,B,Woman?.15:.11,Ink);
    Line(E,C,.095,Shade(Skin,.75));
    auto Arch=[&](double Q){
     double U=Y+S*Q*2.64,Z=9.17+.65*(1.-Q*Q)-Q*.11;
     return FVector(SkinAt(U,Z)+.12,U,Z);
    };
    Line(Arch(T),Arch(V),(Woman?.32:.45)*(1.-.6*FMath::Abs(T)),Shade(Hair,.75));
   }
   const double EyeX=SkinAt(Y,EyeZ)+.62;
   O(EyeX,Y,EyeZ,.29,.81,.83,Iris);
   O(EyeX+.21,Y,EyeZ,.19,.44,.52,Ink);
   O(EyeX+.4,Y-.23,EyeZ+.31,.07,.14,.14,FColor::White);
   O(SkinAt(1.,2.73),S*1.,2.73,.19,.44,.20,Shade(Skin,.49));
   if(I==6||I==7){
    auto Rim=[&](int J){double T=UE_DOUBLE_PI*J/10.;return FVector(D+1.6,Y+4.1*FMath::Cos(T),6.44+3.22*FMath::Sin(T));};
    for(int J=0;J<20;J++)Line(Rim(J),Rim(J+1),.29,Ink);
    Line({D+1.6,Y+4*S,6.5},{0,S*D,6},.27,Ink);
    Line({D+1.6,0,6.5},{D+1.6,Y-4*S,6.5},.29,Ink);
   }
  }
  O(D-.12,0,-.31,.61,3.25,.75,Woman?RGB(0xad5450):RGB(0x974d41));
  O(D+.32,0,.04,.24,3.17,.25,RGB(0x562d2b));
  if(I==4||I==6){
   for(int S:{-1,1})Line({D+.5,0,1.63},{D-.39,5.*S,.94},.9,Hair);
   if(I==4)Lathe(P,Hair,{{-6.7,2,4,4},{-5,7.5,7.8,3.5},{-2,9.86,10.7,1.89},{-1.6,10,10.83,1.87}});
  }
  O(-5,0,12,D*.79,D+.35,11.6,Hair);

  for(int S:{-1,1}){
   O(0,(D-.53)*S,11,5.3,2.35,6.2,Hair);
   if(I==1||I==7||I==11||I==12)O(-4,(D-.65)*S,5,7,3.9,I==7?19:12,Hair);
   if(I==5)O(-6,(D+2)*S,5,4.8,4.7,9,Hair);
  }
  if(I==3)O(-11,0,21,7,7.2,7,Hair);
  if(I==10)for(int K=0;K<7;K++)O(-14,4+K,11-4*K,4,4,4,Hair);
  // A continuous hairline runs down past the ears at the sides and
  // around the nape. Vary height and highlight with the direction of hair.
  const int Root=Points.Num(),Bands=20,Locks=80;
  for(int K=0;K<=Bands;K++)for(int J=0;J<Locks;J++){
   const double T=K/double(Bands),A=J*2*UE_DOUBLE_PI/Locks;
   double F=FMath::Cos(A),Y=FMath::Sin(A);
   double Lift=FMath::SmoothStep(-.85,.83,F);
   double Border=1.7+Lift*12.7+1.2*FMath::Sin(3*A+I)+.42*FMath::Sin(8*A-I);
   double Curl=FMath::Sin(A*15+T*4+I)+.46*FMath::Cos(A*23-T*10);
   double Angle=FMath::Acos(FMath::Clamp((Border-10)/15.,-.99,.99))*(1.-T);
   double Radius=(D+1.04+.36*Curl+1.23*FMath::Sin(A*3+I)*T)*FMath::Sin(Angle);
   double Z=10+15.25*FMath::Cos(Angle)+.74*Curl*T*(1-T);
   if(K==0)Radius*=.80;
   Points.Add(P+FVector(F*Radius,Y*Radius+1.45*T*T,Z));
   Normals.Add(FVector(F*FMath::Sin(Angle),Y*FMath::Sin(Angle),FMath::Cos(Angle)));
   Colors.Add(Shade(Hair,.94+.12*Curl+.14*T));
   if(K){
    int N=Root+K*Locks+J,B=Root+K*Locks+(J+1)%Locks;
    Indices.Append({N-Locks,N,B,B,B-Locks,N-Locks});
   }
  }
  if(Cap){
   O(0,0,18,D+1.6,D+1.6,8,Coat);
   O(11,0,13.1,10,12,.87,Shade(Coat,.84));
  }
  const double Scale=HeadScale(I);
  for(int K=FaceStart;K<Points.Num();K++)Points[K]=P+(Points[K]-P)*Scale;
 }
 static double HeadScale(int I){return Kid(I)?.922:(I%3==0?.845:.806);}
};
}
