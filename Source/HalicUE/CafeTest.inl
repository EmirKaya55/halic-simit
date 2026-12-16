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
  Check(Game.Cafe.Net==0&&Game.Cash==840,TEXT("No automatic sales"));
  Halic::Shop::Record R{};Game.Snapshot(R,PC);
  Check(Game.ValidRecord(R)&&R.Venue.Flags==63,TEXT("Record"));
  Game.Prefix=FPaths::ProjectSavedDir()/TEXT("CafeQA");
  Game.NoSave=false;Game.Generation=uint64(FDateTime::UtcNow().GetTicks());Game.Save();Game.NoSave=true;
  Check(Game.Read(Game.Generation%2,R)&&R.Venue.Flags==63&&R.Venue.Net==0&&FString(R.Venue.Name)==TEXT("ÇAY"),TEXT("Cafe save roundtrip"));
  R.Version=11;R.CRC11=FCrc::MemCrc32(&R,STRUCT_OFFSET(Halic::Shop::Record,CRC11));
  TArray<uint8> Prior;Prior.Append(reinterpret_cast<uint8*>(&R),STRUCT_OFFSET(Halic::Shop::Record,Tables));
  Check(FFileHelper::SaveArrayToFile(Prior,*Game.Slot(3))&&Game.Read(3,R)&&R.Venue.Flags==63&&R.Money==840,TEXT("v11 migration"));
  R.Version=10;R.CRC10=FCrc::MemCrc32(&R,STRUCT_OFFSET(Halic::Shop::Record,CRC10));
  TArray<uint8> Bytes;Bytes.Append(reinterpret_cast<uint8*>(&R),STRUCT_OFFSET(Halic::Shop::Record,Venue));
  Check(FFileHelper::SaveArrayToFile(Bytes,*Game.Slot(2))&&Game.Read(2,R)&&!R.Venue.Flags&&R.Money==840,TEXT("v10 migration"));
  break;
 }
 case 5:Photo(TEXT("Panel.png"));break;
 case 6:Game.SetPhone(false);break;
 case 7:Photo(TEXT("Cafe.png"));break;
 case 8:Game.Page=App::CafeMenu;Game.PhoneOpen=true;Game.CafeClick(96);Game.Draft=TEXT("IŞIĞIN SİMİDİ");Game.CafeClick(146);Game.PhoneOpen=false;View(-4560,0,4,0);break;
 case 9:Photo(TEXT("Owned.png"));break;
 case 10:View(-3750,0,-18,54);break;
 case 11:Photo(TEXT("Seats.png"));Game.Elapsed=10;Game.Dining={};Game.StepDining(.1);break;
 case 12:View(-3610,0,-16,110);Game.StepDining(5);break;
 case 13:{
  Photo(TEXT("Dining.png"));
  auto Table=Game.DiningSpot(0),Tea=Game.DiningSpot(2),Toast=Game.DiningSpot(3);
  int Code=Game.DineCode(Table,1);
  Game.DineAction(Tea,1,Code);
  Check(Code&&Game.DineCode(Table,1)==Code,TEXT("Position check"));
  FHalicRoom::Input Order{};
  Order.Command=16;Order.Me={float(Table.X),float(Table.Y),276,0};Order.Value=Code;
  Room.Action(Game,Order,PC,1);Room.Action(Game,Order,PC,2);
  Check(Game.Dining.Seats[0].Step==Halic::Shop::PhaseD::Ordered,TEXT("Co-op order replay"));
  Game.DineAction(Game.DiningSpot(1),2,Game.DineCode(Game.DiningSpot(1),2));
  Game.DineAction(Tea,2,Game.DineCode(Tea,2));Game.DineAction(Toast,1,Game.DineCode(Toast,1));
  Check(!Game.DineCode(Tea,1)&&!Game.DineCode(Toast,2)&&Game.Cash==840,TEXT("No early pickup"));
  View(-3510,0,-14,25);
  Game.NoSave=false;Game.Save();Game.NoSave=true;
  Halic::Shop::Record R{};
  Check(Game.Read(Game.Generation%2,R)&&R.Tables.Seats[0].Time==2&&R.Tables.Seats[1].Time==5,TEXT("Save cooking orders"));
  break;
 }
 case 14:Photo(TEXT("Cooking.png"));break;
 case 15:Game.StepDining(5);break;
 case 16:{
  auto Tea=Game.DiningSpot(2),Toast=Game.DiningSpot(3);
  int Code=Game.DineCode(Tea,1);
  Game.DineAction(Tea,1,Code);Game.DineAction(Tea,2,Code);
  Check(Game.Tray(1)==0&&Game.Tray(2)<0&&!Game.DineCode(Toast,1),TEXT("One carrier per plate"));
  Game.DineAction(Toast,0,Game.DineCode(Toast,0));
  Game.DineAction(Game.DiningSpot(1),1,Game.DineCode(Game.DiningSpot(0),1));
  Check(Game.Cash==840&&Game.Tray(0)==1,TEXT("Wrong table"));
  View(-3620,137,-17,119);break;
 }
 case 17:Photo(TEXT("Tray.png"));break;
 case 18:{
  for(int I=0;I<2;I++){
   auto Table=Game.DiningSpot(I);int Code=Game.DineCode(Table,1-I);
   Game.DineAction(Table,1-I,Code);Game.DineAction(Table,1-I,Code);
  }
  Check(Game.Cash==860&&Game.Book.Revenue==35&&Game.Cafe.Net==20&&Game.Firm.Cost==15,TEXT("Tea and toast paid once"));
  break;
 }
 case 19:Photo(TEXT("Served.png"));break;
 case 20:{
  Game.StepDining(10);Game.StepDining(6);
  Check(Game.Dining.Seats[0].Step==Halic::Shop::PhaseD::Empty,TEXT("Diners left"));
  Game.Cafe.Flags=23;Game.SyncCafe();Game.StepDining(25);Game.StepDining(6);
  Check(!Game.Dining.Seats[0].Food&&!Game.Dining.Seats[1].Food,TEXT("Tea only menu"));
  for(int I=0;I<2;I++)Game.DineAction(Game.DiningSpot(I),I,Game.DineCode(Game.DiningSpot(I),I));
  auto Bar=Game.DiningSpot(2);
  Game.DineAction(Bar,0,Game.DineCode(Bar,0));Game.StepDining(3);
  Game.DineAction(Bar,0,Game.DineCode(Bar,0));
  Check(Game.Tray(0)==0&&Game.MachineJob(0)==1&&Game.DineCode(Bar,1),TEXT("Second table queued"));
  break;
 }
 default:FFileHelper::SaveStringToFile(Log,*(FPaths::ProjectSavedDir()/TEXT("CafeQA.txt")));FPlatformMisc::RequestExit(false);
 }
}
