// World coordinates in centimetres. The islet occupies the gap between lines 0 and 1.
static FVector Maiden(){return {-2994,2050,0};}
static FVector Galata(){return {-7000,8620,0};}
void BuildSkyline(){
 const FColor Limestone(199,177,145),Sand(226,204,163),Brick(157,114,83),Slate(54,65,80),Iron(34,40,49),Glass(32,55,67),Gold(235,181,80),Cream(249,230,191),Tile(173,68,42),Red(201,23,37);
 FRandomStream Rand(1923);
 Shape M;
 auto Tint=[&](FColor C,int V){
  int L=Rand.RandRange(-V,V);
  return FColor(FMath::Clamp(C.R+L,0,255),FMath::Clamp(C.G+L,0,255),FMath::Clamp(C.B+L,0,255));
 };
 auto Ring=[](double A,double R,double Z){return FVector(R*FMath::Cos(A),R*FMath::Sin(A),Z);};
 auto Course=[&](double Z,double H,double R,double Top,FColor C,int N=48,int Noise=0,double Offset=0.){
  for(int I=0;I<N;++I){
   double A=(I+Offset)*2*UE_DOUBLE_PI/N,B=A+2*UE_DOUBLE_PI/N;
   M.Face(Ring(A,R,Z),Ring(B,R,Z),Ring(B,Top,Z+H),Ring(A,Top,Z+H),Noise?Tint(C,Noise):C);
  }
 };
 auto Rim=[&](double Z,double R,double W,double H,FColor C){
  Course(Z,H*.3,R,R+W,C);Course(Z+H*.3,H*.58,R+W,R+W,C);
  Course(Z+H*.88,H*.12,R+W,R,C);
 };
 auto Radial=[&](double A,double R,double Z,double D,double W,double H,FColor C){
  M.Block(Ring(A,R,Z),{D,W,H},C,FMath::RadiansToDegrees(A));
 };
 auto Railing=[&](double Z,double R,int N,double H){
  for(int I=0;I<N;I++)Radial(2*UE_DOUBLE_PI*I/N,R,Z+H*.5,7,7,H,Iron);
  for(double T:{.15,1.})Rim(Z+H*T,R-6,11,9,Iron);
 };
 auto Arch=[&](double A,double R,double Z,double W,double H){
  auto P=[&](double U,double V,double D){return Ring(A,R+D,Z+V)+Ring(A+UE_DOUBLE_PI*.5,U,0);};
  Radial(A,R+5,Z+H*.5,16,2*W,H,Glass);
  for(int S:{-1,1})M.Block(P((W+10)*S,H*.5,15),{32,22,H},Sand,FMath::RadiansToDegrees(A));
  for(int J=0;J<12;J++){
   auto Arc=[&](int K,double Radius,double Depth){double T=K*UE_DOUBLE_PI/12;return P(Radius*FMath::Cos(T),H+Radius*FMath::Sin(T),Depth);};
   M.Face(P(0,H,13),Arc(J,W,13),Arc(J+1,W,13),P(0,H,13),Glass,true);
   M.Face(Arc(J,W,26),Arc(J,W+25,26),Arc(J+1,W+25,26),Arc(J+1,W,26),J%2?Brick:Sand,true);
  }
  Radial(A,R+19,Z+(H+W)*.5,9,7,H+W,Iron);
  Radial(A,R+18,Z+H,8,2*W,8,Iron);
  Radial(A,R+14,Z,43,2*W+57,17,Sand);
 };
 // Galata: staggered masonry, slit windows, arcaded gallery and ribbed lead cap.
 Course(30,235,686,615,Limestone);
 for(int I=0;I<92;I++)Course(265+I*34,34,615,615,I%4?Limestone:FColor(190,167,135),60,21,(I%2)*.5);
 for(int I=0;I<6;I++){
  for(int J=0;J<12;J++){
   double A=(J+.5*(I%2))*UE_DOUBLE_PI/6;
   if(!I&&J==9){Arch(A,615,278,99,245);continue;}
   if((J+I)%3==0&&I<4)continue;
   Arch(A,615,621+I*348,31,89);
  }
 }
 for(double Z:{252.,1170.,2470.,2530.,3020.,3090.})Rim(Z,610,42,57,Sand);
 for(int I=0;I<16;I++){
  double A=I*UE_DOUBLE_PI/8;
  Arch(A,615,2620,79,247);
  Radial(A+UE_DOUBLE_PI/16,626,2820,44,38,397,Limestone);
  Radial(A+UE_DOUBLE_PI/16,643,3010,66,67,49,Sand);
 }
 for(int I=0;I<48;I++)Radial(I*UE_DOUBLE_PI/24,642,3074,107,33,121,Brick);
 Rim(3112,612,107,71,Sand);Railing(3180,694,96,112);
 Course(3388,75,615,639,Sand);Course(3463,24,639,0,Slate);
 for(int I=0;I<20;I++)Arch(I*UE_DOUBLE_PI/10,615,3204,40,108);
 Course(3480,1550,651,15,Slate,64,8);
 for(int I=0;I<32;I++){
  double A=I*UE_DOUBLE_PI/16;
  M.Face(Ring(A,659,3480),Ring(A+.014,659,3480),Ring(A+.014,24,5028),Ring(A,24,5028),Iron,true);
 }
 Course(5028,55,24,44,Gold);Course(5083,54,44,10,Gold);Course(5137,119,10,1,Gold);
 auto* Tower=NewMesh(true);M.Build(Tower,Material);Tower->SetWorldLocation(Galata());
 auto* Wall=Halic::ServingStation::Part<UBoxComponent>(Root);
 Wall->SetWorldLocation(Galata()+FVector(0,0,640));Wall->SetBoxExtent({570,570,625});
 Wall->SetCollisionResponseToAllChannels(ECR_Ignore);Wall->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 M=Shape{};
 // Kız Kulesi. Circular quay, red-tiled annexes, timber bands and lantern.
 Course(-62,151,639,612,Slate,48,18);Course(89,17,612,626,Cream);Course(106,1,626,0,Limestone);
 for(int I=0;I<48;I++){
  double A=I*UE_DOUBLE_PI/24;
  Radial(A,613,104,25,78,24,Iron);
  if(!(I%3))Radial(A,602,137,17,16,64,Iron);
 }
 M.Block({0,0,271},{830,535,330},Cream);
 auto Roof=[&](double X,double Y,double Z,double A,double B,double H){
  for(int S:{-1,1}){
   for(int I=0;I<28;I++){
    double U=I/14.-1,V=(I+1)/14.-1;
    M.Face({X+A*U,Y+S*B,Z},{X+A*V,Y+S*B,Z},{X+A*.63*V,Y,Z+H},{X+A*.63*U,Y,Z+H},Tint(Tile,17),true);
   }
   M.Face({X+S*A,Y-B,Z},{X+S*A,Y+B,Z},{X+S*A*.63,Y,Z+H},{X+S*A*.63,Y,Z+H},Tile,true);
  }
  M.Block({X,Y,Z+H},{A*1.29,14,16},Brick);
 };
 Roof(0,0,436,459,295,135);
 M.Block({-45,-319,225},{664,182,236},Sand);
 Roof(-45,-319,343,360,134,94);
 for(int I=-3;I<=3;I++){
  M.Block({-45.+I*88,-412,218},{47,10,116},Glass);
  M.Block({-45.+I*88,-419,218},{4,5,116},Cream);
  M.Block({-45.+I*88,-419,247},{47,5,6},Cream);
 }
 for(int S:{-1,1})for(int I=-2;I<=2;I++){
  M.Block({S*416.,I*90.,267},{8,48,126},Glass);
  M.Block({S*422.,I*90.,267},{6,4,126},Sand);
 }
 // Keep the lantern and spire concentric above the square keep.
 int KeepStart=M.Points.Num();
 M.Block({0,0,677},{340,340,532},Limestone);
 for(double Z:{578.,703.,827.,915.})M.Block({0,0,Z},{356,356,17},Brick);
 for(int J=0;J<4;J++){
  double A=J*UE_DOUBLE_PI/2;
  Radial(A,176,755,10,32,83,Glass);
  for(int S:{-1,1}){
   M.Block(Ring(A,170,762)+Ring(A+UE_DOUBLE_PI*.5,S*120,0),{13,13,335},Brick);
   M.Block(Ring(A,174,1020)+Ring(A+UE_DOUBLE_PI*.5,S*82,0),{20,54,100},Glass,J*90);
  }
 }
 M.Block({0,0,937},{424,424,29},Cream);M.Block({0,0,1027},{335,335,160},Sand);
 for(int J=0;J<4;J++){
  double A=J*UE_DOUBLE_PI/2;
  Radial(A,203,1023,9,414,10,Iron);
  for(int K=-7;K<=7;K++)M.Block(Ring(A,203,984)+Ring(A+UE_DOUBLE_PI*.5,K*28,0),{5,5,79},Iron);
 }
 Course(1107,0,0,247,Slate);Course(1107,33,247,203,Slate);Course(1140,48,203,189,Slate,32,7);
 Course(1188,79,189,124,Slate,32,8);Course(1267,90,124,90,Slate);Rim(1357,89,30,19,Iron);
 Railing(1373,104,24,47);Course(1376,2,95,0,Slate);
 Course(1378,430,9,5,Iron,12);Course(1808,32,14,1,Gold,12);
 // Cloth, crescent and five-point star follow the same folds.
 auto Flag=[](double X,double Z,double D){return FVector(X,14*FMath::Sin(X*.049)+D,Z-X*.13);};
 for(int J=0;J<24;J++)M.Face(Flag(J*10,1745,0),Flag(J*10,1585,0),Flag(J*10+10,1585,0),Flag(J*10+10,1745,0),Red,true);
 for(int Side:{-1,1}){
  auto Moon=[&](int I,bool Inner){
   double A=(Inner?1.31:.89)+(2*UE_DOUBLE_PI-2*(Inner?1.31:.89))*I/30;
   return Flag((Inner?104:87)+(Inner?32:40)*FMath::Cos(A),1665+(Inner?32:40)*FMath::Sin(A),Side*2.);
  };
  for(int J=0;J<30;J++)M.Face(Moon(J,false),Moon(J+1,false),Moon(J+1,true),Moon(J,true),Cream,true);
  auto Star=[&](int I){double A=I*UE_DOUBLE_PI/5;return Flag(147+(I%2?9:23)*FMath::Cos(A),1665+(I%2?9:23)*FMath::Sin(A),Side*2.);};
  for(int J=0;J<10;J++)M.Face(Flag(147,1665,Side*2.),Star(J),Star(J+1),Flag(147,1665,Side*2.),Cream,true);
 }
 for(int I=KeepStart;I<M.Points.Num();I++)M.Points[I]+=FVector(-96,21,0);
 auto* Island=NewMesh(true);M.Build(Island,Material);Island->SetWorldLocationAndRotation(Maiden(),FRotator(0,-26,0));
}
