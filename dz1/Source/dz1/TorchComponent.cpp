#include "TorchComponent.h"
#include "HomeworkCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "UObject/ConstructorHelpers.h"

UTorchComponent::UTorchComponent() { PrimaryComponentTick.bCanEverTick = true; }
void UTorchComponent::BeginPlay()
{
    Super::BeginPlay();
    auto* Character = Cast<AHomeworkCharacter>(GetOwner());
    if (!Character) return;
    Character->OnInteractionTriggered.AddDynamic(this, &UTorchComponent::Refill);
    auto* Handle = NewObject<UStaticMeshComponent>(GetOwner());
    Handle->SetupAttachment(GetOwner()->GetRootComponent());
    Handle->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Handle->SetRelativeLocation(FVector(30,48,30)); Handle->SetRelativeScale3D(FVector(.08,.08,.6)); Handle->RegisterComponent();
    Tip = NewObject<UStaticMeshComponent>(GetOwner());
    Tip->SetupAttachment(GetOwner()->GetRootComponent());
    Tip->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    Tip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Tip->SetRelativeLocation(FVector(30,48,65)); Tip->SetRelativeScale3D(FVector(.17,.17,.28)); Tip->RegisterComponent();
    if (auto* Material = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/M_Fire.M_Fire")))
    { Glow = UMaterialInstanceDynamic::Create(Material,this); Tip->SetMaterial(0,Glow); }
    Light = NewObject<UPointLightComponent>(GetOwner());
    Light->SetupAttachment(GetOwner()->GetRootComponent()); Light->SetRelativeLocation(FVector(30,48,80));
    Light->SetLightColor(FLinearColor(1,.38,.08)); Light->SetCastShadows(true); Light->RegisterComponent();
    UpdateLight();
}
void UTorchComponent::Toggle() { bLit = !bLit && Fuel > 0; UpdateLight(); }
void UTorchComponent::UpdateLight()
{
    const float Ratio = FMath::Clamp(Fuel/60.f,0.f,1.f);
    if (Light) { Light->SetVisibility(bLit); Light->SetIntensity(5000.f*Ratio); Light->SetAttenuationRadius(250.f+650.f*Ratio); }
    if (Glow) Glow->SetScalarParameterValue(TEXT("Strength"), bLit ? 12.f*Ratio : 0.f);
}
void UTorchComponent::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    auto* Character = Cast<AHomeworkCharacter>(GetOwner());
    auto* PC = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
    if (!Action && PC && PC->IsLocalController())
        if (auto* Input = Cast<UEnhancedInputComponent>(Character->InputComponent))
            if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            {
                Mapping = NewObject<UInputMappingContext>(this); Action = NewObject<UInputAction>(this);
                Mapping->MapKey(Action,EKeys::F); Subsystem->AddMappingContext(Mapping,2);
                Input->BindAction(Action,ETriggerEvent::Started,this,&UTorchComponent::Toggle);
            }
    if (bLit) { Fuel = FMath::Max(0.f,Fuel-Delta); if (Fuel <= 0) bLit=false; UpdateLight(); }
    if (PC && GEngine) GEngine->AddOnScreenDebugMessage(830,0.f,FColor::Orange,
        FString::Printf(TEXT("F: Torch %s | Fuel %.0f/60 | E near fire: refill | Ghost: hold light nearby"),bLit?TEXT("ON"):TEXT("OFF"),Fuel));
}
void UTorchComponent::Refill()
{
    for (TActorIterator<ACampfire> It(GetWorld()); It; ++It)
        if (FVector::Dist2D(GetOwner()->GetActorLocation(),It->GetActorLocation()) < 280.f)
        { Fuel=60.f; UpdateLight(); return; }
}
bool UTorchComponent::Illuminates(AActor* Target) const
{
    if (!bLit || !Light || !Target || FVector::Dist(Light->GetComponentLocation(),Target->GetActorLocation()) > Light->AttenuationRadius*.8f) return false;
    FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(GetOwner()); Params.AddIgnoredActor(Target);
    return !GetWorld()->LineTraceSingleByChannel(Hit,Light->GetComponentLocation(),Target->GetActorLocation(),ECC_Visibility,Params);
}
ACampfire::ACampfire()
{
    Barrier=CreateDefaultSubobject<USphereComponent>(TEXT("SafeZone")); SetRootComponent(Barrier); Barrier->InitSphereRadius(320);
    Barrier->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Barrier->SetCollisionResponseToAllChannels(ECR_Ignore);
    Barrier->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block); Barrier->SetCanEverAffectNavigation(false);
    Fire=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fire")); Fire->SetupAttachment(Barrier);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
    Fire->SetStaticMesh(Mesh.Object); Fire->SetRelativeScale3D(FVector(.8,.8,1.4)); Fire->SetRelativeLocation(FVector(0,0,70));
    Fire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight")); Light->SetupAttachment(Barrier);
    Light->SetRelativeLocation(FVector(0,0,160)); Light->SetIntensity(7000); Light->SetAttenuationRadius(850); Light->SetLightColor(FLinearColor(1,.35,.06));
}
bool ACampfire::IsSafe(const UObject* Context,const FVector& Position)
{
    for (TActorIterator<ACampfire> It(Context->GetWorld()); It; ++It)
        if (FVector::DistSquared2D(Position,It->GetActorLocation()) < FMath::Square(360.f)) return true;
    return false;
}
