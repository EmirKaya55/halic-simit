#include "CoreMinimal.h"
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
#include "Morning.inl"

namespace Halic
{
constexpr double Cart=-3592.02084, Bakery=-4841.477;
const FVector2D Drop(-5930,Cart+180);
const FVector2D SalesCounter(-5927,Cart);
constexpr double RequestRange=250.;
const FVector2D Route[]={{-3960,Bakery},{-4000,-4800},{-5900,-4800},{-5900,-3400},Drop};
enum class Job {Idle,Outbound,Waiting,Returning};
struct CustomerRequest
{
 double PreviousDistance=0, VisibleUntil=0;
 bool Bought=false;
};
struct Shop
{
 TWeakObjectPtr<UWorld> World;
 TMap<FName,AActor*> Actors;
 AActor *Runner[12]{}, *Rings[24]{}, *Hands[12]{}, *Buyers[12]{}, *Arm[12]{};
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
#include "Day.inl"
#include "Stocking.inl"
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
  Ready=true;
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
   Runner[i]->SetActorLocationAndRotation(FVector(Pos.X+co*x-si*y,Pos.Y+si*x+co*y,K[2]-(Pos.X<-4150?0:9)),FRotator(K[4],K[5]+FMath::RadiansToDegrees(Angle),K[3]));
   Runner[i]->SetActorScale3D(FVector(K[6],K[7],K[8]));
  }
 }
 void Advance(double Dt){
  if(State!=Job::Outbound&&State!=Job::Returning)return;
  double Remain=Dt*240;
  while(Remain>0){
   FVector2D V=Route[Dest]-Pos;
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
   Stock=24;
   BeginStocking();
   Runner[11]->SetActorHiddenInGame(true);
   State=Job::Returning;Dest=3;
   Say(TEXT("24 simit teslim alındı"));
  }else if(Counter){
   if(State!=Job::Idle)return Say(TEXT("Kurye görevde"));
   if(Stock)return Say(TEXT("Önce vitrindeki simitleri sat"));
   if(Cash<240)return Say(TEXT("Yetersiz bakiye"));
   Cash-=240;
   State=Job::Outbound;Dest=1;Pos=Route[0];Phase=Angle=0;
   Pose();
   for(auto* A:Runner)A->SetActorHiddenInGame(false);
   Say(TEXT("24 simit sipariş edildi   -240 TL"));
  }
 }
 void Tick(APlayerController* PC,double Dt);
};
}
void Halic::Shop::Tick(APlayerController* PC,double Dt){
 Clock+=Dt;
 FVector2D P=XY(PC->GetPawn());
 bool Counter=P.X>=-3685&&P.X<=-3505&&FMath::Min(FMath::Abs(P.Y-Bakery+160),FMath::Abs(P.Y-Bakery-250))<135;
 bool Close=(P-Drop).Size()<300;
 if(PC->WasInputKeyJustPressed(EKeys::E))Interact(Counter,Close);
 Advance(Dt);
 if(Stocking)UpdateStocking(PC,Close||NoSave||Test);
 for(int i=0;i<12;i++){
  const double D=(XY(Buyers[i])-SalesCounter).Size();
  auto& Request=Requests[i];
  if(D>=RequestRange)Request={};
  else if(Request.VisibleUntil==0&&!Near[i]&&D<Request.PreviousDistance){
   Request.VisibleUntil=Clock+3.4;
  }
  Request.PreviousDistance=D;
  if(D>155)Near[i]=false;
  if(D<58&&!Near[i]&&Stock>0&&!Stocking){
   Near[i]=true;
   Request.Bought=true;
   Request.VisibleUntil=Clock+1.15;
   Rings[--Stock]->SetActorHiddenInGame(true);
   Cash+=15;++Sold;
   Holding[i]=Clock+8;
   Hands[i]->SetActorHiddenInGame(false);
   Say(TEXT("Simit satıldı   +15 TL"));
  }
  if(Holding[i]>Clock)Hands[i]->SetActorLocationAndRotation(Arm[i]->GetActorTransform().TransformPosition(FVector(0,0,-100)),Buyers[i]->GetActorRotation());
  else if(Holding[i]>0){Hands[i]->SetActorHiddenInGame(true);Holding[i]=0;}
 }
 const int Minutes=420+int(Elapsed*3);
 Label(0,FString::Printf(TEXT("%d. gün    %02d:%02d     |     %d TL    /    %d simit    /    %d satış"),Day,Minutes/60,Minutes%60,Cash,Stock,Sold));
 Label(2,Clock<Until?Notice:FString());
 bool ShopGoal=false,CartGoal=false;
 FString Hint;
 if(State==Job::Outbound){Hint=TEXT("Kurye yolda   |   Arabaya dön");CartGoal=true;}
 else if(State==Job::Waiting){Hint=Close?TEXT("E   |   24 simidi teslim al"):TEXT("Kurye arabada bekliyor");CartGoal=true;}
 else if(Stocking) Hint=TEXT("Simitler vitrine diziliyor");
 else if(Stock) Hint=TEXT("Simit   15 TL    |    Müşteriler otomatik satın alır");
 else if(State==Job::Returning) Hint=TEXT("Kurye pastaneye dönüyor");
 else if(Counter) Hint=TEXT("E   |   24 simit sipariş et   240 TL");
 else if(FMath::Abs(P.Y-Bakery)<490&&P.X>-3860&&P.X<-3200)Hint=TEXT("Tezgâhtaki çalışana yaklaş");
 else {Hint=TEXT("Stok boş   |   Pastaneye git");ShopGoal=true;}
 Label(1,Hint+TEXT("     |     Esc  Çıkış"));
 FVector2D Target=ShopGoal?Route[0]:Drop,Diff=P-Target;
 double M=Diff.Size()/100;
 if((ShopGoal||CartGoal)&&M>3){
  Labels[3]->SetWorldSize(float(FMath::Clamp(M*1.8,10.,52.)));
  Labels[3]->GetOwner()->SetActorLocationAndRotation(FVector(Target.X,Target.Y,490),FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Diff.Y,Diff.X)),0));
  Label(3,FString::Printf(TEXT("%s   %.0f m"),ShopGoal?TEXT("PASTANE"):TEXT("SİMİT ARABASI"),M));
 }else Label(3,FString());
}
class FHalicModule final : public FDefaultGameModuleImpl {
 Halic::Shop Game;
 FDelegateHandle Handle,Overlay,TearDown;
#include "DayUI.inl"
#include "CustomerUI.inl"
 void Finish(UWorld* W){if(Game.World.Get()==W)Game.Save();}
 void Draw(AHUD* HUD,UCanvas* Canvas){
  if(!Game.Ready||!HUD||!Canvas||Game.World.Get()!=HUD->GetWorld())return;
  float W=Canvas->SizeX,H=Canvas->SizeY;
  auto* Font=GEngine->GetLargeFont();
  if(!Font)return; if(Game.Closed){Summary(HUD,Font,W,H);return;}
  DrawCustomerRequests(HUD,Font,W,H);
  for(int i=0;i<3;i++){
   auto& Text=Game.Shown[i];
   if(Text.IsEmpty())continue;
   float TW=0,TH=0;
   HUD->GetTextSize(Text,TW,TH,Font,1.f);
   float Ratio=FMath::Min(W*.90f/FMath::Max(1.f,TW),FMath::Clamp(H/800.f,.68f,2.f)*(i==0?24.f:20.f)/FMath::Max(1.f,TH));
   float P=H*.014f;
   float X=i==0?W*.026f+P*1.6f:(W-TW*Ratio)*.5f;
   float Y=i==0?H*.034f+P:H*(i==1?.94f:.866f)-TH*Ratio;
   HUD->DrawRect(FLinearColor(.009f,.025f,.036f,.87f),X-P*1.6f,Y-P,TW*Ratio+P*3.2f,TH*Ratio+P*2);
   if(i==0) HUD->DrawRect(FLinearColor(1,.46f,.09f,1),X-P*1.6f,Y-P,3,TH*Ratio+P*2);
   HUD->DrawText(Text,i==0?FLinearColor(1,.83f,.51f):i==1?FLinearColor::White:FLinearColor(.48f,1,.68f),X,Y,Font,Ratio);
  }
 }
 void Update(UWorld* W,ELevelTick TickType,float Delta){
  if(!W||!W->IsGameWorld()||!W->HasBegunPlay())return;
  APlayerController* PC=W->GetFirstPlayerController();
  if(!PC||!PC->GetPawn())return;
  if(PC->WasInputKeyJustPressed(EKeys::Escape)){Game.Save();FPlatformMisc::RequestExit(false);return;}
  static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("HalicIsikTest"));
  static const bool bVerify=FParse::Param(FCommandLine::Get(),TEXT("HalicKontrol"));
  if(Game.World.Get()!=W){
   Game=Halic::Shop();Game.Start(W,PC);
   if(!Preview)Coast::Morning(W);
   if(Game.Ready)Game.Resume(PC,Preview||bVerify);
  }
  if(Preview)Coast::Preview(W,PC);
  if(Game.Ready){Game.Run(PC,FMath::Min(.25f,Delta));if(Game.Test)TestDay(PC);}

  if(bVerify){
   static int Stage=0;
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
 void StartupModule() override {TearDown=FWorldDelegates::OnWorldBeginTearDown.AddRaw(this,&FHalicModule::Finish);Overlay=AHUD::OnHUDPostRender.AddRaw(this,&FHalicModule::Draw);Handle=FWorldDelegates::OnWorldPostActorTick.AddRaw(this,&FHalicModule::Update);}
 void ShutdownModule() override {FWorldDelegates::OnWorldBeginTearDown.Remove(TearDown);AHUD::OnHUDPostRender.Remove(Overlay);FWorldDelegates::OnWorldPostActorTick.Remove(Handle);}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FHalicModule, HalicUE, "HalicUE");
