// Wildlife follows the replicated 54 second city loop. All dimensions are cm.
struct FQuayWildlife {
 using Shop=Halic::Shop;
 using Mesh=UProceduralMeshComponent;
 static constexpr double Tau=2*UE_DOUBLE_PI;
 inline static const FColor Ink{32,29,36},Milk{251,239,214},Rose{228,131,127},Sun{247,165,47};
 struct Shape:Halic::PropMesh {
  void Oval(FVector Mid,FVector R,FColor Tint,double Pitch=0){
   const FRotator Rot(Pitch,0,0);
   auto P=[&](int I,int J){
    const double A=I*UE_DOUBLE_PI/4,B=(J-2)*UE_DOUBLE_PI/4;
    return Mid+Rot.RotateVector(R*FVector(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B)));
   };
   for(int I=0;I<8;I++)for(int J=0;J<4;J++){
    const auto A=P(I,J),B=P(I+1,J),C=P(I+1,J+1),D=P(I,J+1);
    if(!J)Face(A,C,D,D,Tint);else Face(A,B,C,D,Tint);
   }
  }
  void Cone(FVector A,FVector B,double R,double End,FColor Tint){
   FVector Y,Z;(B-A).GetSafeNormal().FindBestAxisVectors(Y,Z);
   if((Y^Z).Dot(B-A)<0)Z=-Z;
   auto V=[&](int I){return Y*FMath::Cos(I*UE_DOUBLE_PI/3)+Z*FMath::Sin(I*UE_DOUBLE_PI/3);};
   for(int I=0;I<6;I++){
    auto U=V(I),W=V(I+1);
    Face(A+U*R,A+W*R,B+W*End,B+U*End,Tint);
    Face(B,B+U*End,B+W*End,B,Tint);
   }
  }
 };
 struct Animal {
  Mesh *Body=nullptr,*Head=nullptr,*Tail=nullptr,*Feet[4]{},*Wings[2]{};
  FVector2D Center;
  double Radius=0,Scale=1,Phase=0;
  int Kind=0,Id=0;
 };
 TArray<Animal> Flock;
 Mesh* Make(Shop& G,const Shape& S){
  auto* M=Halic::ServingStation::Part<Mesh>(G.Station.Bread->GetOwner());
  S.Build(M,G.Station.Bread->GetMaterial(0));
  return M;
 }
 void Pet(Shop& G,Animal& A,int Style){
  const bool Dog=A.Kind==1;
  const FColor Coats[]={{222,124,51},{60,67,78},{243,214,174},{183,120,67},{236,199,139}};
  const FColor Fur=Coats[Style],Dark=Style==1?Ink:FColor(Fur.R*.62,Fur.G*.54,Fur.B*.49);
  Shape B,H,T;
  B.Oval({0,0,0},{23,9,10},Fur);
  B.Oval({-13,0,0},{10,9.4,10.5},Fur);
  B.Oval({14,0,1},{10,10,12},Fur);
  B.Oval({18,0,5},{7,8.6,11},Milk,-15);
  B.Oval({17,0,10},{8.2,8.4,7},Fur);
  if(Dog){
   B.Oval({17,0,10},{9,9,3},Style==3?FColor(36,134,146):FColor(185,46,46));
   B.Oval({26,0,8},{1,2,2.3},Sun);
   B.Oval({-6,0,5},{13,8.8,6},Dark);
  }else{
   // Trace the same facets as the back rather than adding raised bands.
   auto Stripe=[](int I,int J){
    const double A=I*UE_DOUBLE_PI/4,Beta=J*UE_DOUBLE_PI/4;
    return FVector(23.16*FMath::Cos(A)*FMath::Cos(Beta),9.12*FMath::Sin(A)*FMath::Cos(Beta),10.12*FMath::Sin(Beta));
   };
   for(int I=1;I<=6;I++)for(int J=0;J<2;J++){
    if(I==3||I==4)continue;
    auto P=Stripe(I,J),Q=Stripe(I+1,J),R=Stripe(I+1,J+1),V=Stripe(I,J+1);
    for(double K:{.27,.73}){
     B.Face(FMath::Lerp(P,Q,K-.04),FMath::Lerp(P,Q,K+.04),FMath::Lerp(V,R,K+.1),FMath::Lerp(V,R,K-.1),Dark,true);
    }
   }
  }
  H.Oval({0,0,0},{10,11,10},Fur);
  for(int S:{-1,1}){
   if(Dog){
    H.Oval({-2,9.6*S,-.5},{5,3.8,9},Dark,-16);
    if(S>0)H.Oval({7.1,5.,2},{2.4,4.8,5},Dark);
   }else{
    H.Cone({-1,6.*S,5},{-.5,10.*S,15},5.5,.48,Fur);
    H.Face({3.6,4.*S,7},{3.5,10.*S,6},{1,9.7*S,13.6},{1,9.7*S,13.6},Rose,true);
    for(int J=-1;J<=1;J++)H.Cone({9,4.*S,-3.+J},{10,15.*S,-3.+J*2},.2,.08,Milk);
   }
   H.Oval({8.4,4.7*S,1.5},{1.5,1.8,2.1},Dog?Ink:FColor(137,192,104));
   H.Oval({9.6,4.7*S,1.5},{.65,.8,1.55},Ink);
   H.Oval({10.15,4.5*S,2.25},{.25,.45,.46},Milk);
   H.Oval({Dog?10.:8.5,2.3*S,-3},{Dog?6.:3.4,3.6,3.6},Milk);
  }
  H.Oval({Dog?15.2:11.5,0,-1.7},{Dog?2.3:1.1,Dog?3.:1.65,1.45},Dog?Ink:Rose);
  if(Dog)H.Oval({12,0,-6.8},{2,2.3,3.3},Rose,-22);
  A.Body=Make(G,B);A.Head=Make(G,H);
  FVector Prev(0,0,0);
  for(int J=1;J<=7;J++){
   FVector P(-4.*J,0,Dog?J*1.7:11.*(1-FMath::Cos(J*.48)));
   T.Cone(Prev,P,3.4-J*.18,3.22-J*.18,J>=6?Milk:!Dog&&J%2?Dark:Fur);
   Prev=P;
  }
  T.Oval(Prev,{2,2,2},Milk);A.Tail=Make(G,T);
  for(int J=0;J<4;J++){
   Shape L;
   double Knee=J<2?-2.:3.;
   L.Oval({0,0,-4},{4.7,3.9,7},Fur);
   L.Cone({0,0,-4},{Knee,0,-12},3.8,2.6,Fur);
   L.Cone({Knee,0,-12},{0,0,-22},2.7,2.1,Fur);
   L.Oval({1.5,0,-22},{4.2,3,2.5},Milk);
   A.Feet[J]=Make(G,L);
  }
 }
 void Bird(Shop& G,Animal& A,int Style){
  const bool Gull=A.Kind==3;
  const FColor Feather=Gull?FColor(244,248,251):Style%2?FColor(125,143,163):FColor(167,173,183);
  const FColor Wing=Gull?FColor(174,194,207):FColor(92,105,129);
  Shape B,H;
  B.Oval({0,0,0},{14,6.5,7},Feather,Gull?0:18);
  B.Oval({7,0,3},{6,6.1,7},Gull?Feather:FColor(50,123,118));
  B.Oval({-13,0,-1},{9,5.5,1.8},Gull?Milk:Ink,8);
  H.Oval({0,0,0},{5.8,5.4,5.4},Gull?Feather:FColor(61,76,100));
  H.Cone({4,0,-.6},{Gull?14.:9.,0,-1.7},2.,.45,Gull?Sun:Ink);
  for(int S:{-1,1}){
   H.Oval({2.6,4.3*S,.9},{1.28,.94,1.27},Gull?Ink:Sun);
   H.Oval({2.8,4.9*S,1},{.78,.63,.83},Ink);
   if(Gull){
    Shape W;
    auto V=[&](double X,double Y,double Z){return FVector(X,Y*S,Z);};
    W.Face(V(-9,0,0),V(8,0,0),V(12,28,6),V(-6,32,5),Wing,true);
    W.Face(V(-6,32,5),V(12,28,6),V(4,49,4),V(-9,48,3),Wing,true);
    for(int K=0;K<6;K++){
     const double X=5.-K*2.4;
     W.Face(V(X,46,3.3),V(X-3,46,3),V(X-10,64-K*2.,0),V(X-8,65-K*2.,0),Ink,true);
    }
    A.Wings[(S+1)/2]=Make(G,W);
    Shape L;L.Cone({0,0,0},{0,0,-9},1.,.75,Sun);L.Oval({2,0,-9},{3,1.6,.64},Sun);
    A.Feet[(S+1)/2]=Make(G,L);A.Feet[(S+1)/2]->SetVisibility(false);
   }else{
    B.Oval({-3,4.5*S,1},{12,3.3,5.6},Wing,14);
    for(int K=0;K<2;K++)B.Oval({-5.-K*3,7.*S,1.-K},{1.1,.8,4},Ink,25);
    Shape L;
    L.Cone({0,0,0},{0,0,-8},.94,.68,Rose);
    for(int K=-1;K<=1;K++)L.Cone({0,0,-8},{3,K*1.5,-8},.59,.25,Rose);
    A.Feet[(S+1)/2]=Make(G,L);
   }
  }
  A.Body=Make(G,B);A.Head=Make(G,H);
 }
 bool Clear(Shop& G,Animal& A,APlayerController* PC){
  FCollisionQueryParams Q(SCENE_QUERY_STAT(QuayPath),false,PC->GetPawn());
  for(auto& Part:G.CartParts)if(Part.IsValid())Q.AddIgnoredActor(Part.Get());
  for(auto* R:G.Runner)Q.AddIgnoredActor(R);
  for(int I=0;I<40;I++){
   const double T=Tau*I/40;
   FVector P(A.Center+A.Radius*FVector2D(FMath::Cos(T),FMath::Sin(T)),Shop::WalkZ);
   if(FVector::Dist2D(P,FVector(-5800,Halic::Cart,0))<315)return false;
   FHitResult Hit;
   if(!G.World->LineTraceSingleByChannel(Hit,P+FVector(0,0,85),P-FVector(0,0,12),ECC_Pawn,Q)||
      FMath::Abs(Hit.ImpactPoint.Z-P.Z)>2||Hit.ImpactNormal.Z<.9)return false;
   if(G.World->OverlapBlockingTestByChannel(P+FVector(0,0,40),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(26),Q))return false;
  }
  return true;
 }
 void Init(Shop& G,APlayerController* PC){
  const FVector2D Sites[]={{-5260,-3660},{-6200,-2750},{-4690,-4470},{-5200,-2580},{-5650,-4740},
    {-6150,-4150},{-6180,-4260},{-6280,-4100},{-5380,-3140},{-5230,-3090},{-5340,-3010}};
  for(int I=0;I<16;I++){
   Animal A;A.Id=I;
   A.Kind=I<3?0:I<5?1:I<11?2:3;
   A.Scale=A.Kind==0?.92+.06*I:A.Kind==1?1.48+.12*(I-3):A.Kind==2?.82:1.18;
   A.Phase=I*2.401+3.;
   if(A.Kind==3){
    A.Center={-5620.+(I-11)*230,-3000.+(I-11)*265};
    A.Radius=1520.+(I-11)*205;
   }else{
    bool Found=false;
    for(int J=0;J<48&&!Found;J++){
     const double Angle=J*2.4,Range=175.*FMath::Sqrt(double(J));
     A.Center=Sites[I]+Range*FVector2D(FMath::Cos(Angle),FMath::Sin(Angle));
     A.Radius=(A.Kind==0?208.:A.Kind==1?366.:61.)*(J<12?1.:.72);
     Found=Clear(G,A,PC);
    }
    if(!Found)continue;
   }
   if(A.Kind<2)Pet(G,A,I);else Bird(G,A,I);
   Flock.Add(A);
  }
  BuildTreats(G);Move(G);
 }
 Mesh *Sleeve=nullptr,*Snack=nullptr,*Palm=nullptr,*Love=nullptr,*Crumbs[8]{};
 void BuildTreats(Shop& G){
  Shape Ring,Hand,Heart;
  for(int I=0;I<24;I++){
   const double Angle=I*Tau/24;
   const FVector P(8*FMath::Cos(Angle),8*FMath::Sin(Angle),0);
   Ring.Oval(P,{2.6,2.6,2.3},I%2?FColor(197,99,38):FColor(217,130,56));
   Ring.Oval(P+FVector(0,0,2.2),{.36,.64,.24},Milk);
  }
  Snack=Make(G,Ring);
  for(auto& M:Crumbs){
   Shape Bit;Bit.Oval({0,0,0},{3.8,2.7,2.5},{203,112,45});Bit.Oval({1,0,1.1},{2.8,2,1.6},Milk);M=Make(G,Bit);
  }
  const FColor Skin(227,169,125),Red(240,58,93);
  Hand.Oval({0,0,0},{6,4.4,2.15},Skin);
  for(int I=0;I<4;I++)Hand.Oval({6.,I*2.-3,0},{5.-FMath::Abs(I-1.5),1.05,1.18},Skin);
  Hand.Oval({1,-4,0},{4.1,1.9,1.6},Skin);
  Shape Arm;
  Arm.Cone({0,0,0},{40,0,0},7,4.3,{44,104,116});
  Arm.Cone({37,0,0},{41,0,0},4.6,4.4,{28,66,78});
  Sleeve=Make(G,Arm);
  Palm=Make(G,Hand);
  for(int S:{-1,1})Heart.Oval({0,2.7*S,2},{2.4,3.7,3.8},Red);
  Heart.Cone({0,0,1},{0,0,-6},5.7,.3,Red);
  Love=Make(G,Heart);
 }
 void AnimateTreat(Shop& G,double Age){
  const auto& Event=G.Treat;
  const int Mode=G.Visiting()?Event.Mode:0;
  const bool Toss=Mode==12,Feed=Toss||Mode==11;
  const double Land=Toss?.84:.42,Bite=Toss?2.55:1.04;
  Snack->SetVisibility(Feed&&Age<Bite);
  if(Feed&&Age<Bite){
   double T=FMath::Clamp(Age/Land,0.,1.);
   FVector P=FMath::Lerp(Event.Source(),Event.Food(),T);
   P.Z+=(Toss?455:55)*T*(1-T);
   Snack->SetWorldLocationAndRotation(P,FRotator(0,360*T,Toss?360*T:0));
  }
  for(int J=0;J<8;J++){
   const bool Show=Feed&&Age>=Bite&&Age<Bite+(J+1)*(Toss?.235:.21);
   Crumbs[J]->SetVisibility(Show);
   if(Show){
    const double A=J*Tau/8;
    Crumbs[J]->SetWorldLocationAndRotation(Event.Food()+FVector(FMath::Cos(A),FMath::Sin(A),0)*(Toss?13.:6.),FRotator(0,J*45,0));
   }
  }
  const bool Stroke=Mode==10&&Event.Player==G.LocalSlot;
  Sleeve->SetVisibility(Stroke);Palm->SetVisibility(Stroke);Love->SetVisibility(Mode==10&&Age>.25);
  if(Mode==10){
   const auto Pet=G.PetAt[Event.Target];
   const double Scale=Event.Target<3?1.:1.6;
   const FRotator Facing(0,Event.Yaw,0);
   const double Mix=FMath::SmoothStep(0.,.38,Age)*(1-FMath::SmoothStep(1.75,2.2,Age));
   const FVector Top=Pet+Facing.RotateVector(FVector(16+7*FMath::Sin(Age*9),0,30)*Scale);
   if(Stroke){
    auto* PC=G.World->GetFirstPlayerController();
    FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
    const FVector Start=Eye+View.RotateVector(FVector(6,24,-32));
    const FVector End=FMath::Lerp(Start+View.Vector()*10,Top,Mix);
    const FVector Wrist=End-FRotator(0,Event.Yaw+180,0).Vector()*4;
    Sleeve->SetWorldTransform(FTransform((Wrist-Start).Rotation(),Start,FVector((Wrist-Start).Size()/40,1,1)));
    Palm->SetWorldLocationAndRotation(End,FRotator(-9,Event.Yaw+180,4));
   }
   Love->SetWorldLocationAndRotation(Pet+Facing.RotateVector(FVector(0,20,39*Scale+Age*11)),FRotator(38,Event.Yaw,0));
   Love->SetWorldScale3D(FVector(Mix*(1+.13*FMath::Sin(10*Age))));
  }
 }
 void Move(Shop& G){
  const double Seconds=G.City.IsValid()?G.City->GetCurrentTime().AsSeconds():G.Clock;
  const double Age=FMath::Max(0.,G.Clock-G.VisitStart);
  const auto& Event=G.Treat;
  for(auto& A:Flock){
   const bool Petting=G.Visiting()&&Event.Target==A.Id;
   const double Delay=A.Id<5?G.Delays[A.Id]-(Petting?Event.Length()-Age:0.):0.;
   const double U=(Seconds-Delay)*Tau/54.;
   const double Ease=Petting?FMath::SmoothStep(0.,.36,Age)*(1.-FMath::SmoothStep(Event.Length()-.45,Event.Length(),Age)):0.;
   const double Eat=Event.Mode==11?Ease*FMath::SmoothStep(.3,.85,Age):0.;
   const bool Gull=A.Kind==3,Pigeon=A.Kind==2,Dog=A.Kind==1;
   const double D=FMath::Sin(A.Phase)<0?-1.:1.;
   const double Q=U*(Gull?2:Pigeon?2:1)+A.Phase;
   const double Pulse=Q*(Pigeon?5.:3.);
   const double Run=Gull?1.:1.-FMath::Cos(Pulse);
   const double Angle=D*(Gull?Q:Q-FMath::Sin(Pulse)/(Pigeon?5.:3.));
   const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
   FVector P(A.Center+A.Radius*FVector2D(C,S),Shop::WalkZ);
   FVector2D Offset=FVector2D(P)-FVector2D(-5800,Halic::Cart)-G.CartOffset;
   if(!Gull&&Offset.Size()<312)P+=FVector(Offset.GetSafeNormal(),0)*(312-Offset.Size());
   const double Step=Angle*D*FMath::RoundToDouble(Tau*A.Radius/(A.Scale*(Pigeon?16.:38.)));
   const double Motion=FMath::Min(1.,Run*1.7)*(1-Ease);
   const double Beat=U*146+A.Phase;
   const double Flap=FMath::SmoothStep(-.1,.65,FMath::Cos(5*Q));
   const double Bob=Gull?0.:Motion*FMath::Square(FMath::Sin(Step))*.95;
   if(Gull)P.Z=670+780*FMath::SmoothStep(2350.,4300.,-P.Y)+65*FMath::Sin(Q*2)+16*(A.Phase-29)+Flap*3*FMath::Sin(Beat);
   FRotator Base(Gull?4*FMath::Cos(Q*2)-D*C*25*FMath::SmoothStep(2350.,3150.,-P.Y)*(1-FMath::SmoothStep(3350.,4300.,-P.Y)):0,FMath::RadiansToDegrees(Angle)+90*D,Gull?12*D:0);
   if(A.Id<5){
    Base.Yaw+=FRotator::NormalizeAxis(Event.Yaw-Base.Yaw)*Ease;
    G.PetAt[A.Id]=P+FVector(0,0,25*A.Scale);
   }
   double Landing=0,Pecking=0;
   if(Gull&&G.Visiting()&&Event.Mode==12&&A.Id<=12){
    const double Side=A.Id==11?1.:-1.;
    const double T=Age-(Side<0?.22:0.);
    Landing=FMath::SmoothStep(.15,2.3,T)*(1-FMath::SmoothStep(4.48,6.7,T));
    Pecking=FMath::SmoothStep(2.18,2.6,T)*(1-FMath::SmoothStep(4.15,4.5,T))*(.5+.5*FMath::Cos(T*16));
    const FVector Spot=Event.Food()+FRotator(0,Event.Yaw,0).RotateVector({0,27*Side,15});
    const double Approach=(Spot-P).Rotation().Yaw;
    const double Yaw=Event.Yaw-Side*90;
    const double Turn=Approach+FRotator::NormalizeAxis(Yaw-Approach)*FMath::SmoothStep(1.3,2.25,T);
    Base.Yaw+=FRotator::NormalizeAxis(Turn-Base.Yaw)*FMath::SmoothStep(.1,.75,T)*(1-FMath::SmoothStep(4.5,5.65,T));
    Base.Pitch=FMath::Lerp(Base.Pitch,-26.*Pecking,Landing);
    P=FMath::Lerp(P,Spot,Landing);P.Z+=FMath::Sin(UE_DOUBLE_PI*Landing)*180;
   }
   auto Pose=[&](Mesh* M,FVector Local,FRotator Rot=FRotator::ZeroRotator){
    M->SetWorldTransform(FTransform(Base.Quaternion()*Rot.Quaternion(),P+Base.RotateVector(Local*A.Scale),FVector(A.Scale)));
   };
   const double Height=(Gull?0.:Pigeon?13.:25.)+Bob;
   Pose(A.Body,{0,0,Height-3*Eat},{-19*Eat,0,0});
   if(Gull){
    Pose(A.Head,{12,0,6-9*Pecking},{-36*Pecking,0,0});
    for(int J=0;J<2;J++){
     A.Feet[J]->SetVisibility(Landing>.96);
     if(Landing>.96)Pose(A.Feet[J],{0,J?3.:-3.,-6});
    }
    for(int J=0;J<2;J++){
     Pose(A.Wings[J],{0,J?4.:-4.,1},{0,(J?1.:-1.)*80*Landing,(J?1.:-1.)*(-6+Flap*38*FMath::Sin(Beat))*(1-Landing)});
     A.Wings[J]->SetWorldScale3D(FVector(A.Scale)*(1-.73*Landing));
    }
   }else if(Pigeon){
    double Peck=(1.-Motion)*FMath::Square(FMath::Sin(U*49+A.Phase));
    Pose(A.Head,{9+Motion*FMath::Sin(Step*2)+4*Peck,0,Height+9-15*Peck},{-55*Peck,0,0});
    for(int J=0;J<2;J++){
     const double V=J?-1.:1.;
     Pose(A.Feet[J],{0,V*2.6,8.6+Motion*FMath::Max(0.,V*FMath::Cos(Step))*2},{-V*Motion*21*FMath::Sin(Step),0,0});
    }
   }else{
    const double Look=FMath::Sin(U*13+A.Phase);
    const double Nod=Eat*(.5+.5*FMath::Cos(Age*14));
    Pose(A.Head,{21+6*Eat,0,Height+16+Look-25*Eat-4*Nod},{-6+Look*6-35*Eat+10*(Ease-Eat),((1.-Motion)*40*Look+4*FMath::Sin(Step))*(1-Ease),Look*4+Ease*8});
    Pose(A.Tail,{-19,0,Height+4},{Dog?-12.:-24.,(Dog?34.:18.)*FMath::Sin(U*(Dog?94:28)+A.Phase+Ease*Age*9),0});
    for(int J=0;J<4;J++){
     const double V=(J==0||J==3)?1.:-1.;
     const double Swing=Motion*V*FMath::Sin(Step);
     const double Lift=Motion*FMath::Max(0.,V*FMath::Cos(Step))*4;
     Pose(A.Feet[J],{J<2?14.:-14.,J%2?5.5:-5.5,24.5+Lift-1.7*Swing*Swing},{22*Swing,0,0});
    }
   }
  }
  AnimateTreat(G,Age);
 }
};
