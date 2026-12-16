#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZeroInteractable.h"
#include "ZeroStation.generated.h"

UCLASS()
class PROJECT_ZERO_API AZeroStation : public AActor, public IZeroInteractable
{
    GENERATED_BODY()
public:
    AZeroStation();
    char Id = 0;
    virtual void Interact_Implementation(AActor* Interactor) override;
};
