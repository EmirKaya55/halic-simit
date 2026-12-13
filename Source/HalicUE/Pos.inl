// POS and card use the same cart mount and materials as the register.
bool CardTest=false;
double TapTime=0;
UProceduralMeshComponent *Terminal=nullptr,*BankCard=nullptr,*Light=nullptr;
bool CardOrder()const{return Waiting>=0&&Requests[Waiting].Card;}
FVector PosPoint()const{return TillPoint()+FVector(-7,-39,-2);}
void BuildPos(){
 auto* Owner=Station.Bag->GetOwner();
 auto Make=[&](PropMesh& P){
  auto* C=ServingStation::Part<UProceduralMeshComponent>(Owner);
  P.Build(C,Station.Bag->GetMaterial(0));return C;
 };
 PropMesh M,B,L;
 const FColor Wine(140,36,39),Dark(22,39,49),Cream(245,226,183),Gold(222,153,61),Mint(75,227,180),Blue(26,103,148);
 M.Block({9,0,-12},{46,27,3},Wine);
 M.Block({9,0,-10},{46,27,1.4},Gold);
 M.Block({19,0,-21},{8,5,17},Wine);
 M.Block({2,0,-7},{29,19,4},Dark);
 M.Block({3,0,-4},{27,18,3},Blue);
 const int TopStart=M.Points.Num();
 M.Block({3,0,-2},{28,17,2},Dark);
 M.Block({11,0,-.8},{10,14,1},Cream);
 M.Block({11,0,-.15},{9,13,.5},Mint);
 for(int J=0;J<3;J++)M.Block({9.+J*2.,0,.2},{.6,4.+J*2.,.25},Dark);
 for(int I=0;I<4;I++)for(int J=0;J<3;J++)
  M.Block({4.-I*3.7,4.8*(J-1),-.3},{2.9,3.9,1.6},I!=3?Cream:J==0?Wine:J==1?Gold:Mint);
 M.Block({-10.7,0,-2},{1,12,1},Dark);
 L.Block({16.5,0,0},{1.3,12,1},Mint);
 const FRotator Tilt(17,0,0);
 for(int V=TopStart;V<M.Points.Num();++V){
  M.Points[V]=Tilt.RotateVector(M.Points[V])+FVector(0,0,3);
  M.Normals[V]=Tilt.RotateVector(M.Normals[V]);
 }
 M.Block({9,0,0},{12,16,8},Dark);
 Terminal=Make(M);Light=Make(L);Light->SetWorldRotation(Tilt);Light->SetVisibility(false);
 B.Block({0,0,0},{.17,9,5.6},Blue);
 B.Block({0,0,1.9},{.2,9,.6},Mint);
 for(int S:{-1,1}){
  B.Block({S*.12,-2.6,0},{.08,1.65,1.35},Gold);
  for(int I=0;I<4;I++)B.Block({S*.12,-3.+I*2.,-1.6},{.08,1.3,.28},Cream);
  B.Block({S*.12,2.7,.3},{.08,2.,.6},Cream);
 }
 BankCard=Make(B);BankCard->SetVisibility(false);
}
void PosButton(APlayerController* PC,int Key){
 if(!TillOpen||Pay!=Payment::Counting||!CardOrder())return;
 TillError.Reset();
 if(Key>=0&&Key<=9){
  if(Selected<10)Selected=10*Selected+Key;
  else TillError=TEXT("Son rakamı silmek için geri tuşuna bas.");
 }else if(Key==10)Selected/=10;
 else if(Key==11){
  if(Selected!=Due()){
   TillError=TEXT("Tutar yanlış. Karttan ödeme alınmadı.");
   Selected=0;return;
  }
  SetTill(PC,false);Pay=Payment::Returning;TapTime=0;Save();
 }
}
float PosScale(float W,float H)const{return FMath::Min(W/460.f,H/610.f);}
int PosHit(APlayerController* PC)const{
 int W,H;PC->GetViewportSize(W,H);
 float X,Y;if(W<=0||H<=0||!PC->GetMousePosition(X,Y))return -1;
 const float S=PosScale(W,H);
 X=(X-W*.5f)/S+180;Y=(Y-H*.5f)/S+74;
 if(X<0||Y<0||X>=368||Y>=280)return -1;
 int Col=int(X/123),Row=int(Y/70);
 if(X-123*Col>=114||Y-70*Row>=61)return -1;
 return Row<3?1+Row*3+Col:Col==0?10:Col==1?0:11;
}
void PosInput(APlayerController* PC){
 const FKey Main[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
 const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
 for(int I=0;I<10;I++)if(PC->WasInputKeyJustPressed(Main[I])||PC->WasInputKeyJustPressed(Pad[I])){PosButton(PC,I);return;}
 if(PC->WasInputKeyJustPressed(EKeys::BackSpace))PosButton(PC,10);
 else if(PC->WasInputKeyJustPressed(EKeys::Enter))PosButton(PC,11);
 else if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))PosButton(PC,PosHit(PC));
}
void TapCard(double Dt){
 const int I=Waiting;
 Holding[I]=Clock+8;
 const bool Reading=Pay==Payment::Returning;
 if(Reading)TapTime+=Dt;
 const double T=Reading?TapTime:0.;
 const double Step=FMath::SmoothStep(0.,.65,T)-FMath::SmoothStep(1.65,2.32,T);
 const double Reach=FMath::SmoothStep(.35,.94,T)-FMath::SmoothStep(1.43,2.,T);
 auto** Parts=Walkers[I].Part;
 const FVector Target=PosPoint()+FVector(0,0,12);
 const FVector Origin=Parts[4]->GetActorLocation();
 const FVector Travel=(Target-FVector(49,0,0)-Origin)*FVector(1,1,0);
 for(auto* Part:Walkers[I].Part)Part->AddActorWorldOffset(Travel*Step);
 Station.Parcels[I]->AddWorldOffset(Travel*Step);
 auto* Upper=Parts[4];auto* Lower=Parts[5];
 const FVector Shoulder=Upper->GetActorLocation(),Elbow=Lower->GetActorLocation();
 const FVector Hand=Lower->GetActorTransform().TransformPosition(FVector(0,0,-100));
 const double A=(Elbow-Shoulder).Size(),B=(Hand-Elbow).Size();
 const FVector To=FMath::Lerp(Hand,Target,Reach)-Shoulder;
 const double Distance=FMath::Clamp(To.Size(),FMath::Abs(A-B)+.01,A+B-.01);
 const FVector Dir=To.GetSafeNormal();
 const double Along=(A*A-B*B+Distance*Distance)/(2.*Distance);
 const FVector Bend=FVector::VectorPlaneProject(FVector(-.3,1.,-.38),Dir).GetSafeNormal();
 const FVector Joint=Shoulder+Dir*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
 const FVector Palm=Shoulder+Dir*Distance;
 if(Reach>0){
  Upper->SetActorRotation(FQuat::FindBetweenNormals(-FVector::UpVector,(Joint-Shoulder).GetSafeNormal()));
  Lower->SetActorLocationAndRotation(Joint,FQuat::FindBetweenNormals(-FVector::UpVector,(Palm-Joint).GetSafeNormal()));
 }
 BankCard->SetWorldLocationAndRotation(Palm+FVector(-2+7*Reach,3,2*Reach),FRotator(-48.*Reach,0,8.*(1.-Reach)));
 Light->SetVisibility(T>=.94&&T<1.8);
 if(T>=2.35){
  Sell(I);BankCard->SetVisibility(false);TapTime=0;
 }
}
