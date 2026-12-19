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
 using PhaseD=Halic::Shop::PhaseD;
 using Dirt=Halic::Shop::SurfaceState;
 const FVector2D Counter=FVector2D(Game.CafeBase())+FVector2D(355,55);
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
  {
   auto PriorSave=R;PriorSave.Version=14;PriorSave.Tables.Seats[1].Move(PhaseD::Ordered);
   int End14=STRUCT_OFFSET(Halic::Shop::Record,Tables)+16;
   TArray<uint8> Legacy;Legacy.Append(reinterpret_cast<uint8*>(&PriorSave),End14);
   uint32 OldCRC=FCrc::MemCrc32(&PriorSave,End14);Legacy.Append(reinterpret_cast<uint8*>(&OldCRC),4);Legacy.AddZeroed(4);
   Check(FFileHelper::SaveArrayToFile(Legacy,*Game.Slot(5))&&Game.Read(5,PriorSave)&&PriorSave.Version==15&&PriorSave.Tables.Seats[1].Step==PhaseD::Ordered&&PriorSave.Tables.Seats[2].Step==PhaseD::Empty,TEXT("v14 migration"));
  }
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
  auto Table=Game.DiningSpot(0),Tea=Game.DiningSpot(6),Toast=Game.DiningSpot(7);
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
  auto Tea=Game.DiningSpot(6),Toast=Game.DiningSpot(7);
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
  Check(Game.Cash==840&&!Game.Book.Revenue&&Game.UnpaidCafe(),TEXT("No charge at service"));
  Halic::Shop::Record Old{};Game.Snapshot(Old,PC);Old.Version=12;Old.Checksum=Game.Digest(Old);
  TArray<uint8> Previous;const int OldEnd=STRUCT_OFFSET(Halic::Shop::Record,Tables)+16;
  Previous.Append(reinterpret_cast<uint8*>(&Old),OldEnd);
  uint32 Sum=FCrc::MemCrc32(&Old,OldEnd);Previous.Append(reinterpret_cast<uint8*>(&Sum),4);Previous.AddZeroed(4);
  Check(FFileHelper::SaveArrayToFile(Previous,*Game.Slot(4))&&Game.Read(4,Old)&&Old.Tables.Seats[0].Step==PhaseD::Leave,TEXT("v12 paid meal migration"));
  break;
 }
 case 19:Photo(TEXT("Served.png"));break;
 case 20:{
  Game.Elapsed=Game.Duration;
  Game.StepDining(10);Game.StepDining(6);
  View(-3495,55,-19,-25);
  Check(Game.CafeBuyer()==0&&Game.CurrentBill().Step==PhaseD::CashDue&&Game.Dining.Seats[1].Step==PhaseD::Eating,TEXT("Cash customer first"));
  Game.DeskAction(Game.DiningSpot(0),0,Game.DeskToken(),0);
  Check(!Game.CurrentBill().Desk(),TEXT("No remote payment"));
  break;
 }
 case 21:Photo(TEXT("CashDesk.png"));break;
 case 22:{
  int Token=Game.DeskToken();
  Game.DeskAction(Counter,0,Token,0);Game.DeskAction(Counter,1,Token,0);Game.SyncDesk(PC);
  Check(Game.DeskOpen&&Game.CurrentBill().Carrier==1,TEXT("Cash desk exclusive"));
  Game.DeskButton(0);Game.DeskButton(6);
  Check(!Game.DeskError.IsEmpty()&&Game.Cash==840,TEXT("Reject wrong change"));
  Game.DeskButton(5);Game.DeskButton(1);break;
 }
 case 23:Photo(TEXT("Change.png"));break;
 case 24:{
  Game.DeskAction(Counter,0,Game.DeskToken(),Game.DeskButton(6));Game.SyncDesk(PC);
  Check(Game.Cash==840&&Game.CurrentBill().Step==PhaseD::Change,TEXT("Await handover"));
  Game.NoSave=false;Game.Save();Game.NoSave=true;
  Halic::Shop::Record R{};Check(Game.Read(Game.Generation%2,R)&&R.Tables.Seats[0].Step==PhaseD::Change,TEXT("Pending change saved"));
  int Token=Game.DeskToken();
  Game.DeskAction(Counter,0,Token,-2);Game.DeskAction(Counter,0,Token,-2);
  Check(Game.Cash==847&&Game.Book.Revenue==10,TEXT("Cash paid once"));
  Game.StepDining(5);Game.StepDining(5);
  Check(Game.CurrentBill().Step==PhaseD::CardDue,TEXT("Second diner card"));
  break;
 }
 case 25:Photo(TEXT("CardDesk.png"));break;
 case 26:{
  FHalicRoom::Input In{};In.Command=17;In.Me={float(Counter.X),float(Counter.Y),276,0};In.Value=Game.DeskToken();In.Buyer=0;
  Room.Action(Game,In,PC,2);In.Value=Game.DeskToken();In.Buyer=10;Room.Action(Game,In,PC,2);
  In.Buyer=25;Room.Action(Game,In,PC,1);
  Check(Game.CurrentBill().Carrier==3&&Game.Cash==847,TEXT("Reject other cashier and wrong amount"));
  In.Buyer=-1;Room.Action(Game,In,PC,2);
  Game.DeskAction(Counter,0,Game.DeskToken(),0);Game.SyncDesk(PC);
  Game.DeskButton(2);Game.DeskButton(5);
  Check(Game.DeskOpen&&Game.DeskSum==25,TEXT("POS entry"));
  break;
 }
 case 27:Photo(TEXT("ShopPOS.png"));break;
 case 28:{
  Game.DeskAction(Counter,0,Game.DeskToken(),Game.DeskButton(11));Game.SyncDesk(PC);
  Check(Game.Cash==847&&Game.CurrentBill().Step==PhaseD::Tapping,TEXT("Await tap"));break;
 }
 case 29:Photo(TEXT("Tap.png"));break;
 case 30:{
  Game.StepDining(3);Game.StepDining(5);
  Check(Game.Cash==860&&Game.Book.Revenue==35&&Game.Cafe.Net==20&&Game.Firm.Cost==15&&!Game.UnpaidCafe(),TEXT("Tea and toast paid once"));
  Check(Game.Dining.Seats[0].Step==Halic::Shop::PhaseD::Empty,TEXT("Diners left"));
  Game.Elapsed=10;Game.StepDining(40);
  Check(Game.Surfaces[0].State==Dirt::Glass&&Game.Surfaces[1].State==Dirt::Plate&&Game.Dining.Seats[0].Step==PhaseD::Empty&&Game.Dining.Seats[1].Step==PhaseD::Empty,TEXT("Used dishes block both tables"));
  View(-3620,137,-27,104);break;
 }
 case 31:Photo(TEXT("Dirty.png"));break;
 case 32:{
  auto P=Game.DiningSpot(1);
  Game.RequestWipe(0,P);Game.UpdateSurfaces(2);
  Check(Game.Surfaces[1].State==Dirt::Plate,TEXT("Cannot wipe over dishes"));
  FHalicRoom::Input Clear{};Clear.Command=16;Clear.Value=Game.DineCode(P,2);
  Clear.Me={float(P.X),float(P.Y),276,0};
  Game.DineAction(Game.DiningSpot(0),1,Clear.Value);
  Check(Game.Surfaces[1].State==Dirt::Plate,TEXT("No remote clearing"));
  Room.Action(Game,Clear,PC,2);Room.Action(Game,Clear,PC,3);
  Game.StepDining(30);
  Check(Game.Surfaces[1].State==Dirt::Crumbs&&Game.Dining.Seats[1].Step==PhaseD::Empty,TEXT("Clearing alone does not release table"));
  Game.NoSave=false;Game.Save();Game.NoSave=true;
  Halic::Shop::Record Saved{};
  bool Loaded=Game.Read(Game.Generation%2,Saved);
  Game.LoadSurfaces(Saved.Padding);
  Check(Loaded&&Game.Surfaces[1].State==Dirt::Crumbs&&Game.Surfaces[0].State==Dirt::Glass,TEXT("Save table states"));
  Game.RequestWipe(1,P);Game.RequestWipe(2,P);Game.UpdateSurfaces(.8);
  Check(Game.Surfaces[1].Cleaner==2&&Game.Surfaces[1].Progress<.5,TEXT("One wiper"));
  Game.UpdateSurfaces(.1);
  Check(Game.Surfaces[1].Progress==0&&Game.Surfaces[1].State==Dirt::Crumbs,TEXT("Release interrupts wiping"));
  break;
 }
 case 33:Photo(TEXT("Crumbs.png"));break;
 case 34:{
  Game.RequestWipe(1,Game.DiningSpot(1));Game.UpdateSurfaces(1.7);Game.StepDining(.1);
  Check(Game.Dining.Seats[1].Step==PhaseD::Enter&&Game.Dining.Seats[0].Step==PhaseD::Empty,TEXT("Only clean table admits diner"));
  View(-3620,-137,-27,-104);break;
 }
 case 35:Photo(TEXT("Glass.png"));break;
 case 36:{
  auto P=Game.DiningSpot(0);Game.DineAction(P,0,Game.DineCode(P,0));
  Game.RequestWipe(0,P);Game.UpdateSurfaces(1.7);
  Check(Game.Surfaces[0].State==Dirt::Clean,TEXT("Host glass and cloth"));
  Game.Dining={};Game.Cafe.Flags=23;Game.SyncCafe();Game.StepDining(25);Game.StepDining(6);
  Check(!Game.Dining.Seats[0].Food&&!Game.Dining.Seats[1].Food,TEXT("Tea only menu"));
  for(int I=0;I<2;I++)Game.DineAction(Game.DiningSpot(I),I,Game.DineCode(Game.DiningSpot(I),I));
  auto Bar=Game.DiningSpot(6);
  Game.DineAction(Bar,0,Game.DineCode(Bar,0));Game.StepDining(3);
  Game.DineAction(Bar,0,Game.DineCode(Bar,0));
  Check(Game.Tray(0)==0&&Game.MachineJob(0)==1&&Game.DineCode(Bar,1),TEXT("Second table queued"));
  break;
 }
 case 37:{
  View(-3760,0,0,0);Game.Dining={};Game.LoadSurfaces(0);
  Game.Page=App::CafeMenu;Game.PhoneOpen=true;Game.Cash=2000;
  Game.CafeClick(98);Check(Game.Cash==2000,TEXT("Tier order"));
  Game.ScreenOrigin={0,0};Game.ScreenSize={486,620};Game.ClickPhone({116,496});
  Check(Game.TableCount()==4&&Game.Cash==1250,TEXT("Terrace four"));
  Game.ClickPhone({364,496});Game.CafeClick(98);Game.PhoneOpen=false;
  Check(Game.TableCount()==6&&Game.Cash==0,TEXT("Terrace six"));
  Game.Elapsed=100;Game.StepDining(1);Game.StepDining(6);
  auto T=Game.DiningSpot(5);auto Tea=Game.DiningSpot(6);
  Game.DineAction(T,1,Game.DineCode(T,1));
  Game.DineAction(Tea,1,Game.DineCode(Tea,1));Game.StepDining(3);
  Game.DineAction(Tea,1,Game.DineCode(Tea,1));
  Check(Game.Tray(1)==5,TEXT("Terrace tray"));
  Game.DineAction(T,1,Game.DineCode(T,1));Game.StepDining(10);
  Check(Game.CafeBuyer()==5&&Game.Surfaces[5].State==Dirt::Glass,TEXT("Terrace checkout"));
  Game.NoSave=false;Game.Save();Game.NoSave=true;
  Halic::Shop::Record R{};
  Check(Game.Read(Game.Generation%2,R)&&R.Tables.Seats[5].AtRegister()&&R.Tables.OutdoorDirt==64&&R.Venue.Flags==215,TEXT("Terrace persistence"));
  Game.DineAction(T,2,Game.DineCode(T,2));Game.RequestWipe(2,T);Game.UpdateSurfaces(2);
  Check(Game.Surfaces[5].State==Dirt::Clean,TEXT("Terrace wipe"));
  Check(Game.WalkClear({-4440,Halic::Bakery},{-3920,Halic::Bakery}),TEXT("Terrace entrance clear"));
  Game.Until=0;View(-4580,0,-5,0);break;
 }
 case 38:Photo(TEXT("Terrace.png"));break;
 default:FFileHelper::SaveStringToFile(Log,*(FPaths::ProjectSavedDir()/TEXT("CafeQA.txt")));FPlatformMisc::RequestExit(false);
 }
}
