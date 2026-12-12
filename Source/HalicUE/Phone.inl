// Shop's camera-mounted handset and the two extensions to the existing display.
int CartLevel=0,UpgradeSpend=0;
bool PhoneOpen=false;
TWeakObjectPtr<USceneComponent> PhoneRoot;
TWeakObjectPtr<UStaticMeshComponent> DisplayRails[2];

int ServiceRadius()const{return 58+24*CartLevel;}
int UpgradePrice()const{return 120*(CartLevel+1);}

void UpdateDisplay(){
 for(int i=0;i<2;++i)
  if(DisplayRails[i].IsValid())DisplayRails[i]->SetVisibility(i<CartLevel);
}
void UpgradeCart(){
 if(CartLevel>=2)return Say(TEXT("Vitrin en geniş halinde"));
 const int Price=UpgradePrice();
 if(Cash<Price)return Say(TEXT("Yükseltme için bakiye yetersiz"));
 if(Cash-Price+(Stocking?24:Stock)*15<240&&(State==Job::Idle||State==Job::Returning))
  return Say(TEXT("Yeni sipariş için 240 TL ayır"));
 Cash-=Price;
 UpgradeSpend+=Price;
 ++CartLevel;
 UpdateDisplay();
 Say(TEXT("Vitrin genişletildi"));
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
 const FLinearColor Graphite(.028f,.045f,.052f),Copper(.64f,.27f,.08f);
 Part(Root,FVector(0,0,0),FVector(.85,13,22),Graphite);
 Part(Root,FVector(-.45,0,0),FVector(.12,12.3,21.1),Copper);
 Part(Root,FVector(-.55,0,0),FVector(.14,11.9,20.6),FLinearColor(.014f,.041f,.044f));
 Part(Root,FVector(-.65,0,9.6),FVector(.1,2.4,.18),Graphite);
 Part(Root,FVector(-.65,0,-9.7),FVector(.1,2.6,.12),Copper);
 Part(Root,FVector(0,6.58,4),FVector(.45,.25,2.3),Copper);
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
void SetPhone(bool Open){
 PhoneOpen=Open;
 if(PhoneRoot.IsValid())PhoneRoot->SetVisibility(Open,true);
}
void DrawPhone(AHUD* HUD,UFont* Font,float W,float H){
 float Width=FMath::Min(W*.78f,H*.49f),Height=Width*1.73f;
 float Left=(W-Width)/2,Top=(H-Height)/2;
 if(PhoneRoot.IsValid()){
  const auto Frame=PhoneRoot->GetComponentTransform();
  FVector2D A,B;
  if(HUD->GetOwningPlayerController()->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(-.65,-5.8,9.2)),A,true)
   &&HUD->GetOwningPlayerController()->ProjectWorldLocationToScreen(Frame.TransformPosition(FVector(-.65,5.8,-9.2)),B,true)){
   Left=A.X;Top=A.Y;Width=B.X-A.X;Height=B.Y-A.Y;
  }
 }
 const FLinearColor Ink(.012f,.045f,.05f),Cream(1,.94f,.78f),Mint(.52f,.92f,.77f),Gold(1,.66f,.25f);
 HUD->DrawRect(Ink,Left,Top,Width,Height);
 auto Line=[&](const FString& S,float Y,float Size,FLinearColor Tint){
  float TW=0,TH=0;
  HUD->GetTextSize(S,TW,TH,Font,1.f);
  float Scale=FMath::Min(Width*.88f/FMath::Max(1.f,TW),Height*Size/FMath::Max(1.f,TH));
  HUD->DrawText(S,Tint,Left+Width*.06f,Top+Height*Y,Font,Scale);
 };
 Line(TEXT("Tezgâh telefonu"),.04f,.07f,Cream);
 Line(FString::Printf(TEXT("%d TL   /   %d simit"),Cash,Stock),.135f,.052f,Mint);
 Line(TEXT("1   Pastaneden sipariş"),.25f,.064f,Gold);
 Line(TEXT("24 simit   ·   240 TL"),.33f,.048f,Cream);
 Line(State==Job::Outbound?TEXT("Kurye yolda"):State==Job::Waiting?TEXT("Tezgâhta teslim al"):
  Stocking?TEXT("Koliyi vitrine diz"):State==Job::Returning?TEXT("Kurye dönüyor"):Stock?TEXT("Vitrin boşalınca sipariş ver"):TEXT("Siparişe hazır"),.397f,.045f,Mint);
 Line(TEXT("2   Vitrini genişlet"),.52f,.065f,Gold);
 Line(FString::Printf(TEXT("Kademe %d/2   ·   %d cm"),CartLevel,ServiceRadius()),.60f,.048f,Cream);
 Line(CartLevel==2?FString(TEXT("En geniş servis alanı")):FString::Printf(TEXT("%d TL   ·   +24 cm servis alanı"),UpgradePrice()),.663f,.048f,Mint);
 if(WriteFailed||ReadOnly)Line(TEXT("Kayıt yapılamadı"),.78f,.05f,Gold);
 else if(Clock<Until)Line(Notice,.78f,.05f,Cream);
 Line(TEXT("P   Telefonu kapat"),.90f,.048f,Mint);
}
