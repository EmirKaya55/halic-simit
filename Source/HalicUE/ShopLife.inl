// Presentation only. Follow the same shop state for the owner and guests.
#include "QuayWildlife.inl"
#include "Waterfront.inl"
#include "FerryCrowd.inl"
struct FShopLife {
 FWaterfront CoastFX;
 FerryCrowd Passengers;
 FQuayWildlife Wildlife;
 using Shop=Halic::Shop;
 using Mesh=UProceduralMeshComponent;
 TArray<uint8> AudioData;
 // ShopSounds starts with the original 20 clips (including vendor and FX).
 // Resolve each line when queued: Waiting may be cleared before the farewell.
 static constexpr int CartBase=20,CafeBase=CartBase+12*12,ClipCount=CafeBase+Shop::MaxTables*6;
 static int Customer(int Model,int Line){
  return Model>=0&&Model<12&&Line>=0&&Line<12?CartBase+Model*12+Line:-1;
 }
 static int Diner(int Seat,int Line){return CafeBase+Seat*6+Line;}
 Shop::PhaseD LastSeat[Shop::MaxTables]{};
 int Off[ClipCount]{},Len[ClipCount]{};
 struct Track {TWeakObjectPtr<UAudioComponent> Audio;double End=0;};
 Track Tracks[6];
 TArray<int> Speech;
 int Volume=0,Buyer=-1,Sales=-1,Stock=-1,Counted=0,LastBill=0;
 bool Drawer=false,Bagging=false,Paid=false,Approved=false;
 double BillTime=-1,Time=0,Wipe=0,Stride=0,Motion=0,NextRub=0;
 FVector Prev=FVector::ZeroVector;
 Mesh *UpperSleeve=nullptr,*Vest=nullptr,*Leg[2]{},*Shoes[2]{},*Cloth=nullptr,*Dust[9]{};
 #include "LipSync.inl"
 void Stop(){
  CoastFX.Quiet();
  for(auto& T:Tracks)if(T.Audio.IsValid())T.Audio->Stop();
 }
 void Sound(Shop& G,int Id,bool Voice=false){
  if(!Volume||Id<0||Id>=ClipCount||!Len[Id])return;
  int N=Voice?0:1;
  if(!Voice)for(int I=2;I<6;I++)if(Tracks[I].End<Tracks[N].End)N=I;
  auto& T=Tracks[N];
  if(T.Audio.IsValid())T.Audio->Stop();
  auto* S=NewObject<USoundWaveProcedural>();
  S->SetSampleRate(16000);S->NumChannels=1;S->Duration=INDEFINITELY_LOOPING_DURATION;
  S->QueueAudio(AudioData.GetData()+Off[Id],Len[Id]);
  T.Audio=UGameplayStatics::SpawnSound2D(G.World.Get(),S,Volume/100.f);
  if(Voice)StartLine(Id,S);
  T.End=Time+Len[Id]/32000.+.10;
 }
 void Init(Shop& G,APlayerController* PC){
  Stop();*this=FShopLife{};
  Prev=PC->GetPawn()->GetActorLocation();
  FFileHelper::LoadFileToArray(AudioData,*(FPaths::ProjectContentDir()/TEXT("Halic/ShopSounds.bin")));
  int Pos=0;
  for(int I=0;I<ClipCount&&Pos+4<=AudioData.Num();I++){
   int Size=0;FMemory::Memcpy(&Size,AudioData.GetData()+Pos,4);Pos+=4;
   if(Size<=0||Size>AudioData.Num()-Pos)break;
   Off[I]=Pos;Len[I]=Size;Pos+=Size;
  }
  for(int I=CafeBase+12;I<ClipCount;I++){
   const int Voice=CafeBase+(I-CafeBase)%12;
   Off[I]=Off[Voice];Len[I]=Len[Voice];
  }
  if(!G.Station.Bread)return;
  MakeMouth(G);
  if(!G.Steps.IsEmpty())for(int I=0;I<12;I++)for(int J=0;J<11;J++){
   auto* A=G.Walkers[I].Part[J];
   auto* Old=A->FindComponentByClass<UStaticMeshComponent>();
   if(!Old)continue;
   Halic::Portrait Face;
   if(J)Face.Limb(I,J);else Face.Person(I);
   auto* Body=Halic::ServingStation::Part<Mesh>(A);
   Face.Build(Body,G.Station.Bread->GetMaterial(0));
   Old->SetVisibility(false,false);
  }
  Wildlife.Init(G,PC);CoastFX.Init(G);
  auto Make=[&](Halic::PropMesh& P){
   auto* M=Halic::ServingStation::Part<Mesh>(G.Station.Bread->GetOwner());
   P.Build(M,G.Station.Bread->GetMaterial(0));M->SetCastShadow(false);M->SetVisibility(false);return M;
  };
  const FColor Wine(126,32,44),Gold(239,168,73),Pants(40,49,69),Boot(50,34,28);
  Halic::PropMesh Body;
  Body.Block({0,0,104},{29,39,31},Wine);
  Body.Block({14,0,93},{4,39,21},Wine);
  Body.Block({15,0,110},{2,40,3},Gold);
  Body.Block({16,0,99},{2,23,10},FColor(93,24,34));
  Body.Block({17,0,104},{1,24,1},Gold);
  Vest=Make(Body);
  Halic::PropMesh Sleeve;
  Sleeve.Block({0,0,0},{32,11,11},FColor(117,37,43));
  UpperSleeve=Make(Sleeve);
  TInlineComponentArray<USkeletalMeshComponent*> Meshes(PC->GetPawn());
  for(auto* M:Meshes)if(M->DoesSocketExist(TEXT("hand_r"))){
   M->SetCastHiddenShadow(true);M->SetOwnerNoSee(true);
  }
  for(int I=0;I<2;I++){
   Halic::PropMesh Foot;
   Foot.Block({0,0,66},{18,17,48},Pants);
   Foot.Block({0,0,29},{15,15,41},Pants);
   Leg[I]=Make(Foot);
   Foot=Halic::PropMesh{};
   Foot.Block({4,0,7},{26,14,11},Boot);
   Foot.Block({6,0,2},{30,15,4},FColor(27,25,27));
   for(int J=0;J<3;J++)Foot.Block({6.+3*J,0,12.7},{1,10,1},FColor(200,181,153));
   Shoes[I]=Make(Foot);
  }
  Halic::PropMesh Rag;
  Rag.Block({0,0,0},{2,22,14},FColor(36,137,150));
  for(int I:{-1,1})Rag.Block({-1.1,8.*I,0},{.4,1,14},FColor(219,241,211));
  for(int I=-3;I<=3;I++)Rag.Block({-1.,2.*I,0},{1,1,13},FColor(52,156,162));
  Cloth=Make(Rag);
  for(auto& M:Dust){
   Halic::PropMesh Spot;
   for(int J=0;J<5;J++)Spot.Block({0.,J*1.5,FMath::Sin(J*4.)*1.7},{.4,1.3,.65},FColor(194,145,78));
   M=Make(Spot);
  }
 }
 void BodyPose(APlayerController* PC,double Dt){
  FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
  const FVector P=PC->GetPawn()->GetActorLocation();
  const double D=FVector::Dist2D(P,Prev);
  const FRotator Facing(0,View.Yaw,0);
  const FVector Local=Facing.UnrotateVector(P-Prev);
  Prev=P;
  Stride+=FMath::Min(D,35.)*.049;
  Motion=FMath::FInterpTo(Motion,FMath::Clamp(D/FMath::Max(.01,Dt)/200.,0.,1.),Dt,12.);
  const double Floor=P.Z-PC->GetPawn()->GetSimpleCollisionHalfHeight();
  const FVector Base=FVector(Eye.X,Eye.Y,Floor)-Facing.Vector()*25;
  bool Show=FRotator::NormalizeAxis(View.Pitch)<-22;
  Vest->SetVisibility(Show);
  const double Shift=Motion*FMath::Sin(Stride);
  Vest->SetWorldLocationAndRotation(Base+Facing.RotateVector({0,1.4*Shift,.42*FMath::Sin(Time*2.1)-1.7*Motion*FMath::Square(FMath::Cos(Stride))}),FRotator(0,View.Yaw+3*Shift,1.4*Shift));
  for(int I=0;I<2;I++){
   auto* M=Leg[I];M->SetVisibility(Show);
   double Wave=Stride+I*UE_DOUBLE_PI;
   double Swing=Motion*FMath::Sin(Wave)*(Local.X<0?-1:1);
   FRotator Tilt(15.+12.*Swing,View.Yaw,0);
   FVector Hip=Base+Facing.RotateVector(FVector(0,I?10:-10,88));
   FVector Ankle=Hip-Tilt.RotateVector(FVector(0,0,88));
   Ankle.Z=Floor+Motion*5*FMath::Max(0.,FMath::Cos(Wave));
   Shoes[I]->SetVisibility(Show);
   const double Lift=Motion*FMath::Max(0.,FMath::Cos(Wave));
   Ankle+=Facing.RotateVector({0,FMath::Clamp(Local.Y,-3.,3.)*Lift,2*Lift});
   Shoes[I]->SetWorldLocationAndRotation(Ankle,FRotator(-14*Lift*Swing,View.Yaw+(I?4.:-4.),0));
   M->SetWorldScale3D(FVector(1.,1.,(Hip-Ankle).Size()/88.));
   M->SetWorldLocationAndRotation(Ankle,Tilt);
  }
 }
 int Dirt=3;
 bool WasCleaning=false;
 void Reach(Shop& G,FVector Eye,FRotator View,FVector Target){
  auto* Grip=G.Station.Grips[1];
  const FVector From=Eye+View.RotateVector(FVector(-5,26,-42));
  const double Stretch=FMath::Clamp((Target-From).Size()/105.,0.,1.);
  FRotator Aim=(Target-From).Rotation();
  Aim.Roll=View.Roll-26+14*Stretch+3*FMath::Sin(Time*3.4);
  Grip->SetVisibility(true);
  const double Scale=FMath::Clamp((Target-From).Size()/33.,.82,1.18);
  Grip->SetWorldScale3D(FVector(Scale,.96,.96));
  const FVector Elbow=Target-Aim.Vector()*(6+24*Scale);
  const FVector Shoulder=From+View.RotateVector(FVector(0,2,-6));
  UpperSleeve->SetVisibility(true);
  UpperSleeve->SetWorldScale3D({(Elbow-Shoulder).Size()/32.,1,1});
  UpperSleeve->SetWorldLocationAndRotation((Shoulder+Elbow)*.5,(Elbow-Shoulder).Rotation());
  Grip->SetWorldLocationAndRotation(Target-Aim.Vector()*6,Aim);
 }
 void Clean(Shop& G,APlayerController* PC,double Dt,bool Test){
  FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
  FVector Center=FVector(-5846,Halic::Cart,343)+FVector(G.CartOffset,0);
  const bool Can=!G.Stocking&&!G.Paying()&&!G.Tip.Active()&&!G.Pushing&&!G.PhoneOpen&&G.Lift<.01&&
    G.AtDisplay(PC);
  bool Work=Can&&Dirt&&(Test||PC->IsInputKeyDown(EKeys::C));
  auto* Grip=G.Station.Grips[1];
  for(int I=0;I<G.TableCount();I++)if(G.Surfaces[I].Cleaner==G.LocalSlot+1){
   Cloth->SetVisibility(false);WasCleaning=true;
   if(Time>=NextRub){NextRub=Time+.34;Sound(G,18);}
   Reach(G,Eye,View,G.RagAt(I)+FVector(0,0,6));
   return;
  }
  if(WasCleaning&&!Work&&!G.Paying()&&!G.Station.Tongs)Grip->SetVisibility(false);
  WasCleaning=Work;Cloth->SetVisibility(Work);
  if(Work){
   G.Station.ResetTools();
   Wipe=FMath::Min(1.,Wipe+Dt/1.65);
   if(Time>=NextRub){NextRub=Time+.34;Sound(G,18);}
   const double A=Wipe*6*UE_DOUBLE_PI;
   FVector At=Center+FVector(-2,-72+144*Wipe,15*FMath::Sin(A));
   Cloth->SetWorldLocationAndRotation(At,FRotator(0,0,12*FMath::Cos(A)));
   Reach(G,Eye,View,At+FVector(-3,0,0));
   if(Wipe>=1){Dirt=0;G.Say(TEXT("Tezgâh tertemiz"));}
  }else Wipe=0;
  for(int I=0;I<9;I++){
   auto* M=Dust[I];int K=(I*5)%9;
   M->SetVisibility(I<Dirt&&Wipe<(K+1)/10.);
   M->SetWorldLocation(Center+FVector(0,-66.+16*K,66*FMath::SmoothStep(0.,1.,G.Lift)+11*FMath::Sin((K+1)*.6*UE_DOUBLE_PI)));
  }
 }
 void Update(Shop& G,APlayerController* PC,double Dt,int FX,bool Test=false){
  Time+=Dt;Volume=FX;
  for(auto& T:Tracks)if(T.Audio.IsValid()){
   if(Time>=T.End||!Volume){T.Audio->Stop();T.Audio.Reset();}
   else T.Audio->SetVolumeMultiplier(Volume/100.f);
  }
  if(!Vest||G.Closed){CoastFX.Quiet();return CloseMouth();}
  if(G.City.IsValid())Passengers.Update(G,PC,G.City->GetCurrentTime().AsSeconds());
  Wildlife.Move(G);CoastFX.Update(G,PC,Time,FX);
  BodyPose(PC,Dt);G.Station.Gait=Stride;G.Station.SpeedBlend=Motion;
  FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
  bool Near=FVector::Dist(Eye,FVector(Halic::SalesCounter+G.CartOffset,335))<520;
  using Phase=Shop::PhaseD;
  const bool Inside=G.InCafeRoom(G.XY(PC->GetPawn()));
  const bool AtCart=Near&&!Inside&&FX;
  const int Previous=Buyer;
  Buyer=G.Waiting;
  // Discard pending lines when leaving their location or muting game audio.
  Speech.RemoveAll([&](int Id){return Id>=CafeBase?!Inside||!FX:!AtCart;});
  if(AtCart){
   if(Buyer!=Previous){
    Speech.Reset();
    if(Buyer>=0&&!G.Paying()){
     Speech.Add(Customer(Buyer,G.Requested()-1));
     if(G.Extra())Speech.Add(Customer(Buyer,6+G.Extra()));
    }
   }
   if(G.Paying()&&!Paid){
    Speech.Reset();Speech.Add(Customer(Buyer,G.CardOrder()?3:4));
   }
   if(PC->WasInputKeyJustPressed(EKeys::V))Speech.Insert(G.Paying()?12:13,0);
  }
  Paid=G.Paying();
  if(Sales>=0&&G.Sold>Sales){
   Dirt=FMath::Min(9,Dirt+2);
   if(AtCart&&Previous>=0){
    Speech.Reset();Speech.Add(Customer(Previous,5+G.Sold%2));Speech.Add(12);
   }
  }
  Sales=G.Sold;
  for(int I=0;I<G.TableCount();I++){
   const auto& Seat=G.Dining.Seats[I];
   const auto Was=LastSeat[I];LastSeat[I]=Seat.Step;
   if(!Inside||!FX||Was==Seat.Step)continue;
   if(Was==Phase::WaitingOrder&&(Seat.Step==Phase::Ordered||Seat.Step==Phase::Cooking))
    Speech.Add(Diner(I,Seat.Food?1:0));
   if(Was==Phase::WalkToPay&&Seat.AtRegister())
    Speech.Add(Diner(I,Seat.Card()?2:3));
   if(Seat.Step==Phase::ExitCafe&&Was!=Phase::Empty)
    Speech.Add(Diner(I,4+Seat.Round%2));
  }
  if(Speech.Num()&&Time>=Tracks[0].End){Sound(G,Speech[0],true);Speech.RemoveAt(0);}
  AnimateLine(G,Dt);
  bool Open=(G.TillOpen&&!G.CardOrder())||(G.DeskOpen&&!G.CurrentBill().Card());
  int Amount=G.DeskOpen?G.DeskSum:G.Selected;
  if(Open&&!Drawer)Sound(G,14);
  Drawer=Open;
  if(Open&&Amount>Counted){LastBill=Amount-Counted;BillTime=Time;Sound(G,17);}
  Counted=Amount;
  bool Beep=Paid&&G.CardOrder()&&G.TapTime>=.94;
  bool CafeBeep=G.CafeBuyer()>=0&&G.CurrentBill().Step==Shop::PhaseD::Tapping&&G.CurrentBill().Time<1.15&&G.InCafeRoom(G.XY(PC->GetPawn()));
  Beep|=CafeBeep;
  if(Beep&&!Approved&&(Near||CafeBeep))Sound(G,15);
  Approved=Beep;
  if(!Bagging&&G.Tip.Bagging&&Near)Sound(G,16);
  Bagging=G.Tip.Bagging;
  if(Stock>=0&&G.Stock>Stock&&Near)Sound(G,19);
  Stock=G.Stock;
  UpperSleeve->SetVisibility(false);
  Clean(G,PC,Dt,Test);
  if(G.Stocking&&G.Carried&&!G.Carried->IsHidden()){
   const auto At=G.Carried->GetStaticMeshComponent()->Bounds.Origin;
   Reach(G,Eye,View,At+FVector(-6,4,-2));
  }
 }
};
