FString Draft,ShownName;
int ShownFlags=-1;
TWeakObjectPtr<AActor> CafeActor;
static bool AtCafe(FVector2D P){
 return P.X>=-4010&&P.X<=-3410&&FMath::Abs(P.Y-Bakery)<180;
}
static int CafePrice(int I){
 constexpr int Prices[]={1200,120,100,150,240,350};
 return Prices[I];
}
void CafeClick(int Id){
 if(LocalSlot||Closed||AtTitle||!PhoneOpen)return;
 auto* PC=World->GetFirstPlayerController();
 if(!PC||!PC->GetPawn()||!AtCafe(XY(PC->GetPawn())))return;
 if(Page==App::CafeMenu){
  if(Id==96&&Cafe.Flags){Draft=Cafe.Name;Page=App::CafeName;Until=0;return;}
  if(Id<90||Id>95)return;
  const int I=Id-90,Price=CafePrice(I);
  if(Cafe.Flags&(1<<I))return;
  if(I&&!Cafe.Flags)return Say(TEXT("Önce dükkânı satın al"));
  if(Cash<Price)return Say(TEXT("Kasada yeterli nakit yok"));
  Cash-=Price;Firm.Investment+=Price;Cafe.Flags|=1<<I;
  if(!I)FCString::Strcpy(Cafe.Name,TEXT("HALİÇ SİMİT"));
 }else if(Page==App::CafeName&&Cafe.Flags){
  if(Id==144){Draft=Draft.LeftChop(1);return;}
  if(Id==145){Draft.Empty();return;}
  if(Id!=146){
   const auto Keys=Cafe.Letters();
   if(Keys.IsValidIndex(Id-100)&&Draft.Len()<16)Draft+=Keys[Id-100];
   return;
  }
  Draft.TrimStartAndEndInline();
  if(Draft.IsEmpty())return Say(TEXT("Bir isim seç"));
  FCString::Strcpy(Cafe.Name,*Draft);Page=App::CafeMenu;
 }else return;
 SyncCafe();Save();Say(Id==146?TEXT("Tabela güncellendi"):TEXT("Satın alındı"));
}
void SyncCafe(){
 if(ShownFlags==Cafe.Flags&&ShownName==Cafe.Name)return;
 if(CafeActor.IsValid())CafeActor->Destroy();
 auto* A=World->SpawnActor<AActor>();CafeActor=A;
 ShownFlags=Cafe.Flags;ShownName=Cafe.Name;
 auto* Root=NewObject<USceneComponent>(A);A->SetRootComponent(Root);Root->RegisterComponent();
 A->SetActorLocation(FVector(-3850,Bakery,180));
 PropMesh M;
 const FColor Wood(134,74,41),Oak(199,135,76),Gold(247,184,79),Ink(27,48,52),Green(20,110,96),Red(164,39,44),White(255,238,200),Steel(170,189,193);
 auto B=[&](double X,double Y,double Z,double W,double D,double H,FColor C){M.Block({X,Y,Z},{W,D,H},C);};
 auto Barrier=[&](double X,double Y,double W,double D){
  auto* Box=ServingStation::Part<UBoxComponent>(A);
  Box->SetRelativeLocation({X,Y,50});Box->SetBoxExtent({W/2,D/2,50});
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
  Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 };
 auto Label3D=[&](double X,double Y,double Z,double Size,FString Value){
  auto* Text=ServingStation::Part<UTextRenderComponent>(A);
  Text->SetRelativeLocationAndRotation({X,Y,Z},FRotator(0,180,0));
  Text->SetHorizontalAlignment(EHTA_Center);Text->SetVerticalAlignment(EVRTA_TextCenter);
  Text->SetWorldSize(Size);Text->SetText(FText::FromString(Value));
 };
 // The world font lacks dotted I, soft G and S with cedilla.
 auto Sign=[&](double X,double Y,double Z,double Size,FString Value){
  if(!Value.Contains(TEXT("İ"),ESearchCase::CaseSensitive)&&!Value.Contains(TEXT("Ğ"))&&!Value.Contains(TEXT("Ş"))){
   Label3D(X,Y,Z,Size,Value);return;
  }
  for(int I=0;I<Value.Len();I++){
   auto C=Value[I];
   double U=Y+(I-.5*(Value.Len()-1))*Size*.72;
   TCHAR Base=C==TEXT('İ')?TCHAR('I'):C==TEXT('Ş')?TCHAR('S'):C==TEXT('Ğ')?TCHAR('G'):C;
   if(C!=' ')Label3D(X,U,Z,Size,FString::Chr(Base));
   auto Mark=[&](double Offset,double Height,double Width){
    B(X-.3,U+Offset*Size,Z+Size*Height,1,Size*Width,Size*.074,White);
   };
   if(C==TEXT('İ'))Mark(0,.45,.1);
   if(C==TEXT('Ş')){Mark(0,-.36,.09);Mark(-.04,-.42,.16);}
   if(C==TEXT('Ğ')){Mark(0,.42,.23);for(double K:{-.14,.14})Mark(K,.47,.07);}
  }
 };
 B(-32,0,301,10,755,66,Gold);B(-38,0,301,4,746,59,Cafe.Flags?Green:Red);
 Sign(-41,0,301,41,Cafe.Flags?ShownName:FString(TEXT("SATILIK  /  1200 TL")));
 B(-31,358,70,34,78,140,Ink);B(-49,358,105,4,70,48,Green);
 B(-49,358,67,5,57,7,Gold);Sign(-52,358,107,13,TEXT("SİPARİŞ"));Barrier(-31,358,35,78);
 if(!Cafe.Flags){
  B(-18,-275,137,6,210,98,White);B(-22,-275,137,4,201,90,Red);
  Sign(-25,-275,154,33,TEXT("SATILIK"));Sign(-25,-275,117,23,TEXT("1200 TL"));
 }else{
  B(538,0,47,96,700,94,Wood);Barrier(550,0,128,700);
  B(538,0,97,106,712,7,White);
  for(int Y=-332;Y<=332;Y+=16)B(488,Y,46,6,7,86,Oak);
  B(484,0,49,5,186,47,Green);Sign(480,0,49,15,ShownName);
  B(515,0,105,38,56,9,Ink);B(530,0,123,7,53,32,Ink);B(526,0,123,2,46,26,Green);
  for(double S:{-1.,1.}){
   double Y=S*300;
   if(Cafe.Flags&2){
    B(224,Y,76,109,106,7,Wood);B(224,Y,72,106,102,3,Gold);
    B(224,Y,36,15,15,72,Ink);B(224,Y,3,63,63,6,Ink);
    B(224,Y,86,14,14,14,White);B(224,Y,97,8,8,14,Green);Barrier(224,Y,109,106);
   }
   if(Cafe.Flags&4)for(double K:{-1.,1.}){
    double X=224+92*K;
    B(X,Y,45,46,47,9,Green);B(X+20*K,Y,71,6,47,49,Wood);B(X+16*K,Y,79,4,41,22,Green);
    for(double I:{-18.,18.})for(double J:{-18.,18.})B(X+I,Y+J,21,5,5,42,Wood);
    Barrier(X,Y,46,47);
   }
   if(Cafe.Flags&8){
    B(420,S*412,25,47,47,50,Red);B(420,S*412,47,53,53,8,Gold);
    for(int J=-2;J<=2;J++)B(420+J*8,S*412,75,10,22,104-22*FMath::Abs(J),J%2?Green:FColor(76,146,66));
    Barrier(420,S*412,54,54);
    B(595,S*226,189,8,143,107,Gold);B(590,S*226,189,4,132,95,Green);
    B(586,S*226+24,207,5,26,26,Gold);
    for(int J=-2;J<=2;J++)B(585,S*226+J*24,162,6,21,39-J*8,White);
   }
  }
  if(Cafe.Flags&16){
   B(540,-170,106,58,95,11,Ink);B(546,-170,142,45,80,64,Steel);
   B(546,-170,175,49,83,6,Red);B(521,-170,159,6,71,16,Red);
   for(int Y:{-191,-149}){
    B(514,Y,139,26,7,7,Gold);B(504,Y,134,6,6,11,Ink);
    B(505,Y,118,10,10,13,White);B(505,Y,124,9,9,2,Wood);
    B(548,Y,188,22,30,21,Ink);B(548,Y,199,25,33,5,Gold);
   }
   Sign(517,-170,159,12,TEXT("ÇAY"));
  }
  if(Cafe.Flags&32){
   B(536,170,108,66,89,14,Red);B(536,170,117,65,87,6,Ink);
   for(int Y:{150,190}){B(521,Y,123,29,33,7,Oak);B(521,Y,123,30,34,2,Gold);}
   B(565,170,145,8,85,54,Steel);
   for(int Y=132;Y<211;Y+=6)B(560,Y,145,5,3,49,Ink);
   B(553,170,174,22,91,6,Ink);Sign(500,170,108,11,TEXT("TOST"));
  }
 }
 M.Build(ServingStation::Part<UProceduralMeshComponent>(A),Station.Bag->GetMaterial(0));
 auto* Lamp=NewObject<UPointLightComponent>(A);Lamp->SetupAttachment(Root);Lamp->RegisterComponent();
 Lamp->SetRelativeLocation({315,0,205});Lamp->SetAttenuationRadius(580);Lamp->SetCastShadows(false);
 Lamp->SetIntensity(3700);Lamp->SetLightColor(FLinearColor(1,.88,.69));
}
