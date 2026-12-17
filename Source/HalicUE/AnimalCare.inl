// A single shared animation is started by the host. Its age travels with the stock snapshot.
struct Visit {
 int32 Mode=0,Target=-1,Player=0;
 float X=0,Y=0,Z=0,FromX=0,FromY=0,FromZ=0,Yaw=0,Age=0;
 FVector Food()const{return {X,Y,Z};}
 FVector Source()const{return {FromX,FromY,FromZ};}
 double Length()const{return Mode==12?7.:Mode==11?3.5:2.2;}
 bool Valid()const{
  return (!Mode||((Mode==10||Mode==11)&&Target>=0&&Target<5)||(Mode==12&&Target==-1))
    &&Player>=0&&Player<4&&Age>=0&&Age<10&&Food().Size()<110000&&Source().Size()<110000&&FMath::Abs(Yaw)<720;
 }
} Treat;
double VisitStart=-100;
float Delays[5]{};
FVector PetAt[5]{};
bool Visiting()const{return Treat.Mode&&Clock-VisitStart<Treat.Length();}
int PetFocus(APlayerController* PC)const{
 FVector Eye;FRotator R;PC->GetPlayerViewPoint(Eye,R);
 int Best=-1;double Score=.79;
 for(int J=0;J<5;J++){
  const FVector V=PetAt[J]-Eye;
  if(V.Size2D()>205||FMath::Abs(V.Z)>225)continue;
  const double Facing=R.Vector().Dot(V.GetSafeNormal());
  if(Facing>Score){Score=Facing;Best=J;}
 }
 return Best;
}
int AnimalKey(APlayerController* PC)const{
 if(PhoneOpen||Pushing||Closed||TillOpen||AtTitle)return 0;
 if(PC->WasInputKeyJustPressed(EKeys::K))return 10;
 if(PC->WasInputKeyJustPressed(EKeys::H))return 11;
 return PC->WasInputKeyJustPressed(EKeys::T)?12:0;
}
FString VisitError(int Mode,int Target)const{
 if(Visiting())return TEXT("Biraz bekle");
 if(Mode!=12&&(Target<0||Target>=5))return TEXT("Kediye veya köpeğe yaklaş ve bak");
 if(Mode!=10){
  if(Stocking||Stock<=Requested())return TEXT("Vitrinde boşta simit yok");
  if(Cash+(Stock-1)*Book.Price[0]<BaseBatch*UnitCost)return TEXT("Yeni sipariş için simit ayırmalısın");
 }
 return {};
}
bool Meet(int Mode,int Target,int Player,FVector From,double Yaw){
 if(Mode<10||Mode>12||Closed||AtTitle||Pushing||!VisitError(Mode,Target).IsEmpty())return false;
 const bool Toss=Mode==12;
 FVector To;
 FVector Origin=From+FVector(0,0,44);
 FCollisionQueryParams Query(SCENE_QUERY_STAT(FeedPath),false,World->GetFirstPlayerController()->GetPawn());
 if(Toss){
  const FVector Ahead=FRotator(0,Yaw,0).Vector();
  bool Found=false;
  for(int J=0;J<5;J++){
   FVector P=From+Ahead*(420.-J*55);
   FHitResult H;
   if(!World->LineTraceSingleByChannel(H,P+FVector(0,0,90),P-FVector(0,0,300),ECC_Pawn,Query)||
     H.ImpactNormal.Z<.94||!PavingHeight(H.ImpactPoint.Z))continue;
   To=H.ImpactPoint+FVector(0,0,3);
   if(World->LineTraceTestByChannel(Origin,To,ECC_Pawn,Query)||
      World->LineTraceTestByChannel(To,To+FVector(0,0,500),ECC_Pawn,Query))continue;
   Found=true;break;
  }
  if(!Found)return false;
 }else{
  const auto Pet=PetAt[Target];
  if(FVector::Dist2D(Pet,From)>230||FMath::Abs(Pet.Z-From.Z)>160||
     World->LineTraceTestByChannel(Origin,Pet,ECC_Pawn,Query))return false;
  Yaw=(From-Pet).Rotation().Yaw;
  To=Pet+FRotator(0,Yaw,0).Vector()*(Target<3?36.:56.);To.Z=WalkZ+3;
 }
 Treat={};Treat.Mode=Mode;Treat.Target=Toss?-1:Target;Treat.Player=Player;
 Treat.X=To.X;Treat.Y=To.Y;Treat.Z=To.Z;Treat.Yaw=Yaw;
 Treat.FromX=Origin.X;Treat.FromY=Origin.Y;Treat.FromZ=Origin.Z;VisitStart=Clock;
 if(!Toss)Delays[Target]+=Treat.Length();
 if(Mode!=10){
  UseDiscount(0,1,false);
  if(!--Stock)Firm.Homemade=0;
  Rings[Stock-(Paying()?Requested():Tip.Reserved())]->SetActorHiddenInGame(true);
  Save();
 }
 return true;
}
