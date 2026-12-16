#include "ZeroStation.h"
#include "ZeroGameMode.h"
#include "ZeroPlayer.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

AZeroStation::AZeroStation()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Anchor")));
}

void AZeroStation::Interact_Implementation(AActor* Interactor)
{
    if (Id && Cast<AZeroPlayer>(Interactor))
        if (auto* Game = GetWorld()->GetAuthGameMode<AZeroGameMode>()) Game->Use(Id);
}
