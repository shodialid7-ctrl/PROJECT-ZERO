#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZeroPlayer.generated.h"

class UCameraComponent;
class USpotLightComponent;

UCLASS()
class PROJECT_ZERO_API AZeroPlayer : public ACharacter
{
    GENERATED_BODY()
public:
    AZeroPlayer();
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PROJECT ZERO")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PROJECT ZERO")
    TObjectPtr<USpotLightComponent> Flashlight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PROJECT ZERO")
    float BatterySeconds = 180.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PROJECT ZERO")
    float InteractionDistance = 250.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PROJECT ZERO")
    bool bHasKeycard = false;

    UFUNCTION(BlueprintCallable, Category="PROJECT ZERO")
    void GiveKeycard() { bHasKeycard = true; }

protected:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StopSprint();
    void StartCrouch();
    void StopCrouch();
    void ToggleFlashlight();
    void Interact();
};
