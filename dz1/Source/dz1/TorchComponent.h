#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "TorchComponent.generated.h"

UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class DZ1_API UTorchComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTorchComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    UFUNCTION() void Refill();
    void Toggle();
    void UpdateLight();
    bool Illuminates(AActor* Target) const;
    UPROPERTY(BlueprintReadOnly) float Fuel = 60.f;
    UPROPERTY(BlueprintReadOnly) bool bLit = true;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Light;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Tip;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Glow;
    UPROPERTY() TObjectPtr<class UInputMappingContext> Mapping;
    UPROPERTY() TObjectPtr<class UInputAction> Action;
};

UCLASS()
class DZ1_API ACampfire : public AActor
{
    GENERATED_BODY()
public:
    ACampfire();
    static bool IsSafe(const UObject* Context, const FVector& Position);
    UPROPERTY(VisibleAnywhere) TObjectPtr<class USphereComponent> Barrier;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UStaticMeshComponent> Fire;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UPointLightComponent> Light;
};
