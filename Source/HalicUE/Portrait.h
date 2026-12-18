#pragma once
namespace Halic {
struct Portrait : Detail {
 struct Outfit {int Skin,Hair,Coat,Trim;};
 static FColor RGB(int C){return FColor(C>>16,(C>>8)&255,C&255);}
 static bool Kid(int I){return I==2||I==5||I==8;}
 static double Front(int I){return Kid(I)?14.25:12.65;}
 static double Lip(int I){return I>=12?60.:148.1;}
 void Person(int I){
  static const Outfit Looks[]={
   {0xd99768,0x342635,0xc85438,0xffe5ad},{0xf6bd8c,0x482a29,0x147d80,0xffcf64},
   {0xe8aa76,0x452b21,0xffb421,0x66b6cb},{0xb97852,0x291e27,0x754985,0xf4b776},
   {0xe1a073,0x4d3029,0x327269,0xe9e5c9},{0xf6bd93,0x773825,0xdf5d74,0xffecc1},
   {0xcd926b,0xbeb8a8,0x394c61,0xacc5c3},{0xf5b789,0x9f4525,0x317aaf,0xfbdfa3},
   {0xa96a4c,0x322125,0x4c984d,0xf7dd86},{0xb47751,0x322122,0x45628a,0xc3dbde},
   {0xd79868,0x38211a,0xe58c36,0xf7eaac},{0xf2b989,0xb16c32,0xac4760,0xeedcd9},
   {0xefb688,0x60452d,0x266996,0xf4cc94},{0xca8d60,0x422822,0xb64131,0xe9d7bc}};
  const auto L=Looks[I];
  FColor Skin=RGB(L.Skin),Hair=RGB(L.Hair),Coat=RGB(L.Coat),Trim=RGB(L.Trim);
  const FColor Gold(216,164,75),Ink(39,32,35),Ivory(249,238,219);
  const bool Child=Kid(I),Woman=I==1||I==3||I==5||I==7||I==10||I==11||I==12;
  const bool Cap=I==2||I==9;
  const double W=Woman?19.:21.,D=Front(I)-.65;
  const FVector P(0,0,Lip(I));
  auto O=[&](double X,double Y,double Z,double A,double B,double H,FColor C){Oval(P+FVector(X,Y,Z),{A,B,H},C);};
  auto Line=[&](FVector A,FVector B,double R,FColor C){Rod(P+A,P+B,R,C);};
  Lathe(P,Shade(Skin,.82),{{-18,7,7},{-9,6.5,6.6},{-2,7,7}});
  Lathe(P,Coat,{{-66,.1,.1},{-65,14,W},{-55,14,W},{-42,12,W*.86},{-27,15,W},{-18,13,W+1},{-13,10,14},{-12,7,8},{-12,.1,.1}});
  for(int S:{-1,1})O(0,S*(W-1),-17,9.2,9.2,9.7,Coat);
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
   Lathe(P,Trim,{{-21,13,14},{-16,15,17},{-12,13,14},{-11,10,10}});
   Line({10,-8,-14},{15,-5,-32},2.15,Trim);
  }
  // Taper the jaw below the cheekbones. Keep the lip plane shared with speech.
  Lathe(P,Skin,{{-6,.1,.1,4},{-5,6,6,4},{-3,9,9,2.1},{0,D-1.1,D*.88,1.1},
   {4,D,D,.35},{9,D+.2,D+.4},{14,D-.5,D},{19,D*.8,D*.81},{22,4,5},{23,.1,.1}},24);
  FColor Iris=I%3==0?RGB(0x44605d):RGB(0x714933);
  for(int S:{-1,1}){
   double Y=S*D*.42;
   O(0,S*D,5,2.4,1.8,3.6,Skin);
   O(.6,S*(D+1.2),5,1.4,.72,2.2,Shade(Skin,.74));
   if(Woman&&!Child)O(.8,S*(D+1),1.8,.7,.72,1.1,Gold);
   O(D-1.13,Y,6.55,1.47,2.75,1.49,Shade(Skin,.63));
   O(D-.92,Y,6.43,1.48,2.48,1.22,Ivory);
   O(D+.41,Y,6.46,.37,.93,.98,Iris);
   O(D+.73,Y,6.49,.22,.53,.66,Ink);
   O(D+.92,Y-.28,6.93,.10,.165,.165,FColor::White);
   Line({D+.38,Y-1.55*S,7.27},{D+.38,Y+.96*S,7.55},.19,Ink);
   Line({D+.38,Y+.96*S,7.55},{D-.2,Y+2.66*S,6.91},.18,Ink);
   Line({D+.14,Y-2.27*S,9.53},{D-.25,Y+.32*S,10.08},Woman?.39:.58,Shade(Hair,.8));
   Line({D-.25,Y+.32*S,10.08},{D-2.,Y+2.74*S,9.39},.39,Shade(Hair,.8));
   if(I==6||I==7){
    auto Rim=[&](int J){double T=UE_DOUBLE_PI*J/10.;return FVector(D+1.6,Y+4.1*FMath::Cos(T),6.44+3.22*FMath::Sin(T));};
    for(int J=0;J<20;J++)Line(Rim(J),Rim(J+1),.29,Ink);
    Line({D+1.6,Y+4*S,6.5},{0,S*D,6},.27,Ink);
    Line({D+1.6,0,6.5},{D+1.6,Y-4*S,6.5},.29,Ink);
   }
  }
  O(D-.04,0,5.29,1.25,1.28,3.6,Skin);
  O(D+.84,0,3.48,1.74,1.76,1.44,Shade(Skin,.97));
  for(int S:{-1,1})O(D+1.62,S*1.08,2.67,.48,.53,.24,Shade(Skin,.53));
  O(D-.12,0,-.31,.61,3.25,.75,Woman?RGB(0xad5450):RGB(0x974d41));
  O(D+.32,0,.04,.24,3.17,.25,RGB(0x562d2b));
  if(I==4||I==6){
   for(int S:{-1,1})Line({D+.5,0,1.63},{D-.39,5.*S,.94},.9,Hair);
   if(I==4)Lathe(P,Hair,{{-6.7,2,4,4},{-5,7.5,7.8,3.5},{-2,9.86,10.7,1.89},{-1.6,10,10.83,1.87}});
  }
  O(-5,0,12,D*.85,D+1,12,Hair);
  O(0,0,17,D+1,D+1,7.6,Hair);
  for(int S:{-1,1}){
   O(0,(D-.53)*S,11,5.3,2.35,6.2,Hair);
   if(I==1||I==7||I==11||I==12)O(-4,(D-.65)*S,5,7,3.9,I==7?19:12,Hair);
   if(I==5)O(-6,(D+2)*S,5,4.8,4.7,9,Hair);
  }
  if(I==3)O(-11,0,21,7,7.2,7,Hair);
  if(I==10)for(int K=0;K<7;K++)O(-14,4+K,11-4*K,4,4,4,Hair);
  if(Cap){
   O(0,0,18,D+1.6,D+1.6,8,Coat);
   O(11,0,13.1,10,12,.87,Shade(Coat,.84));
  }else for(int K=-5;K<=5;K++){
   double Y=K*2.05;
   O(7-Y*Y*.045,Y,18+1.1*FMath::Sin(K*.44+I),6.65,4.72,I==8?5.7:4.86,Shade(Hair,1.+.048*(K%3)));
  }
 }
};
}
