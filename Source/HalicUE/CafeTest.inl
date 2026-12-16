static int Step=0;
static FString Log;
auto Check=[&](bool Result,FString Name){Log+=(Result?TEXT("PASS "):TEXT("FAIL "))+Name+TEXT("\n");};
auto View=[&](double X,double Y,double Pitch,double Yaw){
 PC->GetPawn()->TeleportTo({X,Halic::Bakery+Y,276},FRotator::ZeroRotator,false,true);
 PC->SetControlRotation(FRotator(Pitch,Yaw,0));
};
auto Photo=[&](FString Name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);};
if(Game.Clock>.8*Step){
 using App=Halic::Shop::App;
 switch(Step++){
 case 0:View(-4560,0,4,0);break;
 case 1:Photo(TEXT("Front.png"));break;
 case 2:View(-3780,0,-9,0);break;
 case 3:Photo(TEXT("Empty.png"));break;
 case 4:{
  Game.SetPhone(true);Game.Page=App::CafeMenu;Game.PhoneRoot->SetVisibility(false,true);
  Game.CafeClick(90);Check(!Game.Cafe.Flags&&Game.Cash==300,TEXT("Low balance"));
  Game.Cash=3000;Game.CafeClick(91);Check(!Game.Cafe.Flags,TEXT("Ownership"));
  for(int I=90;I<=95;I++){Game.CafeClick(I);Game.CafeClick(I);}
  Check(Game.Cafe.Flags==63&&Game.Cash==840,TEXT("Single charge"));
  Game.ScreenOrigin={0,0};Game.ScreenSize={486,620};
  Game.ClickPhone({244,450});Game.ClickPhone({300,402});
  for(int I:{3,0,27})Game.ClickPhone({43.+40*(I%11),187.+48*(I/11)});
  Game.ClickPhone({245,472});Check(FString(Game.Cafe.Name)==TEXT("ÇAY"),TEXT("Turkish name"));
  Game.Elapsed=240;Game.BranchTrade();Game.BranchTrade();
  Check(Game.Cafe.Net==750&&Game.Cash==1590,TEXT("Auto sales"));
  Halic::Shop::Record R{};Game.Snapshot(R,PC);
  Check(Game.ValidRecord(R)&&R.Venue.Flags==63,TEXT("Record"));
  Game.Prefix=FPaths::ProjectSavedDir()/TEXT("CafeQA");
  Game.NoSave=false;Game.Generation=uint64(FDateTime::UtcNow().GetTicks());Game.Save();Game.NoSave=true;
  Check(Game.Read(Game.Generation%2,R)&&R.Venue.Flags==63&&R.Venue.Net==750&&FString(R.Venue.Name)==TEXT("ÇAY"),TEXT("Cafe save roundtrip"));
  R.Version=10;R.CRC10=FCrc::MemCrc32(&R,STRUCT_OFFSET(Halic::Shop::Record,CRC10));
  TArray<uint8> Bytes;Bytes.Append(reinterpret_cast<uint8*>(&R),STRUCT_OFFSET(Halic::Shop::Record,Venue));
  Check(FFileHelper::SaveArrayToFile(Bytes,*Game.Slot(2))&&Game.Read(2,R)&&!R.Venue.Flags&&R.Money==1590,TEXT("v10 migration"));
  break;
 }
 case 5:Photo(TEXT("Panel.png"));break;
 case 6:Game.SetPhone(false);break;
 case 7:Photo(TEXT("Cafe.png"));break;
 case 8:Game.Page=App::CafeMenu;Game.PhoneOpen=true;Game.CafeClick(96);Game.Draft=TEXT("IŞIĞIN SİMİDİ");Game.CafeClick(146);Game.PhoneOpen=false;View(-4560,0,4,0);break;
 case 9:Photo(TEXT("Owned.png"));break;
 case 10:View(-3750,0,-18,54);break;
 case 11:Photo(TEXT("Seats.png"));break;
 default:FFileHelper::SaveStringToFile(Log,*(FPaths::ProjectSavedDir()/TEXT("CafeQA.txt")));FPlatformMisc::RequestExit(false);
 }
}
