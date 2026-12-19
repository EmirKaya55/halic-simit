static int StageL=0,FramesL=0,OpenL=0;
static double AtL=0,PeakL=0;
static ACameraActor* FaceCam=nullptr;
if(StageL==0){
 Game.Cafe.Flags=255;Game.SyncCafe();
 if(!Game.Diners[0].Body||!Game.Diners[1].Body){FPlatformMisc::RequestExit(false);return;}
 FaceCam=W->SpawnActor<ACameraActor>();PC->SetViewTarget(FaceCam);
 Life.Sound(Game,Life.Customer(1,0),true);
 AtL=Game.Clock;StageL=1;
}
auto ViewFace=[&](FTransform Head,double Z){
 const FVector Target=Head.TransformPosition({0,0,Z});
 const FVector Eye=Head.TransformPosition({72,12,Z+2});
 FaceCam->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
};
auto CaptureL=[](const TCHAR* Name){
 FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);
};
auto StandL=[&](int Model){
 auto& Actor=Game.Walkers[Model];
 const auto BaseL=Actor.Part[0]->GetActorTransform();
 const FTransform NewL(FQuat::Identity,FVector(-6100,-2990,180),BaseL.GetScale3D());
 for(auto* Piece:Actor.Part)Piece->SetActorTransform(Piece->GetActorTransform().GetRelativeTransform(BaseL)*NewL);
};
if(StageL==1){
 auto* Person=Game.Walkers[1].Part[0];
 StandL(1);
 Life.AnimateLine(Game,.01);ViewFace(Person->GetActorTransform(),153);
 FramesL++;
 if(Life.Mouth->IsVisible()){
  if(!OpenL)CaptureL(TEXT("LipActual.png"));
  OpenL++;PeakL=FMath::Max(PeakL,Life.Jaw);
 }
 if(Game.Clock>AtL+3.5){StageL++;AtL=Game.Clock;}
}else if(StageL<=5){
 const int Model=StageL==2?0:StageL==3?5:StageL==4?4:12;
 const bool Cafe=Model==12;
 auto* Body=Game.Diners[0].Body;
 auto* Person=Game.Walkers[Model%12].Part[0];
 const FVector Pos(-6100,-2990,180);
 if(Cafe){
  Game.Dining.Seats[0].Step=Halic::Shop::PhaseD::WaitingOrder;
  Body->SetVisibility(true);Body->SetWorldLocationAndRotation(Pos+FVector(0,0,85),FRotator::ZeroRotator);
 }else StandL(Model);
 ViewFace(Cafe?Body->GetComponentTransform():Person->GetActorTransform(),Cafe?66:153);
 const int Clip=Cafe?Life.Diner(0,0):Life.Customer(Model,0);
 for(int K=320;K<Life.Len[Clip]/2;K+=320){
  Life.PoseLine(Game,Clip,K,.05);
  if(Life.Jaw>.76)break;
 }
 if(Game.Clock>AtL+.55){
  CaptureL(StageL==2?TEXT("LipAdult.png"):StageL==3?TEXT("LipChild.png"):StageL==4?TEXT("LipBeard.png"):TEXT("LipCafe.png"));
  StageL++;AtL=Game.Clock;
 }
}else{
 int PassedL=0;
 for(int Id=Life.CartBase;Id<Life.ClipCount;Id++){
  if(Id>=Life.CafeBase){
   const int Seat=(Id-Life.CafeBase)/6;
   Game.Dining.Seats[Seat].Step=Halic::Shop::PhaseD::WaitingOrder;
   Game.Diners[Seat].Body->SetVisibility(true);
  }
  double MaxL=0;
  for(int K=0;K<Life.Len[Id]/2;K+=320){
   Life.PoseLine(Game,Id,K,.02);
   MaxL=FMath::Max(MaxL,Life.Jaw);
  }
  Life.PoseLine(Game,Id,Life.Len[Id]/2+400,.06);
  if(MaxL>.35&&!Life.Mouth->IsVisible())PassedL++;
 }
 const auto LogL=FString::Printf(TEXT("Clips=%d Live=%d/%d Peak=%.2f Closed=%d"),PassedL,OpenL,FramesL,PeakL,!Life.Mouth->IsVisible());
 FFileHelper::SaveStringToFile(LogL,*(FPaths::ProjectSavedDir()/TEXT("LipQA.txt")));
 FPlatformMisc::RequestExit(false);
}
