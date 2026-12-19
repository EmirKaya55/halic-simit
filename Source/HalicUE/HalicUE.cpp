#include "CoreMinimal.h"
THIRD_PARTY_INCLUDES_START
#include "steam/steam_api.h"
THIRD_PARTY_INCLUDES_END
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "HAL/PlatformApplicationMisc.h"
#include "GameFramework/GameUserSettings.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraComponent.h"
#include "Components/TextRenderComponent.h"
#include "Modules/ModuleManager.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Delivery.inl"
#include "Engine/StaticMesh.h"
#include "GameFramework/HUD.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "UnrealClient.h"
#include "Camera/CameraActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
#include "Morning.inl"
#include "Components/SkeletalMeshComponent.h"
#include "TipOrder.h"
#include "ServingStation.h"
#include "DistrictDetail.h"
#include "Portrait.h"
#include "StaticMeshResources.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"

namespace Halic
{
constexpr double Cart=-3592.02084, Bakery=-4841.477;
const FVector2D Drop(-5930,Cart+180);
const FVector2D SalesCounter(-5927,Cart);
// Ground-floor shopfronts on the mosque side of the coastal road.
const FVector2D Warehouse(-4257,-7800);
const FVector2D Council(-5797,-7950);
const FVector2D Route[]={Warehouse+FVector2D(-90,210),{-4347,-5690},{-5960,-4790},{-5960,-3400},Drop};
enum class Job {Idle,Outbound,Waiting,Returning};
struct CustomerRequest
{
 double PreviousDistance=0, VisibleUntil=0, TipUntil=0;
 int Quantity=1;
 bool Bought=false,Card=false;
};
struct Shop
{
 TWeakObjectPtr<UWorld> World;
 TMap<FName,AActor*> Actors;
 AActor *Runner[12]{}, *Rings[48]{}, *Hands[12]{}, *Buyers[12]{}, *Arm[12]{};
 UTextRenderComponent* Labels[4]{};
 FString Shown[4];
 bool Near[12]{};
 double Holding[12]{};
 CustomerRequest Requests[12]{};
 int Cash=300,Stock=0,Sold=0,Dest=1;
 double Clock=0,Until=0,Angle=0,Phase=0;
 FVector2D Pos=Route[0];
 Job State=Job::Idle;
 FString Notice;
 bool Ready=false;
 ServingStation Station;
 TipOrder Tip;
 int TipTotal=0;
 static constexpr int UnitCost=10;
 static constexpr int BaseBatch=24;
 static constexpr int StepBatch=12;
 static constexpr int CapacityAt(int Level){return BaseBatch+StepBatch*Level;}
 int Capacity()const{return CapacityAt(CartLevel);}
 int PaidBatch=BaseBatch;
 bool PendingBatch()const{return Stocking||(!Goods.Delivery&&(State==Job::Outbound||State==Job::Waiting));}
 int Quote()const{
  if(PendingBatch())return PaidBatch;
  // Retain the affordable smaller crates for previously upgraded saves.
  for(int L=CartLevel;L>0;--L)
   if(Cash>=CapacityAt(L)*UnitCost)return CapacityAt(L);
  return BaseBatch;
 }
 FString Offer()const{
  const int Count=Quote();
  return FString::Printf(TEXT("%d simit   /   %d TL"),Count,Count*UnitCost);
 }
 void ShowInventory(){
  for(int I=0;I<48;++I)Rings[I]->SetActorHiddenInGame(I>=Stock);
 }
#include "Goods.inl"
// Session only. The cart is shared, the active customer's hands and controls are private.
int ServiceOwner=-1,LocalSlot=0;
bool MyService()const{return ServiceOwner<0||ServiceOwner==LocalSlot;}
#include "Street.inl"
#include "Queue.inl"
#include "Phone.inl"
#include "Day.inl"
#include "Stocking.inl"
#include "CartMove.inl"
#include "Outlets.inl"
#include "Municipality.inl"
#include "Cafe.inl"
#include "TableCare.inl"
#include "Dining.inl"
#include "CafeDesk.inl"
#include "Cash.inl"
#include "Pos.inl"
#include "Service.inl"
#include "AnimalCare.inl"
#include "Wholesale.inl"
 static FVector2D XY(AActor* A){return FVector2D(A->GetActorLocation());}
 void Start(UWorld* W,APlayerController* PC){
  World=W;
  for(TActorIterator<AActor> It(W);It;++It)
    for(FName T:It->Tags) Actors.Add(T,*It);
  auto Find=[this](const TCHAR* Prefix,int i,const TCHAR* Tail=TEXT("")){
   return Actors.FindRef(FName(*FString::Printf(TEXT("%s%d%s"),Prefix,i,Tail)));
  };
  for(int i=0;i<24;i++){
   Rings[i]=Find(TEXT("Vitrin_"),i);
   if(!Rings[i])return;
   Rings[i]->SetActorHiddenInGame(true);
  }
  for(int i=0;i<12;i++){
   Runner[i]=Find(TEXT("Teslim_"),i);
   Buyers[i]=Find(TEXT("Yaya_"),i,TEXT("_0"));
   Arm[i]=Find(TEXT("Yaya_"),i,TEXT("_10"));
   Hands[i]=Find(TEXT("Lokma_"),i);
   if(!Runner[i]||!Buyers[i]||!Arm[i]||!Hands[i])return;
   Hands[i]->SetActorHiddenInGame(true);
   Runner[i]->SetActorHiddenInGame(true);
  }
  const TCHAR* Names[]={TEXT("Bakiye"),TEXT("Ipucu"),TEXT("Haber"),TEXT("Hedef")};
  FColor Colors[]={FColor(255,223,129),FColor::White,FColor(118,255,175),FColor(255,218,86)};
  auto* Camera=PC->GetPawn()->FindComponentByClass<UCameraComponent>();
  float Heights[]={14,-10,-7};
  for(int i=0;i<4;i++){
   auto* A=Actors.FindRef(FName(Names[i]));
   if(!A)return;
   auto* L=A->FindComponentByClass<UTextRenderComponent>();
   if(!L)return;
   Labels[i]=L;
   L->SetTextRenderColor(Colors[i]);
   L->SetWorldSize(i==0?2.3f:1.8f);
   if(i<3&&Camera){
    A->AttachToComponent(Camera,FAttachmentTransformRules::KeepRelativeTransform);
    A->SetActorRelativeLocation(FVector(36,0,Heights[i]));
    A->SetActorRelativeRotation(FRotator(0,180,0));
   }
  }
  Station.Create(W,Rings[0],Cart);

  for(int I=BaseBatch;I<48;++I){
   Rings[I]=StockingProp(Rings[0]);
   if(!Rings[I])return;
   Rings[I]->SetActorTransform(Rings[0]->GetActorTransform());
  }
  BuildPhone(Camera);
  const bool GroundTest=FParse::Param(FCommandLine::Get(),TEXT("HalicGroundTest"));
  if(GroundTest)SampleGround(PC,false);
  InitCart(W);
  if(GroundTest)SampleGround(PC,true);
  BuildPos();BuildRegister();BuildGoods();BuildHall();SyncCafe();BuildDepot();
  Ready=true;
 }
 void SampleGround(APlayerController* PC,bool After){
  FCollisionQueryParams Q(SCENE_QUERY_STAT(HalicGround),false,PC->GetPawn());
  int Hits=0,Flat=0,Uneven=0,Edges=0,Walls=0;
  double Last=-1;
  for(int X=-7600;X<=-3000;X+=50){
   Last=-1;
   for(int Y=-6000;Y<=2400;Y+=50){
    FHitResult Hit;
    if(!World->LineTraceSingleByChannel(Hit,FVector(X,Y,270),FVector(X,Y,140),ECC_Pawn,Q)){Last=-1;continue;}
    ++Hits;
    const double Z=Hit.ImpactPoint.Z;
    if(!PavingHeight(Z)){Last=-1;continue;}
    if(FMath::Abs(Z-WalkZ)<.25)++Flat;else ++Uneven;
    if(Last>0&&FMath::Abs(Z-Last)>3)++Edges;
    Last=Z;
   }
   FHitResult Wall;
   if(World->LineTraceSingleByChannel(Wall,{double(X),-6000,285},{double(X),2400,285},ECC_Pawn,Q))++Walls;
  }
  FString Report=FString::Printf(TEXT("Hits=%d Flat=%d Other=%d Steps=%d Walls=%d"),Hits,Flat,Uneven,Edges,Walls);
  FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/(After?TEXT("GroundQA.txt"):TEXT("BeforeQA.txt"))));
 }
 void Label(int i,const FString& S){
  if(Shown[i]==S)return;
  Shown[i]=S; if(i<3)return;
  Labels[i]->SetText(FText::FromString(S));
  Labels[i]->GetOwner()->SetActorHiddenInGame(S.IsEmpty());
 }
 void Say(const FString& S){Notice=S;Until=Clock+2.7;}
 void Pose(){
  double co=FMath::Cos(Angle),si=FMath::Sin(Angle);
  int f=State==Job::Waiting?48:int(Phase*12/UE_DOUBLE_PI)%24+(State==Job::Returning?24:0);
  for(int i=0;i<12;i++){
   if(i==11&&State==Job::Returning)continue;
   const double* K=PoseData[i][i==11&&f==48?24:f];
   double x=K[0]+5800,y=K[1]-Cart;
   Runner[i]->SetActorLocationAndRotation(FVector(Pos.X+co*x-si*y,Pos.Y+si*x+co*y,K[2]+FMath::Clamp((-Pos.Y-7490.)*.32,0.,32.)),FRotator(K[4],K[5]+FMath::RadiansToDegrees(Angle),K[3]));
   Runner[i]->SetActorScale3D(FVector(K[6],K[7],K[8]));
  }
 }
 void Advance(double Dt){
  if(State!=Job::Outbound&&State!=Job::Returning)return;
  if(DelayLeft>0){DelayLeft=FMath::Max(0.,DelayLeft-Dt);return;}
  double Remain=Dt*240;
  while(Remain>0){
   FVector2D V=Route[Dest]+(Dest==4?CartOffset:FVector2D::ZeroVector)-Pos;
   double D=V.Size(),Step=FMath::Min(D,Remain);
   Angle=FMath::Atan2(-V.Y,-V.X);
   Pos+=V.GetSafeNormal()*Step;
   Remain-=Step;
   Phase+=Step*.05;
   if(Step<D)break;
   if(Dest==0){
    State=Job::Idle;
    for(auto* A:Runner) A->SetActorHiddenInGame(true);
    return;
   }
   if(Dest==4){
    State=Job::Waiting;Angle=UE_DOUBLE_PI/2;
    Say(TEXT("Kurye arabada bekliyor"));break;
   }
   Dest+=State==Job::Returning?-1:1;
  }
  Pose();
 }
 void Interact(bool Counter,bool Close){
  if(State==Job::Waiting&&Close){
   if(Goods.Delivery){
    const int Id=Goods.Delivery;Goods.Delivery=0;
    if(Id>=2){BoxDrink=Id;BoxLeft=PackSize;Say(TEXT("Alt dolap · E aç / kapat · F tek tek diz"));}
    else {Goods.Units[Id]+=PackSize;
    Say(FString::Printf(TEXT("%d %s rafa yerleşti"),PackSize,Item(Id).Name));}
   }else {BeginStocking();Say(TEXT("Koliyi aldın · Vitrine yaklaş"));}
   Runner[11]->SetActorHiddenInGame(true);
   State=Job::Returning;Dest=3;
   Save();
  }else if(Counter)OrderBatch();
 }
 void OrderBatch(){
   if(LoadCount)return Say(TEXT("Önce scooter yükünü indir"));
   if(State!=Job::Idle)return Say(TEXT("Kurye görevde"));
   if(Stocking||Stock)return Say(TEXT("Önce vitrindeki simitleri sat"));
   const int Count=Quote();
   if(Cash<Count*UnitCost)return Say(TEXT("Yetersiz bakiye"));
   PaidBatch=Count;
   Cash-=PaidBatch*UnitCost;Book.Purchases+=PaidBatch*UnitCost;
   Dispatch();
   Say(FString::Printf(TEXT("%d simit sipariş edildi   -%d TL"),PaidBatch,PaidBatch*UnitCost));
 }
 void Dispatch(){
   DelayLeft=(!NoSave&&!Test&&FMath::RandHelper(4)==0)?FMath::RandRange(10,20):0;
   State=Job::Outbound;Dest=1;Pos=Route[0];Phase=0;Angle=-UE_DOUBLE_PI/2;
   Pose();
   for(auto* A:Runner)A->SetActorHiddenInGame(false);
 }
 void Tick(APlayerController* PC,double Dt);
};
}
void Halic::Shop::Tick(APlayerController* PC,double Dt){
 Clock+=Dt;
 if(PC->WasInputKeyJustPressed(EKeys::L)&&!PhoneOpen&&!TillOpen)Present(XY(PC->GetPawn()));
 ShowNews();
 if(int Cmd=BikeKey(PC)){
  if(!FreightAction(0,XY(PC->GetPawn()),Cmd,ChoiceId,Lot))
   Say(Cmd==18?TEXT("Boş scooter’a yaklaş"):Cmd==20?TEXT("Tezgâha yaklaş"):TEXT("Alım koşullarını kontrol et"));
 }
 Ride(PC,Dt);PoseBike();
 if(!Paying()&&!OnBike())MoveCart(PC,Dt);
 FVector2D P=XY(PC->GetPawn());
 if(HoldingCloth(PC))RequestWipe(0,P);
 UpdateSurfaces(Dt);
 StepDining(Dt);
 SyncDesk(PC);
 const bool DeskUse=DeskOpen||(!PhoneOpen&&!TillOpen&&!Pushing&&DeskFocus(P,0)&&PC->WasInputKeyJustPressed(EKeys::E));
 int DeskKey=DeskInput(PC);
 if(DeskKey!=NoDeskInput){DeskAction(P,0,DeskToken(),DeskKey);SyncDesk(PC);}
 const int Code=DeskUse?0:DineCode(P,0);
 const bool Counter=AtBakery(P);
 const bool Close=NearCourier(P);
 bool Used=DeskUse;
 const bool FacingDisplay=Stocking&&AtDisplay(PC);
 const bool VerifyService=NoSave&&FParse::Param(FCommandLine::Get(),TEXT("HalicKontrol"));
 const bool Simulate=VerifyService||Test==2;
 const bool QueueQA=NoSave&&FParse::Param(FCommandLine::Get(),TEXT("HalicQueueTest"));
 if(!PhoneOpen&&!TillOpen&&!Pushing&&Code&&PC->WasInputKeyJustPressed(EKeys::E)){
  DineAction(P,0,Code);Used=true;
 }
 if(DeskUse){}
 else if(Paying())PaymentInput(PC,!Used&&PC->WasInputKeyJustPressed(EKeys::E),PC->WasInputKeyJustPressed(EKeys::R));
 else if(PC->WasInputKeyJustPressed(EKeys::P)&&!Pushing&&!Tip.Active())SetPhone(!PhoneOpen);
 else if(PhoneOpen){
  PositionPhone(PC);
  float X,Y;
  if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)&&PC->GetMousePosition(X,Y))ClickPhone({X,Y});
 }else if(!Used&&!Pushing&&AtCafe(P)&&(PC->WasInputKeyJustPressed(EKeys::M)||((!CafeActive()||!OnDuty||!InCafeRoom(P))&&PC->WasInputKeyJustPressed(EKeys::E)))){
  SetPhone(true);Page=App::CafeMenu;Until=0;
  if(PhoneRoot.IsValid())PhoneRoot->SetVisibility(false,true);
  Used=true;
 }else if(!Pushing&&AtHall(P)&&PC->WasInputKeyJustPressed(EKeys::E)){
  IssuePermit(P);Used=true;
 }else if(!Pushing&&(Counter||Close)&&PC->WasInputKeyJustPressed(EKeys::E)){
  Interact(Counter,Close);Used=true;
 }
 Advance(Dt);
 if(Stocking)UpdateStocking(PC,Simulate||(FacingDisplay&&!PhoneOpen&&PC->IsInputKeyDown(EKeys::E)),Dt);
 PositionTill(Dt);SlideGlass(Dt);SlideCooler(Dt);QueueStep(Dt);
 Serve(PC,QueueQA||(!Pushing&&NearDisplay(P)),Simulate,Used);
 ShowMoney(PC,Dt);DisplayGoods();PoseDrink(PC);DrawDining(PC);
 const int Minutes=420+int(Elapsed*3);
 Label(0,FString::Printf(TEXT("%d. gün    %02d:%02d     |     %d TL    /    %d/%d simit    /    %d simit satıldı"),Day,Minutes/60,Minutes%60,Cash,Stock-(Paying()?Requested():0),Capacity(),Sold)+Season());
 Label(2,Clock<Until?Notice:Bulletin(false));
 const bool CartGoal=(State==Job::Outbound||State==Job::Waiting)&&
   (!(Goods.Delivery&&Stock)||(State==Job::Waiting&&Close));
 const bool ShopGoal=!OnBike()&&!LoadCount&&State==Job::Idle&&!Stocking&&!Stock&&!LookingGlass&&!ByTools&&!Counter&&
   !(FMath::Abs(P.Y-Bakery)<490&&P.X>-3860&&P.X<-3200);
 FVector2D Target=ShopGoal?FVector2D(-3890,Bakery+358):Drop+CartOffset,Diff=P-Target;
 double M=Diff.Size()/100;
 if((ShopGoal||CartGoal)&&M>3){
  Labels[3]->SetWorldSize(float(FMath::Clamp(M*1.8,10.,52.)));
  Labels[3]->GetOwner()->SetActorLocationAndRotation(FVector(Target.X,Target.Y,490),FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Diff.Y,Diff.X)),0));
  Label(3,FString::Printf(TEXT("%s   %.0f m"),ShopGoal?TEXT("SIPARIS / P"):TEXT("SİMİT ARABASI"),M));
 }else Label(3,FString());
}
namespace HalicUI
{
const FLinearColor Ink(.010f,.027f,.035f);
const FLinearColor Border(.048f,.107f,.116f);
const FLinearColor Cream(1.f,.95f,.84f);
const FLinearColor Gold(1.f,.70f,.31f);
const FLinearColor Mint(.47f,.94f,.73f);
const FLinearColor Muted(.68f,.79f,.81f);

struct FTextItem : FCanvasTextItem
{
 FTextItem(const FString& Text,float Size,bool Bold,const FLinearColor& Color)
  :FCanvasTextItem(FVector2D::ZeroVector,FText::FromString(Text),GEngine->GetLargeFont(),Color)
 {
  // UE 5.8 reads the UFont cache type even when Slate supplies the typeface.
  SlateFontInfo=FCoreStyle::GetDefaultFontStyle(Bold?FName(TEXT("Bold")):FName(TEXT("Regular")),Size,FFontOutlineSettings());
 }

