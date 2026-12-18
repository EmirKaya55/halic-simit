if(Game.Clock<1)return;
static int Stage=0;
static FVector2D Garage=Game.BikePos;
if(!Stage){
 PC->GetPawn()->SetActorLocation(FVector(Garage+FVector2D(-235,105),275));
 PC->SetControlRotation(FRotator(-20,-24,0));++Stage;return;
}
auto Photo=[](const TCHAR* File){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);};
if(Stage==1&&Game.Clock>1.5){Photo(TEXT("Scooter.png"));++Stage;return;}
if(Stage==2&&Game.Clock>2){
 PC->GetPawn()->SetActorLocation(FVector(Game.Depot+FVector2D(0,319),275));
 PC->SetControlRotation(FRotator(-1,-90,0));Game.Rider=0;++Stage;return;
}
if(Stage==3&&Game.Clock>2.75){Photo(TEXT("Bulk.png"));++Stage;return;}
if(Stage!=4||Game.Clock<3.4)return;
++Stage;Game.BikePos=Garage;
Game.Rider=-1;
int Errors=0;
int Step=0;auto CheckBulk=[&](bool Ok){if(!Ok)Errors|=1<<Step;++Step;};
auto& G=Game;
const auto Start=G.BikePos;
CheckBulk(G.Scooter&&G.CargoMesh&&!G.Depot.IsNearlyZero());
CheckBulk(G.FreightAction(1,Start,18,0,0)&&!G.FreightAction(0,Start,18,0,0));
CheckBulk(!G.FreightAction(1,G.Stand(),19,0,24)&&!G.FreightAction(1,G.Depot,19,0,36));
CheckBulk(G.FreightAction(1,G.Depot,19,0,24)&&G.Cash==108&&G.Book.Purchases==192&&G.Stock==0);
G.OrderBatch();CheckBulk(G.State==Halic::Job::Idle&&!G.FreightAction(1,G.Depot,19,0,24));
Halic::Shop::Record R{};G.Snapshot(R,PC);
CheckBulk(G.ValidRecord(R));
G.Prefix=FPaths::ProjectSavedDir()/TEXT("FreightQA");
G.Generation=uint64(FDateTime::UtcNow().GetTicks());G.NoSave=false;G.Save();G.NoSave=true;
Halic::Shop::Record Saved{};
CheckBulk(!G.WriteFailed&&G.Read(int(G.Generation%2),Saved)&&Saved.Money==108);
G.LoadCount=0;G.ReadBike(Saved,false);
CheckBulk(G.LoadCount==24&&G.Rider==-1&&G.FreightAction(0,G.Depot,18,0,0));
CheckBulk(!G.FreightAction(0,G.Depot,20,0,0)&&G.FreightAction(0,G.Stand(),20,0,0)&&G.Stocking&&G.PaidBatch==24);
G.Stocking=false;G.Stock=24;G.UseDiscount(0,3,true);G.Stock-=3;G.Sold=3;
CheckBulk(G.Expenses()==24+G.Firm.Bills());
G.Cash=900;G.Goods.Unlocked=62;
CheckBulk(G.FreightAction(0,G.Stand(),18,0,0)&&G.FreightAction(0,G.Depot,19,2,12)&&G.Cash==818);
CheckBulk(G.FreightAction(0,G.Stand(),20,0,0)&&G.Goods.Units[2]==12&&G.BulkError(2,6).Len()>0);
G.Snapshot(R,PC);CheckBulk(G.ValidRecord(R)&&G.WholesaleCost(1,6)==65);
FFileHelper::SaveStringToFile(FString::Printf(TEXT("Errors=%d Depot=%s Bike=%s"),Errors,*G.Depot.ToString(),*Garage.ToString()),*(FPaths::ProjectSavedDir()/TEXT("BulkQA.txt")));
FPlatformMisc::RequestExit(false);
