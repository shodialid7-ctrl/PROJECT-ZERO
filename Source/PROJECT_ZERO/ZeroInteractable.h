#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ZeroInteractable.generated.h"

UINTERFACE(BlueprintType)
class UZeroInteractable : public UInterface
{
    GENERATED_BODY()
};

class PROJECT_ZERO_API IZeroInteractable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="PROJECT ZERO")
    void Interact(AActor* Interactor);
};
