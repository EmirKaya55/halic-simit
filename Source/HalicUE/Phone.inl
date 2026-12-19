// Shop's camera-mounted handset and the two extensions to the existing display.
int CartLevel=0,UpgradeSpend=0;
bool PhoneOpen=false;
TWeakObjectPtr<USceneComponent> PhoneRoot;
TWeakObjectPtr<UStaticMeshComponent> DisplayRails[2];

int ServiceRadius()const{return 58+24*CartLevel;}
int UpgradePrice()const{return 120*(CartLevel+1);}

void UpdateDisplay(){
 FitCart();
 for(int i=0;i<2;++i)
  if(DisplayRails[i].IsValid())DisplayRails[i]->SetVisibility(i<CartLevel);
}
void UpgradeCart(){
 if(CartLevel>=2)return Say(TEXT("Vitrin en geniş halinde"));
 const int Price=UpgradePrice();
 if(Cash<Price)return Say(TEXT("Yükseltme için bakiye yetersiz"));
 if(Cash-Price+(PendingBatch()?PaidBatch:Stock)*Book.Price[0]<BaseBatch*UnitCost)
  return Say(TEXT("Yeni sipariş için 240 TL ayır"));
 auto* PC=World->GetFirstPlayerController();
 if(!CartHull||!PC||!PC->GetPawn())return Say(TEXT("Araba hazır değil"));
 const FVector2D Local=XY(PC->GetPawn())-FVector2D(-5800,Cart)-CartOffset;
 if(FMath::Abs(Local.X)<90&&FMath::Abs(Local.Y)<107+Wing()+WingStep+36)
  return Say(TEXT("Arabanın ucundan biraz uzaklaş"));
 if(!CartPathClear(PC->GetPawn(),FVector(0,0,.1),WingStep))
  return Say(TEXT("Genişletmek için boş alana geç"));
 Cash-=Price;
 UpgradeSpend+=Price;
 ++CartLevel;
 UpdateDisplay();
 Say(FString::Printf(TEXT("Yeni vitrin genişliği: %d cm"),192+48*CartLevel));
}
void BuildPhone(UCameraComponent* Camera){
 if(!Camera)return;
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!Cube||!Material)return;
 auto Part=[&](USceneComponent* Parent,FVector Place,FVector Size,FLinearColor Color){
  auto* Owner=Parent->GetOwner();
  auto* Piece=NewObject<UStaticMeshComponent>(Owner);
  Owner->AddInstanceComponent(Piece);
  Piece->SetMobility(EComponentMobility::Movable);
  Piece->SetupAttachment(Parent);
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Piece->SetCanEverAffectNavigation(false);
  Piece->SetCastShadow(false);
  Piece->SetStaticMesh(Cube);
  auto* Surface=UMaterialInstanceDynamic::Create(Material,Piece);
  Surface->SetVectorParameterValue(TEXT("Color"),Color);
  Piece->SetMaterial(0,Surface);
  Piece->RegisterComponent();
  Piece->SetWorldScale3D(Size/100.);
  Piece->SetRelativeLocation(Place);
  return Piece;
 };
 auto* Root=NewObject<USceneComponent>(Camera->GetOwner());
 Camera->GetOwner()->AddInstanceComponent(Root);
 Root->SetupAttachment(Camera);
 Root->RegisterComponent();
 Root->SetRelativeLocation(FVector(30,0,0));
 PhoneRoot=Root;
 const FLinearColor Copper(.64f,.27f,.08f);
 auto* Source=Rings[0]->FindComponentByClass<UStaticMeshComponent>();
 if(Source&&Source->GetMaterial(0)){
  auto* Body=ServingStation::Part<UProceduralMeshComponent>(Camera->GetOwner());
  Body->AttachToComponent(Root,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
  Body->SetCastShadow(false);
  PropMesh Shell;
  const FColor Gold(240,178,83),Glass(23,39,44),Enamel(24,113,108);
  auto Housing=[&](double X,double Width,double Height,double R,FColor Tint){
   auto Point=[&](int I){
    int Corner=(I/5)%4;
    double A=(Corner+(I%5)*.25)*UE_DOUBLE_PI*.5;
    return FVector(X,(Corner==0||Corner==3?1:-1)*(Width*.5-R)+R*FMath::Cos(A),
     (Corner<2?1:-1)*(Height*.5-R)+R*FMath::Sin(A));
   };
   for(int I=0;I<20;I++){
    FVector A=Point(I),B=Point(I+1),D(.95-X,0,0);
    Shell.Face({X,0,0},B,A,A,Tint);
    Shell.Face(A,B,B+D,A+D,Tint);
   }
  };
  Housing(-.48,13.8,23.4,1.18,Enamel);
  Housing(-.59,13.2,22.8,1.02,Gold);
  Housing(-.7,12.94,22.54,.91,Glass);
  for(int I=-2;I<=2;I++)Shell.Block({-.76,I*.34,10.18},{.1,.22,.15},Gold);
  Shell.Block({-.76,0,-10.18},{.1,2.4,.13},Gold);
  Shell.Block({0,6.98,4},{.56,.32,2.05},Gold);
  Shell.Block({0,-6.98,3},{.52,.30,3.1},Gold);
  Shell.Build(Body,Source->GetMaterial(0));
 }
 Root->SetVisibility(false,true);

 // Mount new brass display edging around the actual ring arrangement in this level.
 FBox Bounds(ForceInit);
 for(auto* Ring:Rings)Bounds+=Ring->GetComponentsBoundingBox(true);
 if(!Bounds.IsValid)return;
 for(int i=0;i<2;++i){
  auto* Stand=World->SpawnActor<AActor>();
  if(!Stand)continue;
  auto* Mount=NewObject<USceneComponent>(Stand);
  Stand->SetRootComponent(Mount);
  Mount->RegisterComponent();
  Stand->SetActorLocation(FVector(i?Bounds.Max.X+1:Bounds.Min.X-1,Bounds.GetCenter().Y,Bounds.Min.Z));
  DisplayRails[i]=Part(Mount,FVector::ZeroVector,FVector(2.5,Bounds.GetSize().Y+5,3.5),Copper);
 }
 UpdateDisplay();
}
FVector2D ScreenOrigin{},ScreenSize{};
enum class App { Home,Order,Upgrade,Bank,Reviews,Weather,Tasks,Prices,Report,Branches,CafeMenu,CafeName };
App Page=App::Home;
void PositionPhone(APlayerController* PC){
 if(!PhoneRoot.IsValid())return;
 int W,H;PC->GetViewportSize(W,H);
 auto* Parent=PhoneRoot->GetAttachParent();
 if(!Parent||W<=0||H<=0)return;
 FVector2D A,B;
 auto Frame=Parent->GetComponentTransform();
 if(!PC->ProjectWorldLocationToScreen(Frame.TransformPosition({30,0,0}),A,true)||
    !PC->ProjectWorldLocationToScreen(Frame.TransformPosition({30,1,0}),B,true))return;
 const double Unit=(B-A).Size();
 if(Unit<.01)return;
 const double Scale=FMath::Min(H*.75/23.4,W*.8/13.8)/Unit;
 PhoneRoot->SetRelativeScale3D(FVector(Scale));
 PhoneRoot->SetRelativeLocation({30,(W*.96-A.X)/Unit-7.6*Scale,(A.Y-H*.955)/Unit+12*Scale});
}
int SelectedRow=0;
int CatalogHit(FVector2D P)const{
 if(P.X<.04||P.X>.96)return 0;
 if(P.Y>=.2&&P.Y<.74)return 10+int((P.Y-.2)/.09);
 if(P.Y>=.78&&P.Y<.875)return 5;
 return 0;
}
int PhoneHit(FVector2D Pixel)const{
 if(!PhoneOpen||ScreenSize.X<=0||ScreenSize.Y<=0)return 0;
 const FVector2D P=(Pixel-ScreenOrigin)/ScreenSize;
 if(P.X<0||P.X>1||P.Y>1)return 0;
 if(P.Y>=.90)return Page!=App::Home&&P.X<.5?4:3;
 if(Page==App::Order||Page==App::Upgrade)return CatalogHit(P);
 const double X=P.X*486,Y=P.Y*620;
 if(Page==App::CafeMenu&&X>=20&&X<466&&Y>=479&&Y<520)return X<243?97:98;
 if(Page==App::CafeMenu&&X>=20&&X<466&&Y>=143&&Y<479&&FMath::Fmod(Y-143,48.)<41)return 90+int((Y-143)/48);
 if(Page==App::CafeName&&X>=23&&X<463){
  if(Y>=165&&Y<357)return 100+int((Y-165)/48)*11+int((X-23)/40);
  if(Y>=382&&Y<=430)return X<243?144:145;
  if(Y>=451&&Y<=501)return 146;
 }
 if(Page==App::Report&&X>=20&&X<=466&&Y>=474&&Y<=522)return 26;
 if(Page==App::Branches&&X>=20&&X<=466&&Y>=143&&Y<521&&FMath::Fmod(Y-143,42.)<37)return 70+int((Y-143)/42);
 if(Page==App::Bank&&Y>=204&&Y<=251)return X>=20&&X<=236?30:X>=250&&X<=466?31:0;
 if(Page==App::Tasks&&X>=306&&X<=450&&Y>=165&&Y<=470&&FMath::Fmod(Y-165,128.)<=49)return 40+int((Y-165)/128);
 if(Page==App::Prices&&Y>=121&&Y<=486&&FMath::Fmod(Y-121,64.)<=45){
  int Base=50+2*int((Y-121)/64);
  return X>=334&&X<=387?Base:X>=397&&X<=450?Base+1:0;
 }
 if(Page!=App::Home||P.Y<.265||P.Y>=.805||FMath::Fmod(P.Y-.265,.135)>.121)return 0;
 const int Cell=int((P.Y-.265)/.135)*2+(P.X>.5);
 return Cell<2?1+Cell:18+Cell;

}
void SetPhone(bool Open){
 if(PhoneOpen==Open)return;
 PhoneOpen=Open;Page=App::Home;
 ScreenSize=FVector2D::ZeroVector;
 if(PhoneRoot.IsValid())PhoneRoot->SetVisibility(Open,true);
 if(auto* PC=World->GetFirstPlayerController()){
  PC->SetIgnoreLookInput(Open);
  PC->SetIgnoreMoveInput(Open);
  PC->SetShowMouseCursor(Open);
  if(Open){
   PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
   int W,H;PC->GetViewportSize(W,H);PositionPhone(PC);PC->SetMouseLocation(W-H/4,H*3/5);
  }else PC->SetInputMode(FInputModeGameOnly());
 }
}
void ClickPhone(FVector2D Pixel){
 const int Hit=PhoneHit(Pixel);
 if(Hit>=90){CafeClick(Hit);return;}
 if(Hit==4&&Page==App::CafeName){Page=App::CafeMenu;return;}
 if(Hit>=70){Expand(Hit);return;}
 if(Hit>=30){Manage(Hit);return;}
 if(Hit>=20&&Hit<=26){
  Page=App(Hit-17);Until=0;
  if(PhoneRoot.IsValid())PhoneRoot->SetVisibility(false,true);
  return;
 }
 if(Hit>=10&&Hit<=15){SelectedRow=Hit-10;Until=0;return;}
 if((Hit==1||Hit==2)&&PhoneRoot.IsValid()){PhoneRoot->SetVisibility(false,true);SelectedRow=0;Until=0;}
 switch(Hit){
  case 1:Page=App::Order;break;
  case 2:Page=App::Upgrade;break;
  case 4:Page=App::Home;if(PhoneRoot.IsValid())PhoneRoot->SetVisibility(true,true);break;
  case 5:
   if(!SelectedRow){if(Page==App::Order)OrderBatch();else UpgradeCart();}
   else if(Page==App::Order&&Has(SelectedRow))OrderGoods(SelectedRow);
   else if(Page==App::Upgrade&&!Has(SelectedRow))Unlock(SelectedRow);
   else {Page=Page==App::Order?App::Upgrade:App::Order;Until=0;}
   break;
  case 3:SetPhone(false);break;
 }
}
void DrawPhone(AHUD* HUD,UFont* Font,float W,float H){
 float Width=FMath::Min(W*.78f,H*.49f),Height=Width*1.73f;
 float Left=W*.96f-Width,Top=H*.95f-Height;
 if(PhoneRoot.IsValid()){
  const auto Frame=PhoneRoot->GetComponentTransform();
  FVector2D A,B;
  if(HUD->GetOwningPlayerController()->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(-.71,-5.8,9.2)),A,true)
   &&HUD->GetOwningPlayerController()->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(-.71,5.8,-9.2)),B,true)){
   Left=A.X;Top=A.Y;Width=B.X-A.X;Height=B.Y-A.Y;
  }
 }
 ScreenOrigin={Left,Top};ScreenSize={Width,Height};
 float MX,MY;
 const int Hover=HUD->GetOwningPlayerController()->GetMousePosition(MX,MY)?PhoneHit({MX,MY}):0;
 const FLinearColor Paper(.94f,.89f,.73f),Card(1,.97f,.85f),Ink(.018f,.075f,.075f);
 const FLinearColor Teal(.023f,.185f,.168f),Brass(.94f,.62f,.25f),Muted(.12f,.23f,.21f);
 auto Box=[&](float X,float Y,float DX,float DY,FLinearColor Color){
  HUD->DrawRect(Color,Left+Width*X,Top+Height*Y,Width*DX,Height*DY);
 };
 auto Type=[&](const FString& S,float X,float Y,float MaxWidth,float Size,FLinearColor Tint){
  float TW=0,TH=0;
  HUD->GetTextSize(S,TW,TH,Font,1.f);
  const float Scale=FMath::Min(Width*MaxWidth/FMath::Max(1.f,TW),Height*Size/FMath::Max(1.f,TH));
  HUD->DrawText(S,Tint,Left+Width*X,Top+Height*Y,Font,Scale);
 };
 Box(0,0,1,1,Paper);
 Box(0,0,1,.25f,Teal);
 Type(TEXT("Haliç  /  Tezgâh"),.06f,.025f,.88f,.056f,Card);
 Box(.06f,.102f,.88f,.004f,Brass);
 Type(TEXT("Kasa"),.06f,.121f,.44f,.035f,Paper);
 Type(TEXT("Vitrin"),.60f,.121f,.32f,.035f,Paper);
 Type(FString::Printf(TEXT("%d TL"),Cash),.06f,.162f,.48f,.064f,Card);
 Type(FString::Printf(TEXT("%d/%d simit"),Stock,Capacity()),.60f,.162f,.35f,.062f,Card);

 auto Center=[&](const FString& S,float X,float Y,float Span,float Size,FLinearColor Tint){
  float TW=0,TH=0;
  HUD->GetTextSize(S,TW,TH,Font,1.f);
  float Scale=FMath::Min(Width*Span/FMath::Max(1.f,TW),Height*Size/FMath::Max(1.f,TH));
  HUD->DrawText(S,Tint,Left+Width*X-TW*Scale*.5f,Top+Height*Y,Font,Scale);
 };
 if(Page==App::Home){
  const TCHAR* Names[]={TEXT("Sipariş"),TEXT("Geliştirme"),TEXT("Banka"),TEXT("Yorumlar"),TEXT("Hava durumu"),TEXT("Görevler"),TEXT("Fiyatlar"),TEXT("İşletme")};
  for(int I=0;I<8;I++){
   float X=.26f+.48f*(I%2),Y=.265f+.135f*(I/2);
   int Id=I<2?I+1:I+18;
   Box(X-.224f,Y,.448f,.121f,Hover==Id?Brass:Card);
   Box(X-.224f,Y,.014f,.121f,I<2?Brass:Teal);
   Center(Names[I],X,Y+.014f,.393f,.046f,Ink);
   FString Detail;
   switch(I){
    case 0:Detail=State==Job::Idle?TEXT("Tedarikçi"):State==Job::Waiting?TEXT("Kurye geldi"):TEXT("Kurye yolda");break;
    case 1:Detail=FString::Printf(TEXT("%d puan"),Goods.Points);break;
    case 2:Detail=FString::Printf(TEXT("%d TL"),Book.Bank);break;
    case 3:Detail=Book.Reviews?FString::Printf(TEXT("%.1f / 5"),double(Book.Stars)/Book.Reviews):TEXT("Henüz yok");break;
    case 4:Detail=FString::Printf(TEXT("%d °C"),Degrees(7+int(Elapsed/20)));break;
    case 5:Detail=FString::Printf(TEXT("%d / 3"),int(FMath::CountBits(uint32(Book.Claimed))));break;
    case 6:Detail=FString::Printf(TEXT("Simit %d TL"),Book.Price[0]);break;
    default:Detail=FString::Printf(TEXT("Kâr %d TL"),DailyProfit());break;
   }
   Center(Detail,X,Y+.065f,.395f,.037f,Muted);
  }
 }
 if(WriteFailed||ReadOnly)Center(TEXT("Kayıt yapılamadı"),.5f,.806f,.93f,.052f,Ink);
 else if(Clock<Until)Center(Notice,.5f,.806f,.93f,.052f,Ink);
 Box(0,.90f,1,.10f,Hover==3?Teal:Ink);
 if(Page!=App::Home){
  Box(0,.90f,.5f,.10f,Hover==4?Teal:Muted);
  Center(TEXT("< Geri"),.25f,.923f,.43f,.053f,Card);
 }
 Center(TEXT("P   Kapat"),Page==App::Home?.5f:.75f,.923f,.45f,.053f,Card);
}
