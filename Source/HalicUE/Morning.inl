#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"

namespace Coast
{
static float Value(const TCHAR* Key,float Default){
 float V=Default;
 FParse::Value(FCommandLine::Get(),Key,V);
 return V;
}
static void Morning(UWorld* W){
 for(TActorIterator<AActor> It(W);It;++It){
  if(auto* Light=It->FindComponentByClass<UDirectionalLightComponent>()){
   Light->SetMobility(EComponentMobility::Movable);
   Light->SetWorldRotation(FRotator(Value(TEXT("SunPitch="),-36),Value(TEXT("SunYaw="),-48),0));
   Light->SetIntensity(Value(TEXT("SunLux="),9.f));
   Light->SetLightColor(FLinearColor(1.f,.91f,.79f));
   Light->SetLightSourceAngle(Value(TEXT("SunSize="),2.35f));
   Light->SetShadowAmount(Value(TEXT("ShadowWeight="),.92f));
   Light->SetShadowBias(.42f);
   Light->SetShadowSlopeBias(.55f);
   Light->SetCastShadows(true);
   Light->SetDynamicShadowDistanceMovableLight(17000);
   Light->SetDynamicShadowCascades(4);
  }
  if(auto* Sky=It->FindComponentByClass<USkyLightComponent>()){
   Sky->SetMobility(EComponentMobility::Movable);
   Sky->SetIntensity(Value(TEXT("SkyGain="),2.2f));
   Sky->SetRealTimeCapture(true);
  }
  if(auto* C=It->FindComponentByClass<UStaticMeshComponent>()){
   if(C->GetStaticMesh()&&C->GetStaticMesh()->GetName()==TEXT("Cam"))C->SetCastShadow(false);
  }
 }
 // Broad, shadowless bounce from warm stone and the open waterfront.
 auto Fill=[&](FRotator Rot,FLinearColor Tint,float Lux){
  auto* Owner=W->SpawnActor<AActor>();
  auto* L=NewObject<UDirectionalLightComponent>(Owner);
  Owner->SetRootComponent(L);
  L->SetMobility(EComponentMobility::Movable);
  L->SetAtmosphereSunLight(false);
  L->SetCastShadows(false);
  L->SetLightColor(Tint);
  L->SetIntensity(Lux);
  L->SetWorldRotation(Rot);
  L->SetSpecularScale(0.f);
  L->RegisterComponent();
 };
 Fill(FRotator(52,137,0),FLinearColor(1,.88f,.74f),Value(TEXT("Bounce="),1.12f));
 Fill(FRotator(-23,133,0),FLinearColor(.72f,.86f,1),Value(TEXT("Rim="),1.25f));
 auto* Volume=W->SpawnActor<APostProcessVolume>();
 Volume->bUnbound=true;
 Volume->Priority=100;
 auto& S=Volume->Settings;
 #define ADJUST(K,V) S.bOverride_##K=true; S.K=V
 const float EV=Value(TEXT("MorningEV="),0.95f);
 ADJUST(AutoExposureMinBrightness,EV);
 ADJUST(AutoExposureMaxBrightness,EV);
 ADJUST(AutoExposureBias,0.f);
 ADJUST(AmbientOcclusionIntensity,.85f);
 ADJUST(AmbientOcclusionRadiusInWS,true);
 ADJUST(AmbientOcclusionRadius,64.f);
 ADJUST(AmbientOcclusionPower,1.45f);
 ADJUST(AmbientOcclusionBias,1.25f);
 ADJUST(BloomIntensity,.115f);
 ADJUST(LensFlareIntensity,0.f);
 ADJUST(VignetteIntensity,.12f);
 ADJUST(MotionBlurAmount,0.f);
 ADJUST(LocalExposureHighlightContrastScale,.84f);
 ADJUST(LocalExposureShadowContrastScale,.9f);
 #undef ADJUST
 auto* Haze=W->SpawnActor<AExponentialHeightFog>()->FindComponentByClass<UExponentialHeightFogComponent>();
 Haze->SetMobility(EComponentMobility::Movable);
 Haze->SetVolumetricFog(false);
 Haze->SetFogDensity(Value(TEXT("Mist="),.012f));
 Haze->SetStartDistance(1800.f);
 Haze->SetFogHeightFalloff(.26f);
 Haze->SetFogMaxOpacity(.47f);
 Haze->SetFogInscatteringColor(FLinearColor(.46f,.67f,.88f));
}
static void Preview(UWorld* W,APlayerController* PC){
 static int Step=0;
 static double Since=0;
 double T=W->GetTimeSeconds();
 if(T-Since<3.0)return;
 Since=T;
 auto Shot=[](const TCHAR* Name){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);
 };
 switch(Step++){
 case 0: Shot(TEXT("Once.png"));break;
 case 1: Morning(W);break;
 case 2: Shot(TEXT("Sonra.png"));break;
 case 3: PC->SetControlRotation(FRotator(-5,102,0));break;
 case 4: Shot(TEXT("Kiyi.png"));break;
  case 5: PC->SetControlRotation(FRotator(-4,-30,0));break;
 case 6: Shot(TEXT("Sokak.png"));break;
 case 7: FPlatformMisc::RequestExit(false);break;
 }
}
}