 FVector2D Fit(UCanvas* Canvas,float MaxWidth)
 {
  const float DPI=Canvas->GetDPIScale();
  const FVector2D Size=GetTextSize(DPI)/DPI;
  if(Size.X<=MaxWidth)return Size;
  SlateFontInfo.GetValue().Size*=MaxWidth/Size.X;
  return GetTextSize(DPI)/DPI;
 }
};
}

#include "Coop.inl"
#include "ShopLife.inl"
class FHalicModule final : public FDefaultGameModuleImpl {
 Halic::Shop Game;
 FHalicRoom Room;
 FShopLife Life;
 bool LifeTest=false;
 FDelegateHandle Handle,Overlay,TearDown;
#include "DayUI.inl"
#include "CustomerUI.inl"
#include "InteractionHints.inl"
#include "FreightUI.inl"
#include "CashUI.inl"
#include "CatalogUI.inl"
#include "BusinessUI.inl"
#include "PosUI.inl"
#include "Pause.inl"
 void Finish(UWorld* W){if(Game.World.Get()==W){Life.Stop();Game.Save();Room.Close();}}
 void Draw(AHUD* HUD,UCanvas* Canvas){
  if(!Game.Ready||!HUD||Game.World.Get()!=HUD->GetWorld())return;
  // OnHUDPostRender supplies DebugCanvas, which is omitted from shipping captures.
  static const FObjectProperty* MainCanvas=FindFProperty<FObjectProperty>(AHUD::StaticClass(),TEXT("Canvas"));
  if(MainCanvas)Canvas=Cast<UCanvas>(MainCanvas->GetObjectPropertyValue_InContainer(HUD));
  if(!Canvas)return;
  const float W=Canvas->SizeX,H=Canvas->SizeY;
  if(W<=0.f||H<=0.f||!GEngine||!GEngine->GetLargeFont())return;
  if(Page!=Panel::Hidden){DrawMenu(HUD,Canvas,W,H);return;} if(Game.Closed){Summary(HUD,Canvas,W,H);return;}
  if(auto* Font=GEngine->GetLargeFont()){
   if(Game.PhoneOpen){if(Game.Page==Halic::Shop::App::Home)Game.DrawPhone(HUD,Font,W,H);else if(Game.Page>=Halic::Shop::App::Bank)DrawBusiness(HUD,Canvas,W,H);else DrawCatalog(HUD,Canvas,W,H);return;}
   if(Game.DeskOpen&&Game.CafeBuyer()>=0){if(Game.CurrentBill().Card())DrawPos(HUD,Canvas,W,H);else DrawTill(HUD,Canvas,W,H);return;}
   if(Game.TillOpen){if(Game.CardOrder())DrawPos(HUD,Canvas,W,H);else DrawTill(HUD,Canvas,W,H);return;}
   Room.Draw(HUD,Canvas,W,H);DrawInteractionHints(HUD,Canvas,W,H);DrawFreight(HUD,Canvas,W,H);
   if(Game.InCafeRoom(Game.XY(HUD->GetOwningPlayerController()->GetPawn()))){}
   else if(!Game.MyService()){
    HalicUI::FTextItem Busy(FString::Printf(TEXT("Oyuncu %d %s"),Game.ServiceOwner+1,Game.Paying()?TEXT("ödemeyi alıyor"):TEXT("serviste")),16*FMath::Min(W/1024.f,H/720.f),true,HalicUI::Gold);
    const auto Size=Busy.Fit(Canvas,W*.45f);Canvas->DrawItem(Busy,(W-Size.X)*.5,H*.15);
   }else if(Game.Paying())DrawPayment(HUD,Canvas,W,H);else DrawCustomerRequests(HUD,Canvas,W,H);
  }
  const float S=FMath::Min(W/620.f,H/640.f);
  const float PadX=16.f*S,PadY=8.f*S;
  for(int i : {0,2}){
   if(Game.Shown[i].IsEmpty())continue;
   const FLinearColor Accent=i==0?HalicUI::Gold:HalicUI::Mint;
   HalicUI::FTextItem Text(Game.Shown[i],(i==0?18.f:16.f)*S,i==0,Accent);
   const FVector2D Size=Text.Fit(Canvas,W*.90f-2.f*PadX);
   const float Width=Size.X+2.f*PadX,Height=Size.Y+2.f*PadY;
   const float X=FMath::RoundToFloat(i==0?24.f*S:(W-Width)*.5f);
   const float Y=FMath::RoundToFloat(i==0?22.f*S:H-24.f*S-Height);
   HUD->DrawRect(FLinearColor(0.f,0.f,0.f,.19f),X,Y+3.f*S,Width,Height);
   HUD->DrawRect(FLinearColor(HalicUI::Ink.R,HalicUI::Ink.G,HalicUI::Ink.B,.93f),X,Y,Width,Height);
   HUD->DrawRect(Accent,X,Y,3.f*S,Height);
   Canvas->DrawItem(Text,FMath::RoundToFloat(X+PadX),FMath::RoundToFloat(Y+PadY));
  }
 }
 void Update(UWorld* W,ELevelTick TickType,float Delta){
  if(!W||!W->IsGameWorld()||!W->HasBegunPlay())return;
  APlayerController* PC=W->GetFirstPlayerController();
  if(!PC||!PC->GetPawn())return;

  static const bool DistrictTest=FParse::Param(FCommandLine::Get(),TEXT("HalicDistrictTest"));
  static const bool LipTest=FParse::Param(FCommandLine::Get(),TEXT("HalicLipTest"));
  static const bool FerryTest=FParse::Param(FCommandLine::Get(),TEXT("HalicFerryTest"));
  static const bool SkyTest=FParse::Param(FCommandLine::Get(),TEXT("HalicSkyTest"));
  static const bool CoastTest=FParse::Param(FCommandLine::Get(),TEXT("HalicCoastTest"));
  static const bool HallTest=FParse::Param(FCommandLine::Get(),TEXT("HalicHallTest"));
  static const bool StreetTest=FParse::Param(FCommandLine::Get(),TEXT("HalicStreetTest"));
  static const bool FeedTest=FParse::Param(FCommandLine::Get(),TEXT("HalicFeedTest"));
  static const bool WildTest=FParse::Param(FCommandLine::Get(),TEXT("HalicWildTest"));
  static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("HalicIsikTest"));
  static const bool bVerify=FParse::Param(FCommandLine::Get(),TEXT("HalicKontrol"));
  if(Game.World.Get()!=W){
   Room.Backing=false;Page=Panel::Hidden;
   Game=Halic::Shop();Game.Start(W,PC);
   if(!Preview)Coast::Morning(W);
   MenuTest=FParse::Param(FCommandLine::Get(),TEXT("HalicMenuTest"));
   Game.CardTest=FParse::Param(FCommandLine::Get(),TEXT("HalicPosTest"));
   Game.TillTest=Game.CardTest||FParse::Param(FCommandLine::Get(),TEXT("HalicCashTest"));
   LifeTest=FParse::Param(FCommandLine::Get(),TEXT("HalicLifeTest"));
   if(Game.Ready)Game.Resume(PC,DistrictTest||LipTest||FerryTest||SkyTest||FParse::Param(FCommandLine::Get(),TEXT("HalicBulkTest"))||CoastTest||FParse::Param(FCommandLine::Get(),TEXT("HalicCafeTest"))||FParse::Param(FCommandLine::Get(),TEXT("HalicOutletShots"))||FParse::Param(FCommandLine::Get(),TEXT("HalicFirmTest"))||HallTest||StreetTest||FeedTest||WildTest||FParse::Param(FCommandLine::Get(),TEXT("HalicAppsTest"))||FParse::Param(FCommandLine::Get(),TEXT("HalicGroundTest"))||LifeTest||Room.Testing||FParse::Param(FCommandLine::Get(),TEXT("HalicRoomTest"))||FParse::Param(FCommandLine::Get(),TEXT("HalicGoodsTest"))||Game.TillTest||FParse::Param(FCommandLine::Get(),TEXT("HalicMultiTest"))||FParse::Param(FCommandLine::Get(),TEXT("HalicCrateTest"))||FParse::Param(FCommandLine::Get(),TEXT("HalicWidthTest"))||FParse::Param(FCommandLine::Get(),TEXT("HalicHandsTest"))||Preview||bVerify||FParse::Param(FCommandLine::Get(),TEXT("HalicQueueTest")),MenuTest);
   if(Game.Ready)Life.Init(Game,PC);
   PrevView=PC->GetControlRotation();Preferences(true);
   if(Game.Ready&&Game.AtTitle){
    Toggle(PC);Page=Panel::Title;Focus=Game.HasSave?0:1;
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicGroundTest"))&&Game.Clock>1){
   static bool Placed=false;
   if(!Placed){
    PC->GetPawn()->TeleportTo(FVector(-5950,Halic::Cart,Game.WalkZ+PC->GetPawn()->GetSimpleCollisionHalfHeight()+4),FRotator::ZeroRotator,false,true);
    Placed=true;
   }
   if(Game.Clock<1.6){Game.Run(PC,FMath::Min(.25f,Delta));return;}
   const auto StartPos=PC->GetPawn()->GetActorLocation();
   const bool Grip=Game.CanGripCart(PC),Clear=Game.CartPathClear(PC->GetPawn(),{0,7.75,0});
   PC->SetControlRotation(FRotator::ZeroRotator);
   const auto Start=Game.CartOffset;
   for(int I=0;I<40;I++)Game.DriveCart(PC,.05,I==0,{0,1});
   const double Travel=(Game.CartOffset-Start).Size();
   Game.ReleaseCart();
   const FString Report=FString::Printf(TEXT("Pushed=%.1f Grip=%d Clear=%d Start=%s End=%s RadiusZ=%.2f Center=%s %s"),Travel,Grip,Clear,*StartPos.ToString(),*PC->GetPawn()->GetActorLocation().ToString(),PC->GetPawn()->GetSimpleCollisionHalfHeight(),*Game.CartBounds.GetCenter().ToString(),*Game.PathDiagnostic);
   FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("PushQA.txt")));
   FPlatformMisc::RequestExit(false);return;
  }
  if(Preview)Coast::Preview(W,PC);
  if(MenuTest&&Game.Ready)MenuProbe(PC);
  if(Game.Ready){
   if(FParse::Param(FCommandLine::Get(),TEXT("HalicRoomTest"))&&!Room.Backing)Room.Probe(Game,PC);
   const bool Menu=MenuInput(PC);
   if(!Menu&&!Room.Joined&&!Room.Backing&&!Room.Picking&&!Room.Overlay&&(!Room.Active()||Room.Host)){
    if(int Mode=Game.AnimalKey(PC)){
     const int Target=Game.PetFocus(PC);
     FString Reason=Game.VisitError(Mode,Target);
     if(!Reason.IsEmpty())Game.Say(Reason);
     else if(!Game.Meet(Mode,Target,0,PC->GetPawn()->GetActorLocation(),PC->GetControlRotation().Yaw))Game.Say(TEXT("Açık bir yere yaklaş"));
    }
   }
   bool DoorNear=Game.InEntrance(PC->GetPawn()->GetActorLocation());
   for(int I=0;I<4;I++)if(I!=Room.Slot&&(Room.Mask&(1<<I)))DoorNear|=Game.InEntrance(Room.Players[I].Where.At());
   Game.SlideHall(DoorNear,Delta);
   if(Room.Pump(Game,PC,FMath::Min(.25f,Delta),Menu)||Menu){
    if(Menu){Life.CloseMouth();Life.CoastFX.Quiet();}
    if(Room.Joined&&!Menu&&!Room.Backing)Life.Update(Game,PC,FMath::Min(.25f,Delta),Effects);
    return;
   }
  }
  const int Balance=Game.Cash;
  if(Game.Ready){Game.Run(PC,FMath::Min(.25f,Delta));Life.Update(Game,PC,FMath::Min(.25f,Delta),Effects,LifeTest);
   if(FParse::Param(FCommandLine::Get(),TEXT("HalicBulkTest"))){
#include "WholesaleTest.inl"
    return;
   }
   if(DistrictTest){
#include "DistrictTest.inl"
    return;
   }
   if(LipTest){
#include "LipTest.inl"
    return;
   }
   if(FerryTest){
#include "FerryTest.inl"
    return;
   }
   if(SkyTest){
#include "SkylineTest.inl"
    return;
   }
   if(CoastTest){
#include "WaterfrontTest.inl"
    return;
   }
   if(FParse::Param(FCommandLine::Get(),TEXT("HalicCafeTest"))){
#include "CafeTest.inl"
    return;
   }
   if(HallTest&&FParse::Param(FCommandLine::Get(),TEXT("ShowStreet"))){
    static int Stage=0;
    if(!Stage){
     PC->GetPawn()->SetActorLocation(FVector(-5170,-6180,275));PC->SetControlRotation(FRotator(8,-92,0));Stage++;
    }
    if(Stage==1&&Game.Clock>1){
     FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Road.png")),false,false);Stage++;
    }
    if(Stage==2&&Game.Clock>1.6){
     PC->GetPawn()->SetActorLocation(FVector(-5230,-6100,275));PC->SetControlRotation(FRotator(-8,0,0));
     Room.Mask=3;Room.Players[1].Where={-4980,-6100,275,180};Room.Players[1].Tools=3;Room.Avatars(Game,.1);Stage++;
    }
    if(Stage==3&&Game.Clock>2.5){
     FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Tools.png")),false,false);Stage++;
    }
    if(Game.Clock>3.5)FPlatformMisc::RequestExit(false);
    return;
   }
   if(HallTest){
    static bool Placed=false;
    if(!Placed){
     PC->GetPawn()->TeleportTo(Game.Hall+FVector(0,275,96),FRotator::ZeroRotator,false,true);
     PC->SetControlRotation(FRotator(-12,-90,0));Placed=true;
    }
    if(Game.Clock>.7&&Game.Clock<2){
     APawn* Walker=PC->GetPawn();
     FVector Dest=Walker->GetActorLocation();
     Dest.Y=FMath::Max(Game.Hall.Y+80.,Dest.Y-10);
     Walker->SetActorLocation(Dest,true);
    }
    static bool Taken=false;
    if(Game.Clock>2&&!Taken){
     Taken=true;
     FFileHelper::SaveStringToFile(FString::Printf(TEXT("Inside=%d Slide=%.2f"),Game.AtHall(Game.XY(PC->GetPawn())),Game.DoorTravel),*(FPaths::ProjectSavedDir()/TEXT("HallQA.txt")));
     FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Hall.png")),false,false);
    }
    if(Game.Clock>3)FPlatformMisc::RequestExit(false);
   }
   if(StreetTest&&Game.Clock>.6){
    using Kind=Halic::Shop::Street;
    int OK=0;Game.OnDuty=true;
    const int MoneyBefore=Game.Cash;
    Game.StartNews(Kind::Inspector);Game.WriteTicket();
    if(Game.Ticket&&Game.Cash==MoneyBefore-50&&Game.Fines==50)OK|=128;
    Game.IssuePermit({-5800,Halic::Cart});
    FHalicRoom::Input Request{};Request.Me={float(Game.Hall.X),float(Game.Hall.Y+55),float(Game.Hall.Z+95),-90};Request.Command=15;
    Game.IssuePermit(FVector2D(Game.Hall)+FVector2D(0,235));
    if(!Game.Licensed)OK|=1024;
    int BalanceBefore=Game.Cash;Game.Cash=9;
    Room.Action(Game,Request,PC,1);
    if(!Game.Licensed&&Game.Cash==9)OK|=2048;
    Game.Cash=BalanceBefore;int CostBefore=Game.Expenses();
    Room.Action(Game,Request,PC,1);Room.Action(Game,Request,PC,2);
    if(Game.Cash==BalanceBefore-10&&Game.Expenses()==CostBefore+10)OK|=4096;
    if(Game.Licensed&&Game.PermitDesk)OK|=256;
    Game.StartNews(Kind::Inspector);Game.ShowNews();
    if(Game.Inspector.IsValid()&&!Game.Inspector->IsHidden())OK|=1;
    Game.Present({-5800,Halic::Cart});if(Game.News==Kind::Approved)OK|=2;
    Game.StartNews(Kind::Inspector);Game.StreetTick(33);if(Game.News==Kind::Missed)OK|=4;
    Game.StartNews(Kind::Rival);Game.ShowNews();Game.CustomerGone(true);
    if(Game.RivalStand.IsValid()&&!Game.RivalStand->IsHidden()&&Game.NextBuyer>Game.Clock+30)OK|=8;
    Game.StartNews(Kind::Match);Game.CustomerGone(true);if(Game.NextBuyer<=Game.Clock+4)OK|=16;
    Game.Dispatch();Game.DelayLeft=13;const auto Before=Game.Pos;Game.Advance(2);
    if(Game.Pos==Before&&Game.DelayLeft==11)OK|=32;
    Game.StartNews(Kind::Star);Game.VIP=true;Game.CustomerGone(true);
    Halic::Shop::Record Rec{};Game.Snapshot(Rec,PC);Game.News=Kind::Quiet;Game.ReadNews(Rec.V6Checksum);
    if(Game.News==Kind::Posted&&Game.Rush()&&Game.DelayLeft==11&&Game.ValidRecord(Rec))OK|=64;
    Game.Licensed=false;Game.Fines=0;Game.LoadPermit(Rec.Padding);
    if(Game.Licensed&&Game.Fines==50)OK|=512;
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("Street=%d Hall=%s"),OK,*Game.Hall.ToString()),*(FPaths::ProjectSavedDir()/TEXT("StreetQA.txt")));
    FPlatformMisc::RequestExit(false);
   }
   if(FeedTest){
    static int Stage=0,Checks=0;
    static double Start=0;
    if(Stage<3&&Game.Clock>1&&!Game.Visiting()){
     if(!Stage){
      if(!Game.Meet(11,0,0,Game.PetAt[0],0))Checks|=1;
      Game.OnDuty=false;Game.Stock=6;Game.ShowInventory();
     }
     int Pet=Stage==1?3:0;
     FVector Place=Game.PetAt[Pet]+FVector(-125,0,0);Place.Z=275;
     FVector Look=Game.PetAt[Pet];
     if(Stage==2){Place=FVector(-5240,Halic::Cart,275);Look=Place+FVector(0,420,-95);}
     PC->GetPawn()->TeleportTo(Place,FRotator::ZeroRotator,false,true);
     PC->SetControlRotation((Look-Place-FVector(0,0,65)).Rotation());
     if(!Stage){if(Game.Meet(10,0,0,Place,0)&&Game.Stock==6)Checks|=2;}
     else{
      FHalicRoom::Input In;
      In.Command=10+Stage;In.Value=Pet;In.Me={float(Place.X),float(Place.Y),275,90};
      Room.Action(Game,In,PC,1);Room.Action(Game,In,PC,2);
      if(Game.Treat.Player==1&&Game.Stock==6-Stage)Checks|=2<<Stage;
     }
     Start=Game.Clock;Stage++;
    }
    static int Shot=0;
    if(Shot<Stage&&Game.Clock-Start>(Stage==3?3.1:1.3)){
     FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Feed%d.png"),Stage)),false,false);
     Shot=Stage;
    }
    if(Stage==3&&Game.Clock-Start>5){
     FFileHelper::SaveStringToFile(FString::Printf(TEXT("Checks=%d Stock=%d Sales=%d"),Checks,Game.Stock,Game.Sold),*(FPaths::ProjectSavedDir()/TEXT("FeedQA.txt")));
     FPlatformMisc::RequestExit(false);
    }
   }
   if(WildTest){
    static int Stage=0;
    static int Moved=0;
    static TArray<FVector> Initial;
    const auto& Animals=Life.Wildlife.Flock;
    if(Initial.IsEmpty())for(const auto& A:Animals)Initial.Add(A.Body->GetComponentLocation());
    if(Stage<4&&Game.Clock>1.+Stage*1.6&&Game.Clock<1.6+Stage*1.6){
     for(const auto& A:Animals)if(A.Kind==Stage){
      const auto Pos=A.Body->GetComponentLocation();
      FVector Place=Pos+A.Body->GetComponentQuat().RotateVector(FVector(102,-112,0))*A.Scale;
      Place.Z=275;
      if(Stage==3)Place=Pos+FVector(-240,170,-160);
      PC->GetPawn()->TeleportTo(Place,FRotator::ZeroRotator,false,true);
      PC->SetControlRotation((Pos-Place-FVector(0,0,65)).Rotation());
      break;
     }
    }
    if(Game.Clock>1.61+Stage*1.6){
     if(Stage<4){
      for(const auto& A:Animals)if(A.Kind==Stage){
       FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Animal%d.png"),Stage)),false,false);
       break;
      }
     }else if(Stage==4){
      int Count[4]{};
      for(int J=0;J<Animals.Num();J++){
       Count[Animals[J].Kind]++;
       if(FVector::Dist(Initial[J],Animals[J].Body->GetComponentLocation())>1)Moved++;
      }
      FFileHelper::SaveStringToFile(FString::Printf(TEXT("Cats=%d Dogs=%d Pigeons=%d Gulls=%d Moved=%d"),Count[0],Count[1],Count[2],Count[3],Moved),*(FPaths::ProjectSavedDir()/TEXT("WildQA.txt")));
      FPlatformMisc::RequestExit(false);
     }
     Stage++;
    }
   }
   if(Game.Test)TestDay(PC);
   if(LifeTest){
    static int Pass=0;
    auto Shot=[](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);};
    if(!Pass){
     PC->GetPawn()->TeleportTo(FVector(-5965,Halic::Cart,275),FRotator::ZeroRotator,false,true);
     PC->SetControlRotation(FRotator(0,0,0));Game.OpenGlass=false;Pass++;
     Life.Sound(Game,Life.Customer(5,0),true);
    }else if(Pass==1&&Game.Clock>1){Shot(TEXT("LifeGlass.png"));Pass++;}
    else if(Pass==2&&Game.Clock>2.5){PC->SetControlRotation(FRotator(-82,0,0));Pass++;}
    else if(Pass==3&&Game.Clock>3){Shot(TEXT("LifeFeet.png"));Pass++;}
    else if(Pass==4&&Game.Clock>3.5){PC->SetControlRotation(FRotator(0,0,0));Pass=40;}
    else if(Pass==40&&Game.Clock>4){
     PC->SetControlRotation(FRotator(0,0,0));Game.BeginStocking();Game.UpdateStocking(PC,true,.21);Life.Update(Game,PC,.01,Effects);Shot(TEXT("LifeRing.png"));Pass=5;
    }else if(Pass==5&&Game.Clock>5){
     Game.Stocking=false;Game.Stock=12;Game.Waiting=0;Game.Requests[0].Quantity=1;Game.Tender=100;
     Game.Pay=Halic::Shop::Payment::Counting;Game.SetTill(PC,true);Pass++;
    }else if(Pass==6&&Game.Clock>5.6){Game.TillButton(PC,3);Pass++;}
    else if(Pass==7&&Game.Clock>5.85){Shot(TEXT("LifeCash.png"));Pass++;}
    else if(Pass==8&&Game.Clock>7){
     int Loaded=0;for(int N:Life.Len)if(N)Loaded++;
     TSet<int> Voices;
     for(int I=0;I<12;I++)for(int J=0;J<12;J++)Voices.Add(Life.Customer(I,J));
     for(int I=0;I<2;I++)for(int J=0;J<6;J++)Voices.Add(Life.Diner(I,J));
     FString Result=FString::Printf(TEXT("Sounds=%d Dirt=%d Bill=%d Body=%d Ring=%d Voices=%d"),Loaded,Life.Dirt,Life.LastBill,Life.Vest!=nullptr,Game.Carried!=nullptr,Voices.Num());
     FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/TEXT("LifeQA.txt")));
     Pass++;FPlatformMisc::RequestExit(false);
    }
   }}

  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicOutletShots"))){
   static int Step=0;
   if(Game.Clock>1.+Step*1.3){
    if(!Step){
     Game.Cash=3000;
     for(int I=0;I<3;++I){Game.Expand(70);Game.Expand(71);Game.Expand(73+I);}
     Game.Expand(76);Game.SetPhone(true);Game.ScreenOrigin={0,0};Game.ScreenSize={486,620};
     Game.ClickPhone({350,450});Game.ClickPhone({230,492});
    }else if(Step%2){
     FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Outlet%d.png"),Step/2)),false,false);
    }else if(Step<=6){
     Game.SetPhone(false);
     if(auto* Stand=Game.Outlets[Step/2-1].Get()){
      const auto Center=Stand->FindComponentByClass<UBoxComponent>()->GetComponentLocation();
      PC->GetPawn()->TeleportTo(Center+FVector(-353,-290,0),FRotator::ZeroRotator,false,true);
      PC->SetControlRotation(FRotator(-1,39,0));
     }
    }else FPlatformMisc::RequestExit(false);
    ++Step;
   }
   return;
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicFirmTest"))){
   static bool Done=false;
   if(!Done){
    Done=true;
#include "EnterpriseTest.inl"
    FPlatformMisc::RequestExit(false);
   }
   return;
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicAppsTest"))){
   static int Step=0;static FString Report;
   auto Tap=[&](double X,double Y){Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(X,Y));};
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   if(Game.Clock>Step*.48)switch(Step++){
    case 0:Game.SetPhone(true);Game.Goods.Unlocked=62;Game.Book.Customers=5;Game.Feedback(5);break;
    case 1:Shot(TEXT("BusinessHome.png"));break;
    case 2:Tap(.24,.46);break;
    case 3:Tap(.2,.36);Shot(TEXT("BusinessBank.png"));break;
    case 4:Tap(.24,.95);break;
    case 5:Tap(.74,.6);break;
    case 6:Tap(.8,.54);Tap(.8,.54);break;
    case 7:Tap(.22,.95);break;
    case 8:Tap(.25,.73);break;
    case 9:Tap(.88,.23);Tap(.88,.33);Shot(TEXT("BusinessPrices.png"));break;
    case 10:{
     Game.Waiting=0;Game.Requests[0].Quantity=3;Game.ChooseExtra();Game.Goods.Extra=1;
     Game.Goods.Units[1]=1;Game.Stock=12;
     Game.Manage(50);const int Bill=Game.Due();
     Game.Requests[0].Card=true;Game.Pay=Halic::Shop::Payment::Returning;Game.Selected=Bill;Game.TapTime=2.4;
     Game.Sell(0);
     Game.Prefix=FPaths::ProjectSavedDir()/TEXT("AppsQA");Game.Generation=uint64(FDateTime::UtcNow().GetTicks());
     Game.NoSave=false;Game.Save();Game.NoSave=true;
     Halic::Shop::Record R{};
     bool Good=Game.Read(Game.Generation%2,R)&&R.Accounts.Bank==50&&R.Accounts.Revenue==85&&R.Accounts.Price[0]==15;
     Report=FString::Printf(TEXT("Bank=%d Reward=%d Bill=%d Profit=%d Saved=%d "),Game.Book.Bank,Game.Goods.Points,Bill,Game.DailyProfit(),Good);
     Game.BeginDay(PC);Tap(.22,.95);break;
    }
    case 11:Tap(.25,.46);break;
    case 12:Shot(TEXT("BusinessGraph.png"));break;
    case 13:
     Report+=FString::Printf(TEXT("History=%d Reset=%d"),Game.Book.Profits[0],Game.Book.Revenue==0&&Game.Book.Claimed==0);
     FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("AppsQA.txt")));
     FPlatformMisc::RequestExit(false);break;
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicGoodsTest"))){
   static int Stage=0;
   static FString Report;
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   auto TapPhone=[&](double X,double Y){Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(X,Y));};
   auto Check=[&](){
    Game.NoSave=false;Game.Save();Game.NoSave=true;
    Halic::Shop::Record R{};
    if(!Game.Read(Game.Generation%2,R))return false;
    return FMemory::Memcmp(&Game.Goods,&R.Items,sizeof(Game.Goods))==0&&int((R.Padding>>8)&7)==Game.BoxLeft&&int((R.Padding>>5)&7)==Game.BoxDrink&&bool(R.Reserved&(1u<<29))==Game.CoolerOpen;
   };
   if(!Stage){
    Game.Prefix=FPaths::ProjectSavedDir()/TEXT("PosQA");
    Halic::Shop::Record Old{};
    if(Game.Read(0,Old))Report+=TEXT("Legacy=1 ");
    else{
     Game.Prefix=FPaths::ProjectSavedDir()/TEXT("EnterpriseQA");
     Report+=FString::Printf(TEXT("Legacy=%d "),Game.Read(2,Old));
    }
    Game.Prefix=FPaths::ProjectSavedDir()/TEXT("GoodsQA");Game.Generation=uint64(FDateTime::UtcNow().GetTicks());
    Game.Stock=24;Game.ShowInventory();Game.Cash=2400;
    for(int I=0;I<12;I++)Game.Walkers[I].Phase=1.+I*2.;
    PC->GetPawn()->TeleportTo(FVector(-6010,Halic::Cart,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(12,0,0));
    Game.SetPhone(true);Stage++;
   }else if(Game.Clock>Stage*.64){
    switch(Stage++){
     case 1:TapPhone(.75,.32);Game.Earn(499);Game.Unlock(2);
      Report+=FString::Printf(TEXT("Locked=%d "),!Game.Has(2));Game.Earn(2001);break;
     case 2:TapPhone(.5,.335);TapPhone(.5,.82);break;
     case 3:Shot(TEXT("UrunAc.png"));break;
     case 4:
      for(int I=2;I<=5;I++){TapPhone(.5,.245+.09*I);TapPhone(.5,.82);}
      Report+=FString::Printf(TEXT("Mask=%d Points=%d "),Game.Goods.Unlocked,Game.Goods.Points);
      TapPhone(.25,.95);break;
     case 5:TapPhone(.25,.32);break;
     case 6:TapPhone(.5,.335);Game.Until=0;break;
     case 7:Shot(TEXT("UrunSiparis.png"));break;
     case 8:
      for(int I=1;I<=5;I++){
       TapPhone(.5,.245+.09*I);TapPhone(.5,.82);
       bool Ordered=Game.Goods.Delivery==I&&Check();
       Game.Advance(60);Game.Interact(false,true);Game.Advance(60);
       if(I>=2){
        const auto GoodsOrigin=Game.ScreenOrigin,GoodsSize=Game.ScreenSize;
        Game.SetPhone(false);
        if(!Game.CoolerOpen){
         if(Game.CoolerAction({-5980,Halic::Cart},I))Report+=TEXT("CLOSED FAIL ");
         Game.ToggleCooler();Game.SlideCooler(.5);
        }
        if(Game.Goods.Units[I]||Game.BoxLeft!=6||Game.CoolerAction({0,0},I))Report+=TEXT("CRATE FAIL ");
        for(int N=0;N<6;++N){
         if(!Game.CoolerAction({-5980,Halic::Cart},I)||!Check())Report+=TEXT("PLACE FAIL ");
        }
        if(Game.BoxLeft||Game.CoolerAction({-5980,Halic::Cart},I))Report+=TEXT("LIMIT FAIL ");
        Game.SetPhone(true);Game.Page=Halic::Shop::App::Order;Game.ScreenOrigin=GoodsOrigin;Game.ScreenSize=GoodsSize;
       }
       Report+=FString::Printf(TEXT("Item%d=%d/%d "),I,Ordered,Game.Goods.Units[I]);
      }
      Game.SetPhone(false);Game.Until=0;Game.OpenGlass=true;PC->SetControlRotation(FRotator(-28,0,0));break;
     case 9:Shot(TEXT("UrunRaf.png"));if(!Game.AimCooler(PC))Report+=TEXT("AIM FAIL ");break;
     case 10:
      Game.Handle(PC,Halic::Shop::Action::Use,true);break;
     case 11:
      Shot(TEXT("DolapKapali.png"));
      if(Game.CoolerOpen||Game.Shutter>0||!Check())Report+=TEXT("CLOSE FAIL ");
      break;
     case 12:
      Game.Handle(PC,Halic::Shop::Action::Use,true);break;
     case 13:
      Game.Earn(485);
      for(int I=1;I<=5;I++){
       Game.Waiting=I;Game.Goods.Extra=I;
       Game.Requests[I].Quantity=1;Game.Requests[I].TipUntil=Game.Clock+20;
       Game.Tip.Start(I,Game.Clock,Game.Clock);Game.Tip.Bagging=true;
       if(I>=2){
        Game.OfferPayment();
        if(Game.Paying()||Game.CoolerAction({-5980,Halic::Cart},I==5?2:5) )Report+=TEXT("DRINK FAIL ");
        Game.Handle(PC,Halic::Shop::Action::Pick,true);
        if(!Game.Filled())Report+=TEXT("PICK FAIL ");
       }
       Game.OfferPayment();
       if(Game.Tender<=Game.Due()||!Check())Report+=TEXT("BAD ");
       Game.Selected=Game.Tender-Game.Due();Game.Pay=Halic::Shop::Payment::Returning;
       if(I==5){
        Game.Requests[I].Card=true;Game.Tender=0;Game.Selected=Game.Due();Game.TapTime=2.4;
        if(!Check())Report+=TEXT("CARD FAIL ");
       }
       Game.Sell(I);
      }
      break;
     case 14:
      Report+=FString::Printf(TEXT("Cash=%d Sold=%d Left=%d Profit=%d Points=%d Progress=%d Save=%d"),Game.Cash,Game.Sold,Game.Goods.Units[5],Game.DailyProfit(),Game.Goods.Points,Game.Goods.Progress,Check());
      FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("GoodsQA.txt")));
      FPlatformMisc::RequestExit(false);break;
    }
   }
  }
  if(Game.Ready&&Game.CardTest){
   using Key=Halic::Shop::Action;
   static int Stage=0;
   static double T=0;
   static FString Report;
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   auto Check=[&](){
    Game.NoSave=false;Game.Save();Game.NoSave=true;
    Halic::Shop::Record R{};
    const uint32 Bits=Game.PaymentBits();
    if(!Game.Read(Game.Generation%2,R))return false;
    Game.RestorePayment(R.Reserved);
    return Game.PaymentBits()==Bits;
   };
   if(!Stage){
    Game.Stock=24;Game.ShowInventory();Game.OpenGlass=true;
    Game.Prefix=FPaths::ProjectSavedDir()/TEXT("PosQA");Game.Generation=uint64(FDateTime::UtcNow().GetTicks());
    PC->GetPawn()->TeleportTo(FVector(-6010,Halic::Cart+55,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(-6,-18,0));Stage++;
   }else if(Stage==1&&Game.Waiting>=0){
    Game.Requests[Game.Waiting].Quantity=2;
    Game.Station.Tongs=Game.Station.Sack=true;
    Game.Handle(PC,Key::Pick,true);Game.Handle(PC,Key::Pack,true);Stage++;
   }else if(Stage==2&&Game.Tip.Ready(Game.Clock)){
    Game.Handle(PC,Key::Pick,true);Game.Handle(PC,Key::Pack,true);Stage++;
   }else if(Stage==3&&Game.CanHandOver){
    Game.Handle(PC,Key::Give,true);
    PC->GetPawn()->TeleportTo(FVector(-6010,Halic::Cart+119,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(0,180,0));T=Game.Clock;Stage++;
   }else if(Stage==4&&Game.Clock>T+.55){
    Shot(TEXT("PosDevice.png"));
    APawn* Pawn=PC->GetPawn();
    const FVector Before=Pawn->GetActorLocation();
    Pawn->TeleportTo(Game.PosPoint()+FVector(-500,0,-41),FRotator::ZeroRotator,false,true);
    Game.PaymentInput(PC,true,false);
    bool Blocked=!Game.TillOpen;
    Pawn->TeleportTo(Game.PosPoint()+FVector(-210,0,-41),FRotator::ZeroRotator,false,true);
    Game.PaymentInput(PC,true,false);
    Report+=FString::Printf(TEXT("PosFarBlocked=%d PosBehind=%d "),Blocked,Game.TillOpen);
    Pawn->TeleportTo(Before,FRotator::ZeroRotator,false,true);Stage++;
   }else if(Stage==5&&Game.Clock>T+1.1){
    Game.PosButton(PC,4);Game.PosButton(PC,5);Game.PosButton(PC,11);
    Report+=FString::Printf(TEXT("Wrong=%d Cash=%d Sold=%d "),int(Game.TillOpen&&!Game.TillError.IsEmpty()),Game.Cash,Game.Sold);
    Game.PosButton(PC,3);Game.PosButton(PC,7);Game.PosButton(PC,10);
    Report+=FString::Printf(TEXT("Digit=%d Save=%d "),Game.Selected,Check());
    Game.PosButton(PC,0);Stage++;
   }else if(Stage==6&&Game.Clock>T+1.6){Shot(TEXT("PosKeys.png"));Stage++;}
   else if(Stage==7&&Game.Clock>T+2.1){
    Game.PosButton(PC,11);Game.PaymentInput(PC,false,true);
    Report+=FString::Printf(TEXT("BeforeTap=%d Save=%d "),Game.Cash,Check());Stage++;
   }else if(Stage==8&&Game.TapTime>1.05){Shot(TEXT("PosTap.png"));Stage++;}
   else if(Stage==9&&!Game.Paying())Stage++;
   if(Stage==10||Game.Clock>15){
    Report+=FString::Printf(TEXT("Stage=%d Stock=%d Sold=%d Cash=%d Tips=%d Profit=%d"),Stage,Game.Stock,Game.Sold,Game.Cash,Game.TipTotal,Game.DailyProfit());
    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("PosQA.txt")));
    FPlatformMisc::RequestExit(false);
   }
  }
  if(Game.Ready&&Game.TillTest&&!Game.CardTest){
   using Key=Halic::Shop::Action;
   static int Stage=0;
   static FString Report;
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   auto Aim=[&](FVector P){FVector Eye;FRotator Rot;PC->GetPlayerViewPoint(Eye,Rot);PC->SetControlRotation((P-Eye).Rotation());};
   auto Check=[&](){
    Game.NoSave=false;Game.Save();Game.NoSave=true;
    Halic::Shop::Record R{};
    const uint32 Before=Game.PaymentBits();
    if(!Game.Read(Game.Generation%2,R))return false;
    Game.RestorePayment(R.Reserved);
    return Game.PaymentBits()==Before;
   };
   if(!Stage){
    Game.Stock=24;Game.ShowInventory();Game.OpenGlass=true;
    Game.Prefix=FPaths::ProjectSavedDir()/TEXT("TillQA");Game.Generation=uint64(FDateTime::UtcNow().GetTicks());
    PC->GetPawn()->TeleportTo(FVector(-6000,Halic::Cart+36,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(-5,-8,0));Stage++;
   }else if(Stage==1&&Game.Waiting>=0){
    Game.Requests[Game.Waiting].Quantity=2;
    Game.Station.Tongs=Game.Station.Sack=true;
    Game.Handle(PC,Key::Pick,true);Game.Handle(PC,Key::Pack,true);Stage++;
   }else if(Stage==2&&Game.Tip.Ready(Game.Clock)){
    Game.Handle(PC,Key::Pick,true);Game.Handle(PC,Key::Pack,true);Stage++;
   }else if(Stage==3&&Game.CanHandOver){
    Game.Handle(PC,Key::Give,true);Game.Tender=100;
    Game.Requests[Game.Waiting].TipUntil=Game.Clock;
    Report+=FString::Printf(TEXT("Offer=%d Save=%d "),int(Game.Pay),Check());
    Aim(Game.Buyers[Game.Waiting]->GetActorLocation()+FVector(0,0,117));Stage++;
   }else if(Stage>=4&&Game.Clock>Stage*1.3){
    switch(Stage++){
     case 4:Shot(TEXT("Nakit.png"));break;
     case 5:{
      APawn* Pawn=PC->GetPawn();
      const FVector StartPoint=Pawn->GetActorLocation();
      Pawn->TeleportTo(FVector(-5300,Halic::Cart,275),FRotator::ZeroRotator,false,true);
      Game.PaymentInput(PC,true,false);
      bool FarBlocked=Game.Pay==Halic::Shop::Payment::Offered;
      Pawn->TeleportTo(FVector(-5680,Halic::Cart,275),FRotator::ZeroRotator,false,true);
      Game.PaymentInput(PC,true,false);
      Report+=FString::Printf(TEXT("FarBlocked=%d Across=%d "),FarBlocked,Game.Pay==Halic::Shop::Payment::Counting);
      Pawn->TeleportTo(StartPoint,FRotator::ZeroRotator,false,true);
      PC->SetControlRotation(FRotator(0,180,0));break;
     }
     case 6:Shot(TEXT("SagKasa.png"));break;
     case 7:{
      APawn* Pawn=PC->GetPawn();
      FVector Before=Pawn->GetActorLocation();
      Pawn->TeleportTo(Game.TillPoint()+FVector(500,0,-43),FRotator::ZeroRotator,false,true);
      Game.PaymentInput(PC,true,false);
      bool Blocked=!Game.TillOpen;
      Pawn->TeleportTo(Game.TillPoint()+FVector(-210,0,-43),FRotator::ZeroRotator,false,true);
      Game.PaymentInput(PC,true,false);
      Report+=FString::Printf(TEXT("TillFar=%d TillBehind=%d "),Blocked,Game.TillOpen);
      Pawn->TeleportTo(Before,FRotator::ZeroRotator,false,true);
     }
     Game.TillButton(PC,3);Game.TillButton(PC,6);
      Report+=FString::Printf(TEXT("Wrong=%d Cash=%d Sold=%d Save=%d "),int(Game.TillOpen&&!Game.TillError.IsEmpty()),Game.Cash,Game.Sold,Check());break;
     case 8:Game.TillButton(PC,5);Game.TillButton(PC,3);Game.TillButton(PC,2);break;
     case 9:Shot(TEXT("ParaUstu.png"));break;
     case 10:Game.TillButton(PC,6);Report+=FString::Printf(TEXT("Ready=%d Save=%d "),int(Game.Pay),Check());break;
     case 11:Game.PaymentInput(PC,false,true);break;
     case 12:Game.PaymentInput(PC,false,true);break;
    }
   }
   if(Stage==13||Game.Clock>24){
    Report+=FString::Printf(TEXT("Stage=%d Pay=%d Stock=%d Sold=%d Cash=%d Tips=%d Profit=%d"),Stage,int(Game.Pay),Game.Stock,Game.Sold,Game.Cash,Game.TipTotal,Game.DailyProfit());
    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("CashQA.txt")));
    FPlatformMisc::RequestExit(false);
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicMultiTest"))){
   using Key=Halic::Shop::Action;
   static int Stage=0,Order=0;
   static double T=0;
   static FString Report;
   auto Act=[&](Key K){Game.Handle(PC,K,Game.AtDisplay(PC));};
   auto Count=[&](){int N=0;for(auto* A:Game.Rings)if(!A->IsHidden())++N;return N;};
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   if(!Stage){
    Game.Stock=9;Game.ShowInventory();Game.OpenGlass=true;
    PC->GetPawn()->TeleportTo(FVector(-5945,Halic::Cart-106,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(-6,35,0));
    Game.Prefix=FPaths::ProjectSavedDir()/TEXT("MultiQA");
    Game.Generation=uint64(FDateTime::UtcNow().GetTicks());
    Stage=1;
   }else if(Stage==1&&Game.Waiting>=0){
    const int Amounts[]={3,2,1,3};
    Game.Requests[Game.Waiting].Quantity=Amounts[Order];
    Game.Station.Tongs=Game.Station.Sack=true;
    Game.NoSave=false;Game.Save();Game.NoSave=true;
    Halic::Shop::Record R{};
    Report+=FString::Printf(TEXT("Q%d Save%d "),Game.Requested(),int(Game.Read(Game.Generation%2,R)&&int((R.Reserved>>3)&3u)+1==Game.Requested()));
    Act(Key::Pick);Act(Key::Pack);Stage=2;
   }else if(Stage==2&&Game.Tip.Ready(Game.Clock)){
    if(!Game.Filled()){
     Act(Key::Give);
     Report+=FString::Printf(TEXT("Partial%d/%d "),Game.Tip.Packed(Game.Clock),Count());
     if(Order==3){Game.Requests[Game.Waiting].TipUntil=Game.Clock;Stage=4;}
     else{
      if(Order==0&&Game.Tip.Packed(Game.Clock)==2)Shot(TEXT("KeseIlerleme.png"));
      Act(Key::Pick);Act(Key::Pack);
     }
    }else{
     if(Order==0)Shot(TEXT("KeseTam.png"));
     Act(Key::Pick);
     T=Game.Clock;Stage=3;
    }
   }else if(Stage==3&&Game.Clock>T+.24){
    Act(Key::Give);
    Report+=FString::Printf(TEXT("Sold%d Stock%d Cash%d Tips%d "),Game.Sold,Game.Stock,Game.Cash,Game.TipTotal);
    ++Order;Stage=1;
   }
   if(Stage==4||Game.Clock>33){
    if(Stage==4&&Game.Waiting>=0)return;
    Report+=FString::Printf(TEXT("End%d Visible%d Profit%d"),Stage,Count(),Game.DailyProfit());
    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("MultiQA.txt")));
    FPlatformMisc::RequestExit(false);
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicCrateTest"))){
   static int Stage=0;
   static FString Report;
   static bool Capture=false;
   auto CheckSave=[&](){
    Game.NoSave=false;
    Game.Save();
    Game.NoSave=true;
    Halic::Shop::Record R{};
    return Game.Read(Game.Generation%2,R)&&R.Count==Game.Stock&&R.Unloading==uint32(Game.Stocking)&&
     int((R.Reserved>>1)&3u)==(Game.PaidBatch-24)/12&&R.Money==Game.Cash;
   };
   auto Visible=[&](){int N=0;for(auto* A:Game.Rings)if(!A->IsHidden())++N;return N;};
   if(!Stage){
    Game.Prefix=FPaths::ProjectSavedDir()/TEXT("CrateQA");
    Game.Generation=uint64(FDateTime::UtcNow().GetTicks());
    Game.Cash=3000;
    PC->GetPawn()->TeleportTo(FVector(-6140,Halic::Cart,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(-1,0,0));
    for(int I=0;I<12;I++)Game.Walkers[I].Phase=1.+I*2.;
    Stage++;
   }else if(Capture){
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Kapasite%d.png"),Game.Capacity())),false,false);
    Capture=false;
   }else if(Game.Clock>.7*Stage){
    if(Stage<=3){
     if(Stage>1){
      Game.Stock=0;Game.ShowInventory();Game.UpgradeCart();
     }
     const int Start=Game.Cash;
     if(Stage==2){
      Game.SetPhone(true);
      Game.ScreenSize=FVector2D(200,400);
      Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(.25,.48));
      Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(.5,.82));
      Game.SetPhone(false);
     }else Game.Interact(true,false);
     const int Price=Start-Game.Cash;
     const bool Order=Game.State==Halic::Job::Outbound&&CheckSave();
     Game.Advance(60);
     Game.Interact(false,true);
     Game.Advance(60);
     for(int J=0;J<Game.PaidBatch-1&&Game.Stocking;J++)Game.UpdateStocking(PC,true,.421);
     const bool Partial=Game.Stocking&&Game.Stock==Game.PaidBatch-1&&CheckSave();
     if(Game.Stocking)Game.UpdateStocking(PC,true,.421);
     Report+=FString::Printf(TEXT("Level=%d Cost=%d Order=%d Partial=%d Full=%d Stock=%d Visible=%d "),Game.CartLevel,Price,Order,Partial,!Game.Stocking&&CheckSave(),Game.Stock,Visible());
     Capture=true;
    }else{
     const int Before=Game.Cash;
     if(Game.Stock>0){
      Game.Waiting=0;Game.Requests[0].Quantity=1;
      Game.Tip.Start(0,Game.Clock,Game.Clock);Game.Tip.Bagging=true;
      Game.Sell(0);
     }
     Report+=FString::Printf(TEXT("AfterSale=%d Revenue=%d Save=%d "),Visible(),Game.Cash-Before,CheckSave());
     Game.Stock=0;Game.ShowInventory();
     Game.Cash=239;Game.OrderBatch();
     Report+=FString::Printf(TEXT("Insufficient=%d "),Game.Cash==239&&Game.State==Halic::Job::Idle);
     Game.Cash=300;const int Low=Game.Quote();Game.Cash=420;
     Report+=FString::Printf(TEXT("Fallback=%d/%d"),Low,Game.Quote());
     FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("CrateQA.txt")));
     FPlatformMisc::RequestExit(false);
    }
    Stage++;
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicWidthTest"))){
   static int Step=0;
   static double Width[3]{};
   auto Shot=[&](int I){
    Width[I]=Game.Pane->Bounds.BoxExtent.Y*2.;
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Kademe%d.png"),I)),false,false);
   };
   if(!Step){
    Game.Cash=720;Game.Stock=24;
    for(int I=0;I<12;I++)Game.Walkers[I].Phase=1.+I*2.;
    Game.ShowInventory();
    PC->GetPawn()->TeleportTo(FVector(-6190,Halic::Cart-40,275),FRotator::ZeroRotator,false,true);
    PC->SetControlRotation(FRotator(-2,6,0));
    Step++;
   }else if(Game.Clock>Step*.6){
    switch(Step++){
     case 1:Shot(0);break;
     case 2:case 6:Game.SetPhone(true);break;
     case 3:case 7:
      Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(.75,.48));
      Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(.5,.82));break;
     case 4:case 8:Game.SetPhone(false);break;
     case 5:Shot(1);break;
     case 9:Shot(2);break;
     case 10:Game.UpgradeCart();Game.OpenGlass=true;Game.PlaceCart({0,12});Game.UpdateDisplay();break;
     case 11:
      FFileHelper::SaveStringToFile(FString::Printf(TEXT("Level=%d Cash=%d Width=%.1f/%.1f/%.1f Hull=%.1f Tray=%.1f Lift=%.1f Notice=%s"),
       Game.CartLevel,Game.Cash,Width[0],Width[1],Width[2],Game.CartHull->GetUnscaledBoxExtent().Y,Game.Station.Tray.Y-Halic::Cart,Game.Lift,*Game.Notice),*(FPaths::ProjectSavedDir()/TEXT("WidthQA.txt")));
      FPlatformMisc::RequestExit(false);break;
    }
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicHandsTest"))){
   using Key=Halic::Shop::Action;
   static int Stage=0;
   static double T=0;
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   auto Act=[&](Key K){Game.Handle(PC,K,Game.AtDisplay(PC));};
   auto Aim=[&](FVector V){
    FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
    PC->SetControlRotation((V-Eye).Rotation());
   };
   if(Stage==0){
    Game.Stock=24;Game.ShowInventory();
    PC->GetPawn()->TeleportTo(FVector(-5945,Halic::Cart-106,275),FRotator::ZeroRotator,false,true);
    Stage++;
   }else if(Stage==1&&Game.Clock>.6){Aim(Game.Station.Tray);Stage++;}
   else if(Stage==2&&Game.Clock>.85){Shot(TEXT("HintTools.png"));Stage=22;} else if(Stage==22&&Game.Clock>.99){Stage=2;Act(Key::Use);Aim(Game.Station.BagBase+FVector(0,0,12));Stage++;}
   else if(Stage==3&&Game.Clock>1.2){Act(Key::Use);PC->SetControlRotation(FRotator(0,180,0));Stage++;}
   else if(Stage==4&&Game.Waiting>=0){Act(Key::Pick);if(!Game.Tip.Active()){Shot(TEXT("ServisCam.png"));Act(Key::Use);Stage++;T=Game.Clock;}}
   else if(Stage==5&&Game.Clock>T+.8){Act(Key::Pick);Stage++;}
   else if(Stage==6&&Game.Clock>T+1.6){Shot(TEXT("ServisMasa.png"));Stage++;}
   else if(Stage==7&&Game.Clock>T+2.){Act(Key::Pack);Stage++;}
   else if(Stage==8&&Game.Clock>T+3.){Shot(TEXT("ServisKese.png"));Stage++;}
   else if(Stage==9&&Game.Clock>T+3.3){Act(Key::Give);Act(Key::Use);Stage++;}
   if((Stage==10&&Game.Clock>T+4.)||Game.Clock>12){
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("Stage=%d Pane=%d Lift=%.1f Tongs=%d Bag=%d Stock=%d Sold=%d Cash=%d"),Stage,Game.Pane?Game.Pane->GetNumSections():0,Game.Lift,Game.Station.Tongs,Game.Station.Sack,Game.Stock,Game.Sold,Game.Cash),*(FPaths::ProjectSavedDir()/TEXT("HandsQA.txt")));
    FPlatformMisc::RequestExit(false);
   }
  }
  if(Game.Ready&&FParse::Param(FCommandLine::Get(),TEXT("HalicQueueTest"))){
   static int Step=0,First=-1;
   static FVector Start;
   static double Drift=0;
   auto Shot=[](const TCHAR* N){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/N),false,false);};
   if(!Step){
    Game.Stock=24;Step=1;
    Game.ShowInventory();
    PC->SetControlRotation(FRotator(-4,25,0));
   }else if(Game.Waiting>=0){
    if(Step==1){First=Game.Waiting;Start=Game.Buyers[First]->GetActorLocation();Step=2;}
    if(First==Game.Waiting)Drift=FMath::Max(Drift,FVector::Distance(Start,Game.Buyers[First]->GetActorLocation()));
    if(Step==2&&Game.Left()<18){Shot(TEXT("Sabir.png"));Step=3;}
    if(Step==3&&Game.Left()<3){Shot(TEXT("SabirSon.png"));Step=4;}
    if(Step==4&&Game.Waiting!=First&&Game.Sold==0&&Game.Stock==24)Step=5;
    if(Step==5&&Game.Left()<19){Game.Serve(PC,true,true);if(Game.Sold)Step=6;}
    if(Step==6&&Game.Left()<6){Game.Serve(PC,true,true);if(Game.Sold==2)Step=7;}
   }
   // Each timed sale needs its own customer within this isolated patience test.
   if(Game.Waiting<0)Game.NextBuyer=Game.Clock;
   if(Step==7||Game.Clock>55){
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("Stage=%d Drift=%.2f Stock=%d Sold=%d Tips=%d Cash=%d Profit=%d"),Step,Drift,Game.Stock,Game.Sold,Game.TipTotal,Game.Cash,Game.DailyProfit()),*(FPaths::ProjectSavedDir()/TEXT("QueueQA.txt")));
    FPlatformMisc::RequestExit(false);
   }
  }
  if(Game.Cash!=Balance)Audio(true); if(bVerify){
   static int Stage=0;
#if !UE_BUILD_SHIPPING
   static const bool Models=FParse::Param(FCommandLine::Get(),TEXT("HalicModelTest"));
   if(Models&&Game.Ready){
    static int Step=0;
    auto& Props=Game.Station;
    if(Step==0){


     UE_LOG(LogTemp,Display,TEXT("ModelTest Parts=%d Path=%d"),Game.CartParts.Num(),
      int(Game.CartPathClear(PC->GetPawn(),{0,3,0})));
     Game.SetPhone(true);Stage=-1;
     ++Step;
    }else if(Step==1&&Game.Clock>1){
     UE_LOG(LogTemp,Display,TEXT("ModelTest Phone=%d"),int(Game.PhoneRoot.IsValid()&&Game.PhoneRoot->IsVisible()&&Game.PhoneRoot->GetAttachChildren().Num()>0));
     FScreenshotRequest::RequestScreenshot(TEXT("HalicPhone.png"),false,false);
     ++Step;
    }else if(Step>=2&&Step<=4&&Game.Clock>Step*.65){
     auto TapPhone=[&](double X,double Y){Game.ClickPhone(Game.ScreenOrigin+Game.ScreenSize*FVector2D(X,Y));};
     if(Step==2){
      Game.Cash=420;
      TapPhone(.5,.32);
      TapPhone(.75,.32);
      FScreenshotRequest::RequestScreenshot(TEXT("HalicUpgrade.png"),false,false);
     }else if(Step==3){
      TapPhone(.5,.82);
      TapPhone(.25,.95);
      TapPhone(.25,.32);
      FScreenshotRequest::RequestScreenshot(TEXT("HalicOrder.png"),false,false);
     }else{
      TapPhone(.5,.82);
      TapPhone(.75,.95);
      UE_LOG(LogTemp,Display,TEXT("ModelTest Level=%d Cash=%d Order=%d"),Game.CartLevel,Game.Cash,int(Game.State==Halic::Job::Outbound));
      auto* Driver=PC->GetPawn().Get();
      const FVector Home=Driver->GetActorLocation();
      const FRotator Look=PC->GetControlRotation();
      PC->SetControlRotation(FRotator::ZeroRotator);
      for(int Side:{-1,1}){
       Driver->SetActorLocation(FVector(-5800+Side*127,Halic::Cart+Game.CartOffset.Y,Home.Z),false,nullptr,ETeleportType::TeleportPhysics);
       const auto Before=Game.CartOffset;
       Game.DriveCart(PC,17.5/155.,true,{0,1});
       const bool Held=Game.Pushing;
       Game.DriveCart(PC,0,true,{0,0});
       UE_LOG(LogTemp,Display,TEXT("ModelTest Side=%d Held=%d Released=%d Moved=%s Z=%.1f"),Side,int(Held),int(!Game.Pushing),*(Game.CartOffset-Before).ToString(),Home.Z);
      }
      Driver->SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);
      PC->SetControlRotation(Look);
      Stage=1;
      if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
      const FVector Target=Props.Tray+FVector(17,0,9);
     const FVector Offset(-50,-67,58);
     auto* View=W->SpawnActor<ACameraActor>(Target+Offset,(-Offset).Rotation());
     if(View)PC->SetViewTarget(View);
     }
     ++Step;
    }else if(Step==5&&Game.StockingComplete){
     FScreenshotRequest::RequestScreenshot(TEXT("HalicStation.png"),false,false);
     ++Step;
    }
    if(Game.Sold>0&&Stage<3){
     bool Delivered=false;
     for(auto* Parcel:Props.Parcels)if(Parcel&&Parcel->IsVisible())Delivered=true;
     UE_LOG(LogTemp,Display,TEXT("ModelTest Closed=%d Bag=%d Jaws=%d Delivered=%d"),
      int(Game.PhoneRoot.IsValid()&&!Game.PhoneRoot->IsVisible()),int(Props.Bag&&Props.Bag->GetNumSections()>0),
      int(Props.Jaw[0]&&Props.Jaw[1]&&Props.Jaw[0]->GetNumSections()&&Props.Jaw[1]->GetNumSections()),int(Delivered));
    }
   }
