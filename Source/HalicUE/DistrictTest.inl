static int StageE=0;
static ACameraActor* CameraE=nullptr;
static double NextE=0;
if(Game.Clock>=NextE){
 NextE=Game.Clock+.85;
 if(!CameraE){CameraE=W->SpawnActor<ACameraActor>();PC->SetViewTarget(CameraE);}
 struct FrameE { FVector Eye,Target;const TCHAR* Name; };
 const FrameE Shots[]={
  {{-5900,-2820,369},{-6100,-1810,409},TEXT("Iskele.png")},
  {{-6290,-3590,378},{-7100,-3790,360},TEXT("Balik.png")},
  {{-3170,-7520,530},{-1950,-8230,515},TEXT("Market.png")},
  {{-2640,-7410,502},{-2850,-8270,492},TEXT("Baharat.png")},
  {{-5470,-2240,410},{-2390,-9300,1670},TEXT("Silhouette.png")},
  {{-6300,-4120,535},{-5150,-3280,210},TEXT("Square.png")},
  {{-6500,-3490,315},{-6990,-3192,480},TEXT("Tree.png")},
  {{-5200,-3820,347},{-6100,-1730,412},TEXT("Dusk.png")},
  {{-3260,-3700,410},{-3200,-4120,25},TEXT("Shore.png")}
 };
 if(StageE>=int(UE_ARRAY_COUNT(Shots))*2){
  FString Info=FString::Printf(TEXT("Trees=%d Imported=%d Rocks=%d Pots=%d Leaves=%d Windows=%d Lights=%d Walkers=%d Clear=%d Kiosk=%d"),Life.CoastFX.TreeCount,Life.CoastFX.ImportedTrees,Life.CoastFX.RockCount,Life.CoastFX.PotCount,Life.CoastFX.LeafCount,Life.CoastFX.WindowCount,Life.CoastFX.Lamps.Num(),Game.Steps.Num(),Game.WalkClear({-6100,-2200},{-6100,-1650}),!Game.WalkClear({-6710,-3790},{-7100,-3790}));
  FFileHelper::SaveStringToFile(Info,*(FPaths::ProjectSavedDir()/TEXT("DistrictQA.txt")));
  FPlatformMisc::RequestExit(false);
 }else{
  const auto& View=Shots[StageE/2];
  if(StageE%2)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/View.Name),false,false);
  else{
   Game.Elapsed=StageE==14?223:62;Game.UpdateSun();
   CameraE->SetActorLocationAndRotation(View.Eye,(View.Target-View.Eye).Rotation());
  }
  ++StageE;
 }
}
