#include "ZeroPlayer.h"
#include "ZeroInteractable.h"
#include "ZeroGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

AZeroPlayer::AZeroPlayer()
{
    auto* Move = GetCharacterMovement();
    Move->MaxWalkSpeed = 300.f;
    Move->MaxWalkSpeedCrouched = 140.f;
    Move->GetNavAgentPropertiesRef().bCanCrouch = true;
    bUseControllerRotationYaw = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 65));
    Camera->bUsePawnControlRotation = true;
    Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
    Flashlight->SetupAttachment(Camera);
    Flashlight->SetIntensity(2200.f);
    Flashlight->SetAttenuationRadius(1400.f);
    Flashlight->SetOuterConeAngle(32.f);
    Flashlight->SetCastShadows(true);
    Flashlight->SetVisibility(false);
}

AZeroGameMode* AZeroPlayer::Game() const { return GetWorld()->GetAuthGameMode<AZeroGameMode>(); }

void AZeroPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"), this, &AZeroPlayer::MoveForward);
    Input->BindAxis(TEXT("MoveRight"), this, &AZeroPlayer::MoveRight);
    Input->BindAxis(TEXT("Turn"), this, &AZeroPlayer::Turn);
    Input->BindAxis(TEXT("LookUp"), this, &AZeroPlayer::Look);
    Input->BindAction(TEXT("Jump"), IE_Pressed, this, &AZeroPlayer::StartJump);
    Input->BindAction(TEXT("Jump"), IE_Released, this, &AZeroPlayer::StopLeap);
    Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &AZeroPlayer::StartSprint);
    Input->BindAction(TEXT("Sprint"), IE_Released, this, &AZeroPlayer::StopSprint);
    Input->BindAction(TEXT("Crouch"), IE_Pressed, this, &AZeroPlayer::StartCrouch);
    Input->BindAction(TEXT("Crouch"), IE_Released, this, &AZeroPlayer::StopCrouch);
    Input->BindAction(TEXT("Interact"), IE_Pressed, this, &AZeroPlayer::Interact);
    using FCommand = TDelegate<void(char)>;
    auto Bind = [this, Input](const TCHAR* Name, char Id)
    {
        Input->BindAction<FCommand>(FName(Name), IE_Pressed, this, &AZeroPlayer::Command, Id);
    };
    Bind(TEXT("Flashlight"), 'F');
    Bind(TEXT("Replace"), 'R');
    Bind(TEXT("Journal"), 'J');
    Bind(TEXT("Menu"), 'P');
    Bind(TEXT("Accept"), 'Y');
    Bind(TEXT("NewRun"), 'N');
    Bind(TEXT("Language"), 'L');
    Bind(TEXT("Reduced"), 'V');
    Bind(TEXT("LargeText"), 'T');
    Bind(TEXT("Sound"), 'M');
    Bind(TEXT("View"), 'O');
    Bind(TEXT("Sensitivity"), 'I');
    Bind(TEXT("Graphics"), 'G');
    Bind(TEXT("QuitGame"), 'Q');
}

void AZeroPlayer::MoveForward(float Value) { if (Game() && Game()->Playing()) AddMovementInput(GetActorForwardVector(), Value); }
void AZeroPlayer::MoveRight(float Value) { if (Game() && Game()->Playing()) AddMovementInput(GetActorRightVector(), Value); }
void AZeroPlayer::Turn(float Value) { if (Game() && Game()->Playing()) AddControllerYawInput(Value * Game()->Sensitivity); }
void AZeroPlayer::Look(float Value) { if (Game() && Game()->Playing()) AddControllerPitchInput(Value * Game()->Sensitivity); }
void AZeroPlayer::StartSprint() { if (Game() && Game()->Playing()) GetCharacterMovement()->MaxWalkSpeed = 490.f; }
void AZeroPlayer::StopSprint() { GetCharacterMovement()->MaxWalkSpeed = 300.f; }
void AZeroPlayer::StartCrouch() { if (Game() && Game()->Playing()) Crouch(); }
void AZeroPlayer::StopCrouch() { UnCrouch(); }
void AZeroPlayer::StartJump() { if (Game() && Game()->Playing()) Jump(); }
void AZeroPlayer::StopLeap() { StopJumping(); }
void AZeroPlayer::Command(char Id) { if (Game()) Game()->Command(Id); }

AActor* AZeroPlayer::Target() const
{
    FHitResult Hit;
    const FVector Start = Camera->GetComponentLocation();
    const FVector End = Start + Camera->GetForwardVector() * InteractionDistance;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ZeroInteract), false, this);
    GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
    return Hit.GetActor();
}

void AZeroPlayer::Interact()
{
    if (!Game() || !Game()->Playing()) return;
    AActor* Object = Target();
    if (Object && Object->GetClass()->ImplementsInterface(UZeroInteractable::StaticClass()))
        IZeroInteractable::Execute_Interact(Object, this);
}