#endif
   if(Stage==0&&Game.Ready&&Game.Clock>1){
    Game.Interact(true,false);
    Stage=1;
   }else if(Stage==1&&Game.State==Halic::Job::Waiting){
    Game.Interact(false,true);
    Stage=2;
   }
   if(Stage<3&&((Game.Sold>0&&!Game.Stocking)||W->GetTimeSeconds()>60)){
    const FString Summary=FString::Printf(TEXT("World=%s Ready=%d Stage=%d Cash=%d Stock=%d Sold=%d Time=%.2f StockingComplete=%d"),*W->GetName(),Game.Ready?1:0,Stage,Game.Cash,Game.Stock,Game.Sold,Game.Clock,int(Game.StockingComplete));
    FFileHelper::SaveStringToFile(Summary,*(FPaths::ProjectSavedDir()/TEXT("HalicKontrol.txt")));
    Stage=3;
    FPlatformMisc::RequestExit(false);
   }
  }
 }
 public:
 void StartupModule() override {Room.InitSteam();TearDown=FWorldDelegates::OnWorldBeginTearDown.AddRaw(this,&FHalicModule::Finish);Overlay=AHUD::OnHUDPostRender.AddRaw(this,&FHalicModule::Draw);Handle=FWorldDelegates::OnWorldPostActorTick.AddRaw(this,&FHalicModule::Update);}
 void ShutdownModule() override {Room.StopSteam();FWorldDelegates::OnWorldBeginTearDown.Remove(TearDown);AHUD::OnHUDPostRender.Remove(Overlay);FWorldDelegates::OnWorldPostActorTick.Remove(Handle);}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FHalicModule, HalicUE, "HalicUE");
