static ACameraActor* Cam=nullptr;
static int ShotIndex=0;
static double Next=0;
if(Game.Clock>=Next){
 Next=Game.Clock+1.;
 auto View=[&](FVector Eye,FVector Target){
  if(!Cam)Cam=W->SpawnActor<ACameraActor>();
  Cam->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());PC->SetViewTarget(Cam);
 };
 auto Shot=[](const TCHAR* Name){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);
 };
 auto& FX=Life.CoastFX;
 auto Island=FX.Maiden(),Tower=FX.Galata();
 switch(ShotIndex++){
  case 0:Game.Elapsed=120;Game.UpdateSun();View({-5660,-2070,356},{-5160,3900,1160});break;
  case 1:Shot(TEXT("Skyline.png"));break;
  case 2:View(Island+FVector(-1220,-1820,787),Island+FVector(0,0,850));break;
  case 3:Shot(TEXT("Maiden.png"));break;
  case 4:View(Tower+FVector(2150,-5330,2410),Tower+FVector(0,0,2590));break;
  case 5:Shot(TEXT("Galata.png"));break;
  default:{
   FString Details;int Checks=0,Blocked=0,Stopped=0,Miss=0;
   for(int Layout=0;Layout<3;Layout++){
    Game.CartLevel=Layout;Game.UpdateDisplay();Game.PlaceCart(Layout==2?FVector2D(320,260):Layout==1?FVector2D(-240,-320):FVector2D::ZeroVector);
    Game.Firm.Open=Layout?7:0;Game.SyncOutlets();Game.News=Layout?Halic::Shop::Street::Rival:Halic::Shop::Street::Quiet;Game.ShowNews();
    for(int I=0;I<12;I++)for(int Visit=0;Visit<2;Visit++){
     FVector2D Dir(0,0),Prev(0,0);
     for(int F=-324;F<=324;F++){
      FVector2D P=Game.FootPosition(I,F/12.,Visit!=0,Dir);
      if(!F&&Visit&&(P-Halic::SalesCounter-Game.CartOffset).Size()>100)++Miss;
      if(F>-324&&!Game.WalkClear(Prev,P,0)){
       ++Blocked;
       if(Blocked<6)Details+=FString::Printf(TEXT(" Layout%d I%d F%d %s -> %s"),Layout,I,F,*Prev.ToString(),*P.ToString());
      }
      if(Game.Paths[I].Points.Num()<2)++Stopped;
      Prev=P;Checks++;
     }
    }
   }
   FString Result=FString::Printf(TEXT("Checks=%d Blocked=%d Stopped=%d Miss=%d Ships=%d"),Checks,Blocked,Stopped,Miss,FX.Boats.Num());
   FFileHelper::SaveStringToFile(Result+Details,*(FPaths::ProjectSavedDir()/TEXT("SkyQA.txt")));
   FPlatformMisc::RequestExit(false);break;
  }
 }
}
