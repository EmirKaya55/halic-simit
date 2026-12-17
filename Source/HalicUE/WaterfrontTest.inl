static int Step=0;
static double Next=.5,Initial=0;
static FString Results;
static ACameraActor* Cam=nullptr;
auto& FX=Life.CoastFX;
if(Game.Clock>=Next){
 Next=Game.Clock+1.12;
 auto View=[&](FVector Eye,FVector Target){
  if(!Cam)Cam=W->SpawnActor<ACameraActor>();
  Cam->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
  PC->SetViewTarget(Cam);
 };
 auto Shot=[&](const TCHAR* File){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
 };
 switch(Step++){
 case 0:
  Game.Elapsed=0;Game.UpdateSun();Initial=FX.Grid[100].Z;
  View({-6580,-3790,350},{-5400,-3140,410});break;
 case 1:
  Shot(TEXT("Morning.png"));
  Results+=FString::Printf(TEXT("Morning=%.2f Posts=%d Boats=%d Wave=%d Wake=%d "),FX.Lit,FX.Lamps.Num(),FX.Boats.Num(),int(Initial!=FX.Grid[100].Z),FX.WakeFaces);break;
 case 2:Game.Elapsed=237;Game.UpdateSun();break;
 case 3:Shot(TEXT("Evening.png"));Results+=FString::Printf(TEXT("Sunset=%.2f "),FX.Lit);break;
 case 4:
  Game.Elapsed=104;Game.UpdateSun();
  if(FX.Boats.Num()){
   auto& Boat=FX.Boats[0];
   FVector P=Boat.Last;
   View(P-Boat.Direction*2200+FVector(-1250,300,1370),P+Boat.Direction*300);
  }break;
 case 5:Shot(TEXT("Ferry.png"));break;
 case 6:
  Game.Stock=24;Game.ShowInventory();Game.OpenGlass=true;
  View({-6010,Halic::Cart,329},{-5800,Halic::Cart,292});break;
 case 7:Shot(TEXT("Steam.png"));Results+=FString::Printf(TEXT("Full=%d "),FX.Plumes);break;
 case 8:Game.Stock=1;Game.ShowInventory();break;
 case 9:Results+=FString::Printf(TEXT("Last=%d "),FX.Plumes);Game.Stock=0;Game.ShowInventory();break;
 default:
  Results+=FString::Printf(TEXT("Empty=%d"),FX.Plumes);
  FFileHelper::SaveStringToFile(Results,*(FPaths::ProjectSavedDir()/TEXT("CoastQA.txt")));
  FPlatformMisc::RequestExit(false);
 }
}
