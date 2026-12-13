int FocusBuyer=-1;
bool CanHandOver=false;
void Sell(int I){
 const int Amount=Bonus();
 Station.Packed[I]=true;Near[I]=true;
 Rings[--Stock]->SetActorHiddenInGame(true);
 ++Sold;Cash+=15+Amount;
 TipTotal+=Amount;
 Holding[I]=Clock+8;
 Hands[I]->SetActorHiddenInGame(false);
 Station.Sack=false;
 Depart(I,true);
 Say(FString::Printf(TEXT("Simit +15 TL   |   Bahşiş +%d TL"),Amount));
}
bool LookingGlass=false,ByTools=false,ByCart=false;
int ToolTarget=0;
enum class Action {None,Use,Tongs,Bag,Pick,Pack,Give};
void Handle(APlayerController* PC,Action Key,bool AtCart){
 FVector Eye;FRotator View;
 PC->GetPlayerViewPoint(Eye,View);
 const FVector Ray=View.Vector();
 const FVector Local=Eye-FVector(CartOffset,0);
 const double Dist=Ray.X>.05?(-5843.-Local.X)/Ray.X:-1.;
 const FVector Hit=Local+Ray*Dist;
 LookingGlass=Dist>0&&Dist<205&&FMath::Abs(Hit.Y-Cart)<104+Wing()&&Hit.Z>288&&Hit.Z<387;
 ByTools=FVector::Dist(Eye,Station.Tray+FVector(17,0,8))<172;
 ByCart=AtCart;
 ToolTarget=0;
 double Best=.965;
 if(ByTools)for(int I=1;I<=2;I++){
  const FVector Point=I==1?Station.Tray:Station.BagBase+FVector(0,0,12);
  const double Dot=Ray.Dot((Point-Eye).GetSafeNormal());
  if(Dot>Best){Best=Dot;ToolTarget=I;}
 }
 const bool Working=Station.Bread&&!Pushing&&!PhoneOpen&&!Stocking&&Elapsed<Duration;
 if(!Working||(!AtCart&&!ByTools&&!LookingGlass)){
  Station.ResetTools();
  return;
 }
 if(Key==Action::Use){
  if(ToolTarget)Key=ToolTarget==1?Action::Tongs:Action::Bag;
  else if(LookingGlass&&Pane){
   OpenGlass=!OpenGlass;
   if(Notice==TEXT("Ön camı aç")||Notice==TEXT("Ön cama bak"))Until=0;
  }
 }
 if(ByTools&&!Tip.Active()){
  if(Key==Action::Tongs)Station.Tongs=!Station.Tongs;
  if(Key==Action::Bag)Station.Sack=!Station.Sack;
 }
 if(Key==Action::Pick&&Waiting>=0&&Stock&&Station.Sack&&Station.Tongs&&!Tip.Active()){
  if(!LookingGlass)Say(TEXT("Ön cama bak"));
  else if(!OpenGlass||Lift<.99)Say(TEXT("Ön camı aç"));
  else {Until=0;Tip.Start(Waiting,Clock,Requests[Waiting].TipUntil);}
 }
 if(Tip.Active()&&!Tip.Bagging&&Key==Action::Pack){
  Tip.Bagging=true;Tip.ReadyAt=FMath::Max(Clock,Tip.PickedAt+.34)+TipOrder::WrapSeconds;
 }
 if(Key==Action::Give&&CanHandOver)Sell(Waiting);
}
void Serve(APlayerController* PC,bool AtCart,bool Simulate){
 const bool Available=(AtCart||Simulate)&&!Stocking&&!PhoneOpen&&Stock>0&&Waiting>=0&&Elapsed<Duration;
 if(!Available&&Tip.Active()){Tip={};Say(TEXT("Teslim edilmedi · Simit stokta kaldı"));}
 CanHandOver=Available&&Tip.Ready(Clock)&&(Simulate||(XY(PC->GetPawn())-XY(Buyers[Waiting])).Size()<=100.+ServiceRadius());
 FocusBuyer=Available?Waiting:-1;
 Action Key=Action::None;
 if(PC->WasInputKeyJustPressed(EKeys::One))Key=Action::Tongs;
 else if(PC->WasInputKeyJustPressed(EKeys::Two))Key=Action::Bag;
 else if(PC->WasInputKeyJustPressed(EKeys::E))Key=Action::Use;
 else if(PC->WasInputKeyJustPressed(EKeys::F))Key=Action::Pick;
 else if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))Key=Action::Pack;
 else if(PC->WasInputKeyJustPressed(EKeys::R))Key=Action::Give;
 if(Simulate&&Available){
  if(!Tip.Active()){Station.Tongs=Station.Sack=true;Tip.Start(Waiting,Clock,Requests[Waiting].TipUntil);}
  Key=CanHandOver?Action::Give:Action::Pack;
 }
 Handle(PC,Key,AtCart||Simulate);
 if(!Stocking&&Stock)Rings[Stock-1]->SetActorHiddenInGame(Tip.Active());
 if(Station.Tongs||Station.Sack){
  FVector Eye;FRotator View;
  PC->GetPlayerViewPoint(Eye,View);
  Station.PoseTools(Eye,View,Tip,Clock,Stock?Rings[Stock-1]->GetComponentsBoundingBox(true).GetCenter():Eye);
 }else Station.ResetTools();
 for(int I=0;I<12;I++){
  if(Holding[I]>Clock)Hands[I]->SetActorLocationAndRotation(Arm[I]->GetActorTransform().TransformPosition(FVector(0,0,-100)),Buyers[I]->GetActorRotation());
  else if(Holding[I]>0){Hands[I]->SetActorHiddenInGame(true);Holding[I]=0;}
  Station.Carry(I,Hands[I],Holding[I]>Clock);
 }
}
FString TipHint()const{
 if(Tip.Active()){
  if(!Tip.Bagging)return TEXT("Sol tık  ·  Simidi keseye koy");
  if(!Tip.Ready(Clock))return TEXT("Keseye yerleştiriliyor…");
  return CanHandOver?TEXT("R  ·  Keseyi teslim et"):TEXT("Müşteriye yaklaş");
 }
 if(ToolTarget==1)return Station.Tongs?TEXT("E  Maşayı bırak   |   2  Kese"):TEXT("E  Maşayı al   |   2  Kese");
 if(ToolTarget==2)return Station.Sack?TEXT("E  Keseyi bırak   |   1  Maşa"):TEXT("E  Keseyi al   |   1  Maşa");
 if(LookingGlass&&!OpenGlass)return TEXT("E  Ön camı aç");
 if(LookingGlass&&(!Station.Tongs||!Station.Sack))return TEXT("E  Camı kapat   |   Masadan maşa ve kese al");
 if(!Station.Tongs||!Station.Sack){
  if(ByTools)return TEXT("1  Maşa   |   2  Kese kağıdı");
  return TEXT("Servis masasından maşa ve kese al");
 }
 if(Waiting<0||!Stock)return LookingGlass?TEXT("E  Camı kapat   |   Müşteri bekleniyor"):TEXT("Müşteri bekleniyor");
 if(!LookingGlass)return TEXT("Vitrinin ön camına bak");
 return TEXT("F  Simidi al   |   E  Camı kapat");
}
