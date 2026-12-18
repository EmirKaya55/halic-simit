// The six Rampa tracks use a 648-frame sequence at 12 fps. These are the
// first and last fully extended frames, not the boat's approach interval.
struct Landing {
 FVector2D Quay;
 int First,Last;
};
static const Landing& Pier(int I){
 static const Landing Ports[]={
  {{-6100,Cart+1800},204,304},{{-2200,-4349.8453},516,588},
  {{400,-4804.6581},276,358},{{3100,-5459.4008},448,518},
  {{11200,-6650.0642},192,276},{{15600,-7397.275},378,450}
 };
 return Ports[I];
}
struct Sailing {
 double Age=0,DurationSec=0,Speed=0,BoardAt=0,ExitEnd=0;
 int Off=0,On=0,Model=0;
 bool Shopper=false;
 static constexpr double Gap=66,Door=276,Turn=42,Queue=-80;
 void Schedule(double Seconds,int Arrivals,int Departures){
  DurationSec=Seconds;Off=Arrivals;On=Departures;
  const double Out=Off?Door-Turn+Gap*(Off-1):0;
  const double In=On?Door-Queue+Gap*(On-1):0;
  Speed=FMath::Max(170.,(Out+In+90)/(Seconds-.30));
  ExitEnd=.14+Out/Speed;
  BoardAt=ExitEnd+90/Speed;
 }
 double OffStart(int J)const{return .14+J*Gap/Speed;}
 double Ashore(int J)const{return OffStart(J)+(Door-Turn)/Speed;}
 double AtSquare(int J)const{return Ashore(J)+970./164.;}
 double Aboard(int J)const{return BoardAt+(Door-Queue+Gap*J)/Speed;}
};
// Simit stock already lives in Stock. Slot zero of the existing extras array
// is reserved for the shared sailing serial so old saves and packets still fit.
int32& SailingSerial(){return Goods.Units[0];}
int FerryBuyer=-1;
bool MetFerry=false;
double PreviousHarbourTime=-1;
Sailing SailingAt(int I,double Time)const{
 auto& Port=Pier(I);
 Sailing S;
 double Raw=Time-Port.First/12.;
 int Cycle=FMath::FloorToInt((Raw+23.)/54.);
 S.Age=Raw-54.*Cycle;
 uint32 Key=(uint32(Goods.Units[0])+uint32(Cycle))&0x7fffffffu;
 Key+=uint32(I)*2246822519u;
 Key=(Key^(Key>>16))*0x7feb352du;
 Key=(Key^(Key>>15))*0x846ca68bu;
 FRandomStream R{int32(Key^(Key>>16))};
 int Off=R.RandRange(0,8);
 int On=R.RandRange(0,8);
 S.Schedule((Port.Last-Port.First)/12.,Off,On);
 S.Model=R.RandRange(0,11);S.Shopper=R.FRand()<.65f;
 return S;
}
void HarbourStep(double T){
 if(!SailingSerial())SailingSerial()=FMath::RandRange(1,1000000000);
 if(PreviousHarbourTime>T+27.){
  SailingSerial()=SailingSerial()==MAX_int32?1:SailingSerial()+1;
  MetFerry=false;
 }
 PreviousHarbourTime=T;
 if(FerryBuyer>=0&&Walkers[FerryBuyer].Phase>=0)FerryBuyer=-1;
 const Sailing S=SailingAt(0,T);
 if(MetFerry||!S.Off||!S.Shopper||S.Age<S.AtSquare(0)||S.Age>S.AtSquare(0)+.55)return;
 if(!Trading()||Pushing||Stocking||!Stock||Waiting>=0||News==Street::Missed||NextBuyer>Clock+10.5)return;
 if(Holding[S.Model]>Clock)return;
 for(const auto& W:Walkers)if(W.Visits&&W.Phase<=0)return;
 MetFerry=true;FerryBuyer=S.Model;
 Walkers[FerryBuyer].Phase=-11.;Walkers[FerryBuyer].Visits=true;
}
void ReadHarbour(uint32 Bits){
 const int Code=(Bits>>26)&15;
 FerryBuyer=Code<=12?Code-1:-1;MetFerry=(Bits&(1u<<30))!=0;
 if(FerryBuyer>=0)Walkers[FerryBuyer].Visits=true;
}
