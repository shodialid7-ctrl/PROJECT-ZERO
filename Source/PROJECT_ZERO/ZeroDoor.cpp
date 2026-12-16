#include "ZeroDoor.h"
#include "ZeroPlayer.h"
#include "ZeroGameMode.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"

AZeroDoor::AZeroDoor()
{
    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    SetRootComponent(DoorMesh);
}

void AZeroDoor::ApplyOpen(bool Open)
{
    bOpen = Open;
    DoorMesh->SetCollisionEnabled(Open ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    DoorMesh->SetVisibility(!Open);
}

void AZeroDoor::Interact_Implementation(AActor* Interactor)
{
    auto* Player = Cast<AZeroPlayer>(Interactor);
    if (!Player) return;
    auto* Game = GetWorld()->GetAuthGameMode<AZeroGameMode>();
    if (!Game) return;
    if (SectorGate) Game->Use('D');
    else if (!bRequiresKeycard || Game->Session.Has(Zero::Run::Card)) ApplyOpen(true);
}
