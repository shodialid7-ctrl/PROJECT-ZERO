#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ZeroHUD.generated.h"

UCLASS()
class PROJECT_ZERO_API AZeroHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
