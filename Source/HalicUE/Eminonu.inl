// Built against the waterfront-facing walls of Kent. Leave the playable
// cafe, municipal office, wholesale steps and ferry lanes unobstructed.
int WindowCount=0;
TArray<UPointLightComponent*> ShopLights;
void Eminonu(Shop& G){
 using Form=Halic::Detail;
 const FColor Stone(194,172,138),Light(228,211,178),Iron(36,52,55),Gold(216,167,80),Red(150,45,38),SeaGreen(21,83,80),Cream(243,222,180),Wood(113,62,39),Slate(78,94,102);
 FRandomStream Rand(1453);
 auto Text=[&](FVector At,double Size,const TCHAR* Value,FColor C,double Angle=90.){
  auto* T=Halic::ServingStation::Part<UTextRenderComponent>(Root);
  T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
  FString Title(Value);
  // The engine's default world font lacks dotted capital I and S-cedilla.
  Title.ReplaceInline(TEXT("İ"),TEXT("I"),ESearchCase::CaseSensitive);
  Title.ReplaceInline(TEXT("Ş"),TEXT("S"),ESearchCase::CaseSensitive);
  Signs.Add(T);
  T->SetWorldSize(Size);T->SetTextRenderColor(C);T->SetText(FText::FromString(Title));
  T->SetWorldLocationAndRotation(At,FRotator(0,Angle,0));T->SetCastShadow(false);
 };
 auto Glow=[&](FVector At){
  auto* L=NewObject<UPointLightComponent>(Root);L->SetupAttachment(Root->GetRootComponent());
  L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();
  L->SetCastShadows(false);L->SetAttenuationRadius(465);L->SetSourceRadius(32);
  L->SetIntensity(0);L->SetLightColor(FLinearColor(1,.51,.18));L->SetWorldLocation(At);
  Lamps.Add({L,At});ShopLights.Add(L);
 };
 // Limestone setts, double basalt courses and an eight-point inlay.
 Form Floor;
 auto Tile=[&](double X,double Y,double W,double H,double Z,FColor C){
  Floor.Face({X,Y,Z},{X+W,Y,Z},{X+W,Y+H,Z},{X,Y+H,Z},C);
 };
 Tile(-7450,-5792,3300,4000,180.24,FColor(129,124,115));
 for(int J=0;J<80;J++)for(int I=0;I<=33;I++){
  double X=-7450+100*I-50*(J%2),Y=-5792+J*50;
  double L=FMath::Max(-7450.,X),R=FMath::Min(-4150.,X+100);
  if(R<=L)continue;
  bool Band=J==3||J==5||J==74||J==76||I==1||I==32;
  auto C=Form::Shade(Band?FColor(106,112,110):FColor(196,186,166),Rand.FRandRange(.92f,1.055f));
  Tile(L+.65,Y+.65,R-L-1.3,48.7,180.62,C);
  for(int K=0;K<4;K++)Tile(L+Rand.FRandRange(3,R-L-9),Y+Rand.FRandRange(3,46),Rand.FRandRange(2,7),1,180.78,Form::Shade(C,.87));
 }
 auto Star=[&](FVector Center,double Scale){
  auto At=[&](int K,double R,double Z){double A=UE_DOUBLE_PI*K/16.;return Center+FVector(R*Scale*FMath::Cos(A),R*Scale*FMath::Sin(A),Z);};
  for(int I=0;I<32;I++){
   Floor.Face(At(I,2,181),At(I,205,181),At(I+1,205,181),At(I+1,2,181),I%2?Stone:Light);
   Floor.Face(At(I,192,181.1),At(I,204,181.1),At(I+1,204,181.1),At(I+1,192,181.1),Slate);
   Floor.Face(At(I,178,181.1),At(I,182,181.1),At(I+1,182,181.1),At(I+1,178,181.1),Gold);
   if(I%4==0){
    Floor.Face(At(I,21,181.2),At(I-2,78,181.2),At(I,170,181.2),At(I+2,78,181.2),SeaGreen);
    Floor.Face(At(I,37,181.4),At(I-1,81,181.4),At(I,144,181.4),At(I+1,81,181.4),Gold);
   }
  }
 };
 Star({-5230,-3250,0},1.32);Star({-6100,-2280,0},.78);
 for(auto& Dye:Floor.Colors)Dye.A=40;
 Floor.Build(NewMesh(),Material);
 // Weathered limestone piers, recessed display bays and shop-specific stock.
 struct Front {double X,Y,Z,W;const TCHAR* Name;const TCHAR* Motto;FColor Paint;};
 const Front Row[]={
  {-2850,-8273,358,1050,TEXT("MISIR  ÇARŞISI"),TEXT("BAHARAT   /   AKTAR"),Red},
  {-1594,-8536,383,958,TEXT("TAHTAKALE"),TEXT("KAHVE   /   1892"),SeaGreen},
  {16,-8409,325,784,TEXT("HALİÇ  LOKUMCUSU"),TEXT("LOKUM   /   HELVA"),FColor(112,35,52)},
  {1403,-8962,373,1210,TEXT("SİRKECİ  SAHAFI"),TEXT("KITAP   /   HARITA"),FColor(38,64,94)},
  {2970,-9447,359,770,TEXT("SULTANHAMAM"),TEXT("KUMAS   /   IPEK"),SeaGreen},
  {4450,-9725,333,768,TEXT("BAKIRCILAR"),TEXT("BAKIR   /   CEZVE"),Wood}};
 const FColor Goods[]={Red,Gold,FColor(197,86,33),FColor(115,120,61),Cream,FColor(108,54,38)};
 auto* Pot=Scenery(TEXT("/Game/Halic/Sahil/Saksi/Saksi/StaticMeshes/Saksi.Saksi"));
 for(int I=0;I<6;I++){
  const auto& F=Row[I];double W=F.W,H=W*.5;
  Form M;
  auto B=[&](double X,double Y,double Z,double DX,double DY,double DZ,FColor C){M.Block({X,Y,Z},{DX,DY,DZ},C);};
  const FVector Base(F.X,F.Y,F.Z);
  B(0,32,142,W,70,310,F.Paint);
  B(0,71,127,W-28,11,213,FColor(45,34,30));
  B(0,86,26,W,35,66,Wood);
  B(0,106,248,W,76,72,F.Paint);
  B(0,88,29,154,16,59,F.Paint);
  B(0,120,7,172,72,14,Stone);
  for(int R:{-1,1}){
   B(R*W*.39,147,248,92,5,3,Gold);
   B(R*W*.33,147,248,14,5,14,Gold);
  }
  for(int Top:{210,270,282})B(0,147,Top,W+12,16,Top==282?12:4,Top==282?Light:Gold);
  if(I>=3){
   Form Blind;
   for(int J=0;J<14;J++)Blind.Block({0,137,9.+12*J},{W-76,5,11},Form::Shade(Slate,J%2?.82:1.));
   auto* Cover=NewMesh(true);Blind.Build(Cover,Material);Cover->SetWorldLocation(Base);NightShutters.Add(Cover);Cover->SetVisibility(false);
  }else{
   Text(Base+FVector(0,157,271),17,TEXT("GECE ACIK"),Gold);
   LateSigns.Add(Signs.Last());Signs.Last()->SetVisibility(false);
   Glow(Base+FVector(0,215,271));
  }
  Text(Base+FVector(0,149,247),42,F.Name,Cream);
  for(int S:{-1,1}){
   for(int J=0;J<11;J++)B(S*(H-17),69,11+J*25,40,85,24,Form::Shade(Stone,Rand.FRandRange(.92,1.1)));
   B(S*(H-17),73,271,61,99,14,Light);
   if(Pot){
    const FVector Foot(S*(H-34),146,0);
    B(Foot.X,126,-8,72,111,16,Light);
    B(Foot.X,122,-90,64,100,165,Stone);
    const double K=54./Pot->GetBoundingBox().GetSize().Z;
    PlaceScenery(Pot,Base+Foot,67*I+S*37,FVector(K));
    ++PotCount;
    M.Oval(Foot+FVector(0,0,49),{24,24,4},FColor(54,41,28));
    for(int Stem=0;Stem<30;++Stem){
     double A=Stem*2.4;
     FVector Axis(FMath::Cos(A),FMath::Sin(A),0),Side(-Axis.Y*5,Axis.X*5,0);
     auto Tip=Foot+Axis*(18+Stem%15)+FVector(0,0,68+Stem%9*3);
     auto Mid=(Tip+Foot+FVector(0,0,64))*.5;
     M.Face(Foot+FVector(0,0,47),Mid+Side,Tip,Mid-Side,Form::Shade(FColor(74,122,42),.7+.05*(Stem%10)));
     if(Stem%4==0)M.Oval(Tip,{4,4,5},Stem%3?Red:Cream);
    }
   }
   B(S*80,89,110,14,42,220,Gold);
   B(S*35,81,104,68,10,207,Form::Shade(F.Paint,.55));
   B(S*35,88,128,53,7,122,FColor(52,72,73));
   B(S*10,97,90,4,9,27,Gold);
   for(int K=0;K<3;K++){
    double Z=59+K*47;
    B(S*(H+52)*.5,97,Z,H-128,44,5,Form::Shade(Wood,1.45));
    int Count=int((H-139)/36);
    for(int J=0;J<Count;J++){
     double X=S*(113+J*36);
     FColor C=Goods[(J+K*3+I)%6];
     FVector A(X,95,Z+3);
     if(I==0||I==1){
      M.Lathe(A,I?FColor(168,99,51):Stone,{{0,10,10},{5,14,14},{21,14,14},{23,16,16},{26,16,16}},10);
      M.Lathe(A,I?Form::Shade(Wood,.62):C,{{25,15,15},{30,11,11},{38,.1,.1}},12);
      B(X,110,Z+16,14,2,9,Cream);
     }else if(I==2){
      for(int N=0;N<3;N++)B(X,96,Z+9+N*10,32,26,9,Goods[(J+N+K)%6]);
      B(X,110,Z+19,3,2,32,Gold);
     }else if(I==3){
      for(int N=0;N<4;N++){
       double T=Rand.RandRange(24,40);
       B(X+N*8-12,99,Z+3+T*.5,7,22,T,Goods[(J+N+K)%6]);B(X+N*8-12,111,Z+11,7,1,2,Gold);
      }
     }else if(I==4){
      B(X,98,Z+21,31,24,36,C);
      for(int R=0;R<4;R++)B(X,111,Z+8+R*8,29,1,2,Gold);
     }else{
      M.Lathe(A,FColor(195,111,63),{{0,11,11},{13,13,13},{21,7,7},{24,10,10}},12);
      M.Rod(A+FVector(6,0,19),A+FVector(20,0,37),2,Wood);
     }
    }
   }
   for(int J=0;J<3;J++)B(S*(88+J*(H-120)/3),120,133,6,9,154,F.Paint);
   Glow(Base+FVector(S*H*.56,155,175));
  }
  B(0,206,180,220,6,26,F.Paint);
  Text(Base+FVector(0,211,180),16,F.Motto,Cream);
  for(int K=0;K<25;K++){
   double X=-H+K*W/25,D=W/25;
   auto C=(K%4<2)?F.Paint:Cream;
   M.Face({X,96,218},{X+D,96,218},{X+D,203,185},{X,203,185},C,true);
   B(X+D*.5,203,179,D,4,13,C);
  }
  // Masonry quoins and wrought-iron rails at the first floor.
  for(int S:{-1,1}){
   for(int J=0;J<10;J++)B(S*(H-16),12,307+J*28,42+(J%2)*14,28,27,Form::Shade(Light,1.-J*.008));
   double X=S*W*.265;
   B(X,48,346,193,94,11,Light);B(X,94,419,192,5,6,Iron);
   for(int J=-6;J<=6;J++)B(X+15*J,94,384,3,4,68,Iron);
   B(X,72,364,122,28,23,Wood);
   for(int J=0;J<18;J++){
    double U=X+Rand.FRandRange(-57,57);
    M.Oval({U,74,383},{10,12,12},FColor(65,102,46),6);
    M.Oval({U,78,394},{5,6,6},J%2?Red:Cream,6);
   }
  }
  auto* Wall=NewMesh(true);M.Build(Wall,Material);Wall->SetWorldLocation(Base);
  auto* Bound=Halic::ServingStation::Part<UBoxComponent>(Root);
  Bound->SetBoxExtent({H,60,143});Bound->SetWorldLocation(Base+FVector(0,61,139));
  Bound->SetCollisionResponseToAllChannels(ECR_Ignore);Bound->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Bound->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 }
 // Golden Horn passenger gate. The opening remains wider than both ferry lanes.
 Form Gate;
 const FVector Port(-6100,-1830,180);
 for(int S:{-1,1}){
  FVector A=Port+FVector(S*224,0,0);
  Gate.Lathe(A,SeaGreen,{{0,24,24},{16,24,24},{24,18,18},{60,18,18},{68,12,12},{305,12,12},{318,24,24},{330,24,24}},12);
  for(int Z:{22,62,264,319,399})Gate.Block(A+FVector(0,0,Z),{36,36,6},Gold);
  Gate.Block(A+FVector(0,0,359),{42,38,74},SeaGreen);
  Gate.Oval(A+FVector(0,0,427),{23,23,31},Cream);
  Gate.Lathe(A,Gold,{{446,27,27},{454,24,24},{470,4,4},{485,1,1}});
  for(int K=0;K<5;K++)Gate.Rod(A+FVector(0,0,240+K*12),A+FVector(-S*(126-K*17),0,329),2.5,Gold);
  auto* Col=Halic::ServingStation::Part<UBoxComponent>(Root);
  Col->SetBoxExtent({18,18,158});Col->SetWorldLocation(A+FVector(0,0,158));
  Col->SetCollisionResponseToAllChannels(ECR_Ignore);Col->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Col->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Glow(A+FVector(0,-25,370));
 }
 Gate.Block(Port+FVector(0,0,358),{415,28,72},SeaGreen);
 for(int Z:{322,394})Gate.Block(Port+FVector(0,0,Z),{498,56,7},Gold);
 for(int S:{-1,1}){
  Text(Port+FVector(0,16*S,358),36,TEXT("EMİNÖNÜ"),Cream,S*90);
  for(int K:{-1,1})Gate.Block(Port+FVector(164*K,15*S,357),{25,6,25},Gold,45);
 }
 Gate.Build(NewMesh(true),Material);
 // Brass-trimmed fish sandwich stand by the plane trees.
 Form K;
 const FVector Stand(-7090,-3790,180);
 auto Box=[&](double X,double Y,double Z,double A,double B,double C,FColor Dye){K.Block(Stand+FVector(X,Y,Z),{A,B,C},Dye);};
 Box(0,0,60,314,390,120,SeaGreen);
 Box(-147,0,162,18,390,270,Wood);
 for(int S:{-1,1}){
  Box(0,183*S,192,314,12,171,Wood);
  Box(158,S*182,193,18,19,174,Gold);
  for(int J=0;J<6;J++)Box(159,S*(15+30*J),60,5,24,87,Form::Shade(SeaGreen,J%2?1.17:.91));
 }
 for(int Z:{8,106,266,328})Box(0,0,Z,348,415,10,Gold);
 Box(0,0,296,338,407,52,Red);
 Text(Stand+FVector(171,0,297),31,TEXT("BALIK  EKMEK"),Cream,0);
 // Tile splashback, grill, brass chimney and a fishmonger behind the counter.
 for(int J=-7;J<=7;J++)for(int R=0;R<6;R++)
  Box(-135,J*24,133+R*21,9,23,20,(R+J)%2?FColor(55,107,130):Stone);
 Box(-53,114,175,90,118,20,Iron);
 Box(-53,114,230,39,51,94,Slate);
 for(int J=0;J<14;J++)Box(-53,65+J*7,187,94,3,4,Gold);
 Halic::Portrait Cook;Cook.Person(6);
 auto* Vendor=NewMesh(true);
 for(int S:{-1,1})Cook.Rod({0,20.*S,125},{29,25.*S,86},7,FColor(57,76,97));
 Cook.Build(Vendor,Material);Vendor->SetWorldLocation(Stand+FVector(24,-28,31));
 Glow(Stand+FVector(97,-64,205));
 Box(116,0,123,135,408,12,Stone);
 for(int I=0;I<9;I++){
  auto P=Stand+FVector(131,-124+I*30,138);
  K.Oval(P,{27,11,8},I<5?FColor(207,137,63):Slate);
  if(I>=5)K.Oval(P+FVector(21,4,4),{2,2,2},Iron);
 }
 for(int I=-3;I<=3;I++)Box(135,48*I,246,24,22,29,I%2?Cream:Gold);
 K.Lathe(Stand,SeaGreen,{{332,181,214},{350,176,208},{388,143,165},{416,94,108},{431,34,34},{440,4,4}},32);
 K.Lathe(Stand,Gold,{{430,27,27},{455,7,7},{487,1,1}});
 K.Oval(Stand+FVector(0,0,465),{11,11,11},Gold);
 K.Build(NewMesh(true),Material);Glow(Stand+FVector(190,0,211));
 auto* Stall=Halic::ServingStation::Part<UBoxComponent>(Root);
 Stall->SetBoxExtent({170,200,155});Stall->SetWorldLocation(Stand+FVector(8,0,155));
 Stall->SetCollisionResponseToAllChannels(ECR_Ignore);Stall->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Stall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 // Layered lead roofs and twin minarets above the hill, inspired by Yeni Cami.
 Form Hill;
 const FVector Hilltop(-1910,-14200,1070);
 auto Dome=[&](FVector P,double R){
  Hill.Lathe(P,Light,{{-.83*R,R,R},{0,R,R},{.09*R,R*1.04,R*1.04}},32);
  Hill.Lathe(P,Slate,{{0,R*1.08,R*1.08},{.1*R,R*1.08,R*1.08},{.3*R,R,R},{.55*R,.86*R,.86*R},{.73*R,.66*R,.66*R},{.88*R,.38*R,.38*R},{.95*R,1,1}},40);
  for(int I=0;I<24;I++){
   double A=I*15,Rad=UE_DOUBLE_PI*I/12;
   Hill.Block(P+FVector(R*FMath::Cos(Rad),R*FMath::Sin(Rad),-R*.28),{18,.104*R,.39*R},Iron,A);
  }
  Hill.Lathe(P,Gold,{{R*.9,R*.044,R*.044},{1.22*R,5,5}});
  Hill.Oval(P+FVector(0,0,R*1.1),{.05*R,.05*R,.065*R},Gold);
 };
 Hill.Block(Hilltop+FVector(0,0,381),{3200,2500,1900},Stone);
 Dome(Hilltop+FVector(0,0,1910),1040);
 for(int S:{-1,1}){
  Dome(Hilltop+FVector(1280*S,0,1450),621);
  Dome(Hilltop+FVector(0,1070*S,1440),721);
  Dome(Hilltop+FVector(1220*S,1080,1150),560);
  auto P=Hilltop+FVector(S*1930,890,0);
  Hill.Lathe(P,Light,{{-580,232,232},{920,199,199},{1180,130,130},{3410,78,78}},24);
  for(int Z:{2080,2590,3100}){
   Hill.Lathe(P+FVector(0,0,Z),Stone,{{-124,111,111},{-41,198,198},{-21,220,220},{0,220,220},{4,140,140}});
   Hill.Lathe(P+FVector(0,0,Z),Light,{{0,210,210},{80,210,210},{82,184,184}});
   for(int J=0;J<20;J++){
    double A=J*UE_DOUBLE_PI/10.;
    Hill.Block(P+FVector(210*FMath::Cos(A),210*FMath::Sin(A),Z+40),{8,29,55},Slate,J*18);
   }
  }
  Hill.Lathe(P,Slate,{{3370,120,120},{3410,120,120},{4190,5,5}});
  Hill.Rod(P+FVector(0,0,4170),P+FVector(0,0,4320),9,Gold);
  Hill.Oval(P+FVector(0,0,4230),{29,29,49},Gold);
 }
 for(int Bay=-4;Bay<=4;Bay++)Dome(Hilltop+FVector(Bay*367,1560,934),188);
 Hill.Build(NewMesh(true),Material);
 // Trim the actual opposing facades rather than a billboard skyline.
 Form Quarters;
 for(const auto& Wall:G.Beyoglu){
  double Span=Wall.GetSize().X,Height=Wall.GetSize().Z;
  int Across=FMath::Clamp(int(Span/204),2,7),Rows=FMath::Clamp(int(Height/275),2,7);
  const double Pitch=Height/Rows;
  for(int J=0;J<Rows;J++){
   auto Base=Wall.Min+FVector(0,-9,J*Pitch);
   Quarters.Block(Base+FVector(Span*.5,-2,10),{Span,17,19},Light);
   for(int I=0;I<Across;I++){
    auto Center=Base+FVector((I+.5)*Span/Across,-5,Pitch*.54);
    auto Color=Rand.FRand()<.13?Gold:Form::Shade(Slate,Rand.FRandRange(.56,1.08));
    Quarters.Block(Center,{91,14,141},Color);
    Quarters.Block(Center+FVector(0,-9,-72),{112,19,12},Light);
    WindowCount++;
   }
  }
  Quarters.Block(Wall.Max-FVector(Span*.5,11,0),{Span+52,51,31},Form::Shade(Red,.85));
 }
 if(WindowCount)Quarters.Build(NewMesh(),Material);
 Form Horizon;
 Horizon.Face({-220000,-220000,-26},{220000,-220000,-26},{220000,220000,-26},{-220000,220000,-26},FColor(8,54,79));
 Horizon.Build(NewMesh(),Material);
}
