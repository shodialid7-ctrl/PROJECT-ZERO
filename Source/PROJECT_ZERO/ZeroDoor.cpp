#include "ZeroDoor.h"
#include "ZeroPlayer.h"
#include "Components/StaticMeshComponent.h"

AZeroDoor::AZeroDoor()
{
    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    SetRootComponent(DoorMesh);
}

void AZeroDoor::Interact_Implementation(AActor* Interactor)
{
    AZeroPlayer* Player = Cast<AZeroPlayer>(Interactor);
    if (bRequiresKeycard && (!Player || !Player->bHasKeycard)) return;
    bOpen = !bOpen;
    DoorMesh->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    DoorMesh->SetVisibility(!bOpen);
}
