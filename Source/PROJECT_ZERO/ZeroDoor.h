#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZeroInteractable.h"
#include "ZeroDoor.generated.h"

class UStaticMeshComponent;

UCLASS()
class PROJECT_ZERO_API AZeroDoor : public AActor, public IZeroInteractable
{
    GENERATED_BODY()
public:
    AZeroDoor();
    bool SectorGate = false;
    void ApplyOpen(bool Open);
    virtual void Interact_Implementation(AActor* Interactor) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PROJECT ZERO")
    bool bRequiresKeycard = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PROJECT ZERO")
    bool bOpen = false;
};
