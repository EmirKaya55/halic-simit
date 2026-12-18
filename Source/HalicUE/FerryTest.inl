static int StageF=0;
static double NextF=0;
static FString Report;
if(Game.Clock>=NextF){
 NextF=Game.Clock+.85;
 auto Seek=[&](double T){
  Game.City->Pause();
  Game.City->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(float(T),EUpdatePositionMethod::Jump));
 };
 auto Capture=[&](const TCHAR* Name){
  const auto& C=Life.Passengers;
  Report+=FString::Printf(TEXT("%s visible=%d exiting=%d waiting=%d boarding=%d\n"),Name,C.Visible,C.Exiting,C.Waiting,C.Boarding);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);
 };
 switch(StageF++){
 case 0:{
  int Bad=0;
  for(int I=0;I<6;I++){
   auto S=Game.SailingAt(I,17);
   for(int A=0;A<=8;A++)for(int B=0;B<=8;B++){
    S.Schedule(S.DurationSec,A,B);
    if(S.ExitEnd>=S.DurationSec||S.BoardAt<=S.ExitEnd||(B&&S.Aboard(B-1)>=S.DurationSec))Bad++;
   }
  }
  TSet<int> Pairs;
  for(int I=1;I<=512;I++){
   Game.SailingSerial()=I;
   auto S=Game.SailingAt(0,17);
   Pairs.Add(10*S.Off+S.On);
  }
  for(int I=1;I<10000;I++){
   Game.SailingSerial()=I;
   auto S=Game.SailingAt(0,17);
   if(S.Off==5&&S.On==7&&S.Shopper)break;
  }
  Report=FString::Printf(TEXT("486 schedules bad=%d distinct=%d\n"),Bad,Pairs.Num());
  auto* CameraF=W->SpawnActor<ACameraActor>();
  FVector Eye(-6890,-1450,630);
  CameraF->SetActorLocationAndRotation(Eye,(FVector(-6000,-1050,228)-Eye).Rotation());PC->SetViewTarget(CameraF);
  Seek(16);break;
 }
 case 1:Capture(TEXT("FerryWait.png"));break;
 case 2:Seek(18.5);break;
 case 3:Capture(TEXT("FerryLanding.png"));break;
 case 4:Seek(17+Game.SailingAt(0,17).BoardAt+1.1);break;
 case 5:Capture(TEXT("FerryBoard.png"));break;
 case 6:
  Game.OnDuty=true;Game.Stock=24;Game.Waiting=-1;Game.NextBuyer=0;
  for(int I=0;I<12;I++){Game.Walkers[I].Visits=false;Game.Walkers[I].Phase=10+I;}
  Seek(17+Game.SailingAt(0,17).AtSquare(0)+.14);break;
 default:{
  auto S=Game.SailingAt(0,17);
  Halic::Shop::Record Rec{};Game.Snapshot(Rec,PC);
  Game.FerryBuyer=-1;Game.ReadHarbour(Rec.Padding);
  Report+=FString::Printf(TEXT("off=%d on=%d model=%d restored=%d valid=%d serial=%d\n"),S.Off,S.On,S.Model,Game.FerryBuyer,int(Game.ValidRecord(Rec)),int(Rec.Items.Units[0]==Game.SailingSerial()));
  for(int I=0;I<230;I++)Game.QueueStep(.05);
  Report+=FString::Printf(TEXT("counter=%d\n"),Game.Waiting);
  FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("FerryQA.txt")));FPlatformMisc::RequestExit(false);break;
 }
 }
}
