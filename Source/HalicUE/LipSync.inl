// The voice channel is monophonic. Reuse one mouth and follow the speaker
// who owns the clip, even after the customer leaves the service point.
Mesh* Mouth=nullptr;
TWeakObjectPtr<USoundWaveProcedural> Dialogue;
int Spoken=-1;
double StartedSpeaking=0,Jaw=0,Spread=0;
void MakeMouth(Shop& G){
 Halic::PropMesh Shape;
 // Horizontal strips form a tapered lip, upper teeth and a recessed tongue.
 const FColor Lip(106,44,38),Dark(51,21,24);
 auto Band=[&](double Z0,double R0,double Z1,double R1,FColor Color){
  Shape.Face({0,-R0,Z0},{0,R0,Z0},{0,R1,Z1},{0,-R1,Z1},Color);
 };
 Band(-.5,.23,-.39,.40,Lip);
 Band(-.39,.40,-.21,.48,FColor(173,76,71));
 Band(-.21,.48,.19,.5,Dark);
 Band(.19,.5,.34,.42,Dark);
 Band(.34,.42,.5,.26,Lip);
 Shape.Face({.025,-.32,.19},{.025,.32,.19},{.025,.34,.34},{.025,-.34,.34},FColor(234,211,186));
 Mouth=Halic::ServingStation::Part<Mesh>(G.Station.Bread->GetOwner());
 Shape.Build(Mouth,G.Station.Bread->GetMaterial(0));
 Mouth->SetCastShadow(false);Mouth->SetVisibility(false);
}
void CloseMouth(){
 Jaw=Spread=0;
 if(Mouth&&Mouth->IsVisible())Mouth->SetVisibility(false);
}
void StartLine(int Id,USoundWaveProcedural* Wave){
 CloseMouth();Spoken=Id;Dialogue=Wave;StartedSpeaking=FPlatformTime::Seconds();
}
void AnimateLine(Shop& G,double Dt){
 if(!Mouth||Spoken<CartBase||!Dialogue.IsValid()||!Tracks[0].Audio.IsValid()||
    !Tracks[0].Audio->IsPlaying()||!Volume||G.Closed)return CloseMouth();
 const int Total=Len[Spoken]/2;
 // The mixer reads PCM ahead in blocks. Interpolate with real time, but
 // never sample beyond the bytes that the audio device has requested.
 const int Read=Total-Dialogue->GetAvailableAudioByteCount()/2;
 const double Elapsed=FPlatformTime::Seconds()-StartedSpeaking;
 if(Read<=0||Elapsed>=Total/16000.+.04)return CloseMouth();
 const int Sample=FMath::Min(Read,FMath::Max(0,int((Elapsed-.04)*16000)));
 PoseLine(G,Spoken,Sample,Dt);
}
void PoseLine(Shop& G,int Id,int Sample,double Dt){
 const bool Cafe=Id>=CafeBase;
 const int I=Cafe?(Id-CafeBase)/6:(Id-CartBase)/12;
 if(Cafe){
  if(!G.CafeActive()||!IsValid(G.Diners[I].Body)||!G.Diners[I].Body->IsVisible()||G.Dining.Seats[I].Step==Shop::PhaseD::Empty)return CloseMouth();
 }else if(!G.Walkers[I].Part[0]||G.Walkers[I].Part[0]->IsHidden())return CloseMouth();
 const auto Head=Cafe?G.Diners[I].Body->GetComponentTransform():G.Walkers[I].Part[0]->GetActorTransform();
 // 40 ms at 16 kHz. Normalized first difference measures high-frequency
 // energy so that sibilants make a wider, shallower mouth than vowels.
 const int A=FMath::Max(0,Sample-320),B=FMath::Min(Len[Id]/2,Sample+320);
 double Power=0,Edge=0,PrevSample=0;
 for(int K=A;K<B;K++){
  int16 Value;
  FMemory::Memcpy(&Value,AudioData.GetData()+Off[Id]+K*2,2);
  const double V=Value/32768.;
  Power+=V*V;
  if(K>A)Edge+=FMath::Square(V-PrevSample);
  PrevSample=V;
 }
 double Level=FMath::Sqrt(Power/FMath::Max(1,B-A));
 const double Bright=FMath::Clamp(FMath::Sqrt(Edge/(Power+1.e-8))-.13,0.,1.);
 const double Open=FMath::Clamp((Level-.008)/.155,0.,1.);
 Jaw=FMath::FInterpTo(Jaw,FMath::Sqrt(Open)*(1.-.48*Bright),Dt,Open>Jaw?31.:23.);
 Spread=FMath::FInterpTo(Spread,Bright,Dt,24.);
 if(Jaw<.065)return CloseMouth();
 const bool Child=I==2||I==5||I==8,Whiskers=I==4||I==6;
 const double Depth=Cafe?14.1:Whiskers?19.19:Child?20.13:17.25;
 const double Height=Cafe?60.:Whiskers?146.6:148.1;
 const double Gap=(Cafe?1.6:1.2)+(Cafe?3.6:3.25)*Jaw;
 const double Width=(Cafe?9.4:6.6)*(1.+.24*Spread-.06*Jaw);
 const FVector Anchor(Depth,0,Height-.30*Jaw*(Cafe?3.6:3.25));
 Mouth->SetWorldTransform(FTransform(Head.GetRotation(),Head.TransformPosition(Anchor),
  Head.GetScale3D()*FVector(1,Width,Gap)));
 Mouth->SetVisibility(true);
}
