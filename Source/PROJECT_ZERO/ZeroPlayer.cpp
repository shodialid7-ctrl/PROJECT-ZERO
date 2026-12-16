#include "ZeroPlayer.h"
#include "ZeroInteractable.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

AZeroPlayer::AZeroPlayer()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCharacterMovement()->MaxWalkSpeed = 320.f;
    GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
    bUseControllerRotationYaw = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
    Camera->bUsePawnControlRotation = true;
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
    Flashlight->SetupAttachment(Camera);
    Flashlight->SetIntensity(5500.f);
    Flashlight->SetAttenuationRadius(1600.f);
    Flashlight->SetOuterConeAngle(32.f);
    Flashlight->SetVisibility(false);
}

void AZeroPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Flashlight->IsVisible())
    {
        BatterySeconds = FMath::Max(0.f, BatterySeconds - DeltaSeconds);
        if (BatterySeconds <= 0.f) Flashlight->SetVisibility(false);
    }
}

void AZeroPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"), this, &AZeroPlayer::MoveForward);
    Input->BindAxis(TEXT("MoveRight"), this, &AZeroPlayer::MoveRight);
    Input->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
    Input->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);
    Input->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    Input->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &AZeroPlayer::StartSprint);
    Input->BindAction(TEXT("Sprint"), IE_Released, this, &AZeroPlayer::StopSprint);
    Input->BindAction(TEXT("Crouch"), IE_Pressed, this, &AZeroPlayer::StartCrouch);
    Input->BindAction(TEXT("Crouch"), IE_Released, this, &AZeroPlayer::StopCrouch);
    Input->BindAction(TEXT("Flashlight"), IE_Pressed, this, &AZeroPlayer::ToggleFlashlight);
    Input->BindAction(TEXT("Interact"), IE_Pressed, this, &AZeroPlayer::Interact);
}

void AZeroPlayer::MoveForward(float Value) { if (Controller) AddMovementInput(GetActorForwardVector(), Value); }
void AZeroPlayer::MoveRight(float Value) { if (Controller) AddMovementInput(GetActorRightVector(), Value); }
void AZeroPlayer::StartSprint() { GetCharacterMovement()->MaxWalkSpeed = 550.f; }
void AZeroPlayer::StopSprint() { GetCharacterMovement()->MaxWalkSpeed = 320.f; }
void AZeroPlayer::StartCrouch() { Crouch(); }
void AZeroPlayer::StopCrouch() { UnCrouch(); }
void AZeroPlayer::ToggleFlashlight() { if (BatterySeconds > 0.f) Flashlight->SetVisibility(!Flashlight->IsVisible()); }

void AZeroPlayer::Interact()
{
    if (!GetWorld()) return;
    const FVector Start = Camera->GetComponentLocation();
    const FVector End = Start + Camera->GetForwardVector() * InteractionDistance;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ZeroInteract), false, this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && Hit.GetActor())
    {
        AActor* Target = Hit.GetActor();
        if (Target->GetClass()->ImplementsInterface(UZeroInteractable::StaticClass()))
        {
            IZeroInteractable::Execute_Interact(Target, this);
        }
    }
}
