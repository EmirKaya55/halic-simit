// Local presentation. Only the shift clock controls the call and the rush.
struct Performer {
 Mesh* Gear;
 FVector At;
 double Yaw;
 int Kind;
 UPointLightComponent* Flash;
};
TArray<Performer> Artists;
TArray<UTextRenderComponent*> Signs;
TArray<Mesh*> NightShutters;
TArray<UTextRenderComponent*> LateSigns;
UPointLightComponent* StreetLight(){
 auto* L=NewObject<UPointLightComponent>(Root);
 L->SetupAttachment(Root->GetRootComponent());
 L->SetMobility(EComponentMobility::Movable);
 L->SetIntensity(0);L->SetCastShadows(false);L->RegisterComponent();
 return L;
}
TArray<uint8> Prayer,Tune;
TWeakObjectPtr<UAudioComponent> StreetAudio;
int Playing=-1;
double AudioEnd=0;
FVector MusicAt=FVector(-6660,-2820,180);
void Quiet(){
 if(StreetAudio.IsValid())StreetAudio->Stop();
 StreetAudio.Reset();Playing=-1;
}
void Listen(Shop& G,double T,FVector Eye,int FX){
 // 50 real seconds per simulated hour. Seek on join/resume instead of replaying.
 double Offset=0;int Id=0;
 for(int H:{110,170,220}){
  double Seconds=(G.Elapsed-H)*Shop::ShiftSeconds/Shop::Duration;
  if(G.OnDuty&&Seconds>=0&&Seconds<Prayer.Num()/32000.){Id=H;Offset=Seconds;}
 }
 double Dist=FVector::Dist(Eye,Id?FVector(-1910,-14200,2400):MusicAt);
 float Gain=FX*.01f*(Id?.72*(1.-FMath::SmoothStep(3500.,23000.,Dist)):.45*(1.-FMath::SmoothStep(280.,2600.,Dist)));
 if(Gain<.002f)return Quiet();
 if(!Id)Offset=FMath::Fmod(T,32.);
 if(Playing!=Id||!StreetAudio.IsValid()||T>=AudioEnd||(Id&&FMath::Abs((AudioEnd-T)-(Prayer.Num()/32000.-Offset))>.6)){
  Quiet();
  auto& Data=Id?Prayer:Tune;
  int Start=2*int(Offset*16000);
  if(Data.Num()<=Start)return;
  auto* Wave=NewObject<USoundWaveProcedural>();
  Wave->SetSampleRate(16000);Wave->NumChannels=1;Wave->Duration=INDEFINITELY_LOOPING_DURATION;
  Wave->QueueAudio(Data.GetData()+Start,Data.Num()-Start);
  StreetAudio=UGameplayStatics::SpawnSound2D(G.World.Get(),Wave,Gain);
  Playing=Id;AudioEnd=T+(Data.Num()-Start)/32000.;
 }
 if(StreetAudio.IsValid())StreetAudio->SetVolumeMultiplier(Gain);
}
void UpdateSquare(Shop& G,double T,FVector Eye,int FX){
 Listen(G,T,Eye,FX);
 for(auto* Sign:Signs)Sign->SetTextRenderColor(Lit>.42?FColor(255,226,128):FColor(232,222,201));
 for(auto* M:NightShutters)M->SetVisibility(Lit>.5);
 for(auto* S:LateSigns)S->SetVisibility(Lit>.5);
 int Index=0;
 for(auto& P:Artists){
  double Phase=T+Index++*2.75;
  double Pitch=P.Kind==0?8*FMath::Sin(Phase*.94)+24*FMath::Pow(FMath::Max(0.,FMath::Sin(Phase*.51)),12.):
   P.Kind==1?-28*FMath::SmoothStep(.45,.85,FMath::Cos(Phase*.91)):6*FMath::Sin(T*19.04);
  P.Gear->SetWorldLocationAndRotation(P.At,FRotator(Pitch,P.Yaw,0));
  if(P.Flash)P.Flash->SetIntensity(FMath::Cos(Phase*.91)<-.995?18000.f:0.f);
 }
}
void SquareLife(){
 using Form=Halic::Detail;
 FFileHelper::LoadFileToArray(Prayer,*(FPaths::ProjectContentDir()/TEXT("Halic/Ambience/Ezan.pcm")));
 FFileHelper::LoadFileToArray(Tune,*(FPaths::ProjectContentDir()/TEXT("Halic/Ambience/Saz.pcm")));
 const FColor Wood(124,66,29),Gold(230,173,71),Dark(32,34,40),White(254,231,190);
 auto Barrier=[&](FVector At,FVector Size){
  auto* C=Halic::ServingStation::Part<UBoxComponent>(Root);
  C->SetBoxExtent(Size);C->SetWorldLocation(At);
  C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 };
 auto Person=[&](FVector At,double Angle,int Id,int Kind){
  Halic::Portrait Body;Body.Person(Id);
  Form Tool;
  const auto Suit=Body.Wardrobe(Id);
  const FColor Coat=Body.RGB(Suit.Coat),Skin=Body.RGB(Suit.Skin);
  auto Place=[&](Form& F,FVector Pos){
   auto* M=NewMesh(true);F.Build(M,Material);M->SetWorldLocationAndRotation(Pos,FRotator(0,Angle,0));return M;
  };
  for(int S:{-1,1}){
   Body.Rod({0,S*10.,88},{2,S*12.,8},9,Dark);
   Body.Oval({5,S*12.,6},{15,9,6},Wood);
   FVector Hand=Kind==1?FVector(26,9.0*S,151):Kind==2?FVector(24,24.0*S,-S*10.0+100):FVector(37,S*6.0,107);
   FVector Elbow(9,S*25,Kind==1?117:98);
   Body.Rod({0,S*20.,130},Elbow,7,Coat);
   if(Kind==1){
    Tool.Rod(Elbow-FVector(0,0,123),Hand-FVector(0,0,123),6,Coat);
    Tool.Oval(Hand-FVector(0,0,123),{6,5,6},Skin);
   }else{
    Body.Rod(Elbow,Hand,6,Coat);Body.Oval(Hand,{6,5,5},Skin);
   }
  }
  Place(Body,At);
  if(Kind==3)return;
  Barrier(At+FVector(0,0,81),{22,22,80});
  UPointLightComponent* Flash=nullptr;
  FVector Pivot=At+FRotator(0,Angle,0).RotateVector(Kind==0?FVector(37,0,107):Kind==1?FVector(0,0,123):FVector(25,0,99));
  if(Kind==0){
   Tool.Rod({-15,0,-12},{18,0,14},2.6,Wood);
   Tool.Rod({18,0,14},{196,0,136},1.35,Dark);
   Tool.Oval({9,0,0},{6,4,6},Gold);
   Tool.Rod({196,0,136},{293,0,-318},.46,White);

   Form Bucket;Bucket.Lathe({-5,42,0},FColor(71,108,138),{{0,11,11},{31,15,15},{33,16,16},{34,14,14},{15,11,11}});
   Place(Bucket,At);
  }else if(Kind==1){
   Tool.Block({26,0,28},{10,20,13},Dark);Tool.Rod({30,0,28},{41,0,28},6,Dark,14);
   Tool.Rod({41,0,28},{42,0,28},4,FColor(64,138,165));
   Tool.Block({29,0,36},{5,8,4},White);
   Flash=StreetLight();
   Flash->SetCastShadows(false);Flash->SetIntensity(0);Flash->SetAttenuationRadius(185);
   Flash->SetWorldLocation(Pivot+FRotator(0,Angle,0).RotateVector({48,0,34}));
  }else{
   Tool.Oval({0,12,-5},{11,22,15},Wood);
   Tool.Oval({9,12,-5},{3,21,14},Gold);
   Tool.Rod({6,2,0},{6,-66,28},3,Wood);
   for(int J=0;J<3;J++)Tool.Rod({12,24,-10.+J},{10,-65,26.+J},.27,White);
   Tool.Oval({12,11,-5},{1,4,4},Dark);
  }
  Artists.Add({Place(Tool,Pivot),Pivot,Angle,Kind,Flash});
 };
 Person({-7220,-2070,180},88,6,0);
 Person({-6820,-2050,180},78,9,0);
 Person({-5210,-2130,180},104,1,1);
 Person({-5550,-2470,180},80,4,1);
 Person(MusicAt,10,7,2);
 for(int I=0;I<3;I++){
  FVector At=I==0?FVector(-7150,-2760,180):I==1?FVector(-7150,-4780,180):FVector(-4460,-2770,180);
  const double Yaw=I==2?180.:0.;
  FRotator Rot(0,Yaw,0);
  Form Stall;
  FColor Paint=I==0?FColor(137,37,25):I==1?FColor(35,102,68):FColor(43,126,157);
  Person(At+Rot.RotateVector({-42,0,0}),Yaw,I==0?0:I==1?10:3,3);
  Barrier(At+FVector(0,0,94),{86,107,94});
  Stall.Block({33,0,59},{84,201,85},Paint);
  Stall.Block({33,0,104},{96,214,8},Gold);
  for(int S:{-1,1}){
   Stall.Rod({-56,S*99.0,0},{-56,S*99.0,228},4,Wood);
   Stall.Rod({54,S*99.0,10},{54,S*99.0,228},4,Gold);
   Stall.Rod({25,S*98.0,26},{25,S*109.0,26},26,Dark,16);
   Stall.Rod({25,S*109.0,26},{25,S*111.0,26},18,Gold,16);
  }
  for(int J=-5;J<=5;J++){
   Stall.Block({0,J*21.0,229},{194,21,8},J%2?White:Paint);
   Stall.Oval({95,J*21.0,222},{3,11,12},J%2?White:Paint);
  }
  Stall.Block({57,0,197},{9,203,27},Paint);
  auto* Sign=Halic::ServingStation::Part<UTextRenderComponent>(Root);
  Sign->SetHorizontalAlignment(EHTA_Center);Sign->SetVerticalAlignment(EVRTA_TextCenter);
  Sign->SetWorldLocationAndRotation(At+Rot.RotateVector({64,0,197}),Rot);
  Sign->SetWorldSize(22);Sign->SetText(FText::FromString(I==0?TEXT("KESTANE"):I==1?TEXT("MISIR"):TEXT("DONDURMA")));Signs.Add(Sign);
  if(!I){
   Stall.Block({35,0,112},{65,163,9},Dark);
   for(int K=0;K<72;K++)Stall.Oval({14+K%5*10.0,-72+K/5*10.0,121},{5,5,4},K%3?Wood:Gold,7);
  }else if(I==1){
   for(int J=-1;J<=1;J++){
    Stall.Lathe({35,J*59.0,107},FColor(160,168,173),{{0,21,21},{27,25,25},{28,22,22}});
    for(int K=-2;K<=2;K++)Stall.Oval({35+K*7.0,J*59.0,136},{3,18,4},Gold);
   }
  }else{
   for(int J=-2;J<=2;J++){
    Stall.Oval({35,J*37.0,108},{17,17,6},Dark);
    Stall.Oval({35,J*37.0,112},{14,14,8},J<0?Wood:J==0?White:FColor(235,113,135));
   }
  }
  auto* M=NewMesh(true);Stall.Build(M,Material);M->SetWorldLocationAndRotation(At,Rot);
  auto* Lamp=StreetLight();
  FVector LampAt=At+Rot.RotateVector({114,0,178});
  Lamp->SetAttenuationRadius(310);Lamp->SetCastShadows(false);Lamp->SetLightColor(FLinearColor(1,.66,.32));Lamp->SetWorldLocation(LampAt);
  Lamps.Add({Lamp,LampAt});
 }
}
