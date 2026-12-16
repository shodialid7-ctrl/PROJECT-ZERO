#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZeroPlayer.generated.h"

class UCameraComponent;
class USpotLightComponent;
class AZeroGameMode;

UCLASS()
class PROJECT_ZERO_API AZeroPlayer : public ACharacter
{
    GENERATED_BODY()
public:
    AZeroPlayer();
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    AActor* Target() const;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PROJECT ZERO")
    TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PROJECT ZERO")
    TObjectPtr<USpotLightComponent> Flashlight;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PROJECT ZERO")
    float InteractionDistance = 275.f;

private:
    AZeroGameMode* Game() const;
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void Look(float Value);
    void StartSprint();
    void StopSprint();
    void StartCrouch();
    void StopCrouch();
    void StartJump();
    void StopLeap();
    void Command(char Id);
    void Interact();
};
