#pragma once
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionNoise.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "TorchComponent.h"
#include "NavModifierVolume.h"
#include "NavAreas/NavArea_Null.h"
#include "Engine/PostProcessVolume.h"

template<class T> T* Expression(UMaterial* M)
{
    T* E=NewObject<T>(M); M->GetExpressionCollection().AddExpression(E); return E;
}
UMaterial* NightMaterial(bool Ghost)
{
    const FString Name=Ghost?TEXT("M_Ghost"):TEXT("M_Fire");
    const FString Path=TEXT("/Game/Night/")+Name;
    if (FPackageName::DoesPackageExist(Path)) LoadPackage(nullptr,*Path,LOAD_None)->FullyLoad();
    auto* M=NewObject<UMaterial>(CreatePackage(*Path),*Name,RF_Public|RF_Standalone);
    M->SetShadingModel(MSM_Unlit); M->TwoSided=true; M->BlendMode=Ghost?BLEND_Translucent:BLEND_Opaque;
    auto* P=Expression<UMaterialExpressionScalarParameter>(M); P->ParameterName=Ghost?TEXT("Damage"):TEXT("Strength"); P->DefaultValue=Ghost?0:12;
    auto* Color=Expression<UMaterialExpressionCustom>(M); Color->OutputType=CMOT_Float3; Color->Inputs.Reset();
    Color->Code=Ghost?TEXT("return lerp(float3(0.08,0.65,1),float3(1,0.08,0.02),Value)*3;"):TEXT("return float3(1,0.24,0.025)*Value;");
    FCustomInput In; In.InputName=TEXT("Value"); In.Input.Connect(0,P); Color->Inputs.Add(In);
    M->GetEditorOnlyData()->EmissiveColor.Connect(0,Color);
    if (Ghost)
    {
        M->SetMaterialUsage(MATUSAGE_SkeletalMesh);
        auto* D=Expression<UMaterialExpressionScalarParameter>(M); D->ParameterName=TEXT("Dissolve");
        auto* N=Expression<UMaterialExpressionNoise>(M); N->Scale=.06f; N->OutputMin=0; N->OutputMax=1;
        auto* F=Expression<UMaterialExpressionFresnel>(M);
        auto* O=Expression<UMaterialExpressionCustom>(M); O->OutputType=CMOT_Float1; O->Inputs.Reset();
        O->Code=TEXT("return (0.25+0.65*Rim)*step(Dissolve,Noise)*(1-step(0.999,Dissolve));");
        for (auto Pair : { TPair<FName,UMaterialExpression*>(TEXT("Dissolve"),D), TPair<FName,UMaterialExpression*>(TEXT("Noise"),N), TPair<FName,UMaterialExpression*>(TEXT("Rim"),F) })
        { FCustomInput Input; Input.InputName=Pair.Key; Input.Input.Connect(0,Pair.Value); O->Inputs.Add(Input); }
        M->GetEditorOnlyData()->Opacity.Connect(0,O);
    }
    M->PostEditChange(); return M;
}

void NightLevel(UWorld* World, UMaterial* FireMaterial)
{
    for (TActorIterator<ADirectionalLight> It(World); It; ++It) { It->GetLightComponent()->SetIntensity(.025f); It->GetLightComponent()->SetLightColor(FLinearColor(.2f,.35f,1)); }
    for (TActorIterator<ASkyLight> It(World); It; ++It) It->GetLightComponent()->SetIntensity(.015f);
    auto* Exposure=World->SpawnActor<APostProcessVolume>(); Exposure->bUnbound=true;
    Exposure->Settings.bOverride_AutoExposureMethod=true; Exposure->Settings.AutoExposureMethod=AEM_Manual;
    Exposure->Settings.bOverride_AutoExposureBias=true; Exposure->Settings.AutoExposureBias=9;
    for (const FVector Location : { FVector(-3500,200,0), FVector(3200,2200,0), FVector(3200,-2200,0) })
    {
        auto* Fire=World->SpawnActor<ACampfire>(Location,FRotator::ZeroRotator); Fire->Fire->SetMaterial(0,FireMaterial);
        auto* Exclusion=World->SpawnActor<ANavModifierVolume>(Location,FRotator::ZeroRotator);
        Box(Exclusion,760,760,800); Exclusion->SetAreaClass(UNavArea_Null::StaticClass());
    }
    World->SpawnActor<AHomeworkAICharacter>(FVector(1500,1700,110),FRotator::ZeroRotator);
    World->SpawnActor<AHomeworkAICharacter>(FVector(1500,-1700,110),FRotator::ZeroRotator);
}

