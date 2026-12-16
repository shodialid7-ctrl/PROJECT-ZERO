#include "ZeroGameMode.h"
#include "ZeroLayout.h"
#include "ZeroStation.h"
#include "ZeroDoor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AZeroGameMode::BuildSector()
{
    using namespace Zero;
    const FLinearColor Steel(.17f,.23f,.25f), Rubber(.032f,.046f,.06f);
    const FLinearColor White(.63f,.71f,.68f), Orange(.87f,.29f,.025f), Teal(.055f,.53f,.5f);
    auto* Shell = GetWorld()->SpawnActor<AZeroStation>();
    auto Tint = [](UStaticMeshComponent* Mesh, FLinearColor Color)
    {
        if (auto* Material = Mesh->CreateDynamicMaterialInstance(0))
            Material->SetVectorParameterValue(TEXT("Color"), Color);
    };
    auto Box = [&](AZeroStation* Parent, FVector Offset, FVector Size, FLinearColor Color, bool Solid = false)
    {
        auto* Part = NewObject<UStaticMeshComponent>(Parent);
        Part->SetupAttachment(Parent->GetRootComponent());
        Part->SetStaticMesh(Cube);
        Part->SetRelativeLocation(Offset);
        Part->SetRelativeScale3D(Size / 100.);
        Part->SetCollisionProfileName(Solid ? TEXT("BlockAllDynamic") : TEXT("NoCollision"));
        if (Parent->Id)
        {
            // Instruments can be inspected but never obstruct a narrow route.
            Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Part->SetCollisionResponseToAllChannels(ECR_Ignore);
            Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        }
        Part->SetCastShadow(false);
        Part->SetCanEverAffectNavigation(false);
        Part->RegisterComponent();
        Tint(Part, Color);
        return Part;
    };
    auto Light = [&](AZeroStation* Parent, FVector Position, FLinearColor Color, float Power, float Radius)
    {
        auto* Lamp = NewObject<UPointLightComponent>(Parent);
        Lamp->SetupAttachment(Parent->GetRootComponent());
        Lamp->SetRelativeLocation(Position);
        Lamp->SetCastShadows(false);
        Lamp->SetLightColor(Color);
        Lamp->SetIntensity(Power);
        Lamp->SetAttenuationRadius(Radius);
        Lamp->RegisterComponent();
        return Lamp;
    };

    const FVector Centre((Width-1)*Tile/2, (Height-1)*Tile/2, 0);
    Box(Shell, Centre-FVector(0,0,10), FVector(Width*Tile,Height*Tile,20), Steel, true);
    Box(Shell, Centre+FVector(0,0,330), FVector(Width*Tile,Height*Tile,20), Rubber, true);
    for (int Y=0; Y<Height; ++Y)
    {
        for (int X=0; X<Width; ++X)
        {
            const char Id = Sector[Y][X];
            const FVector Base(X*Tile,Y*Tile,0);
            if (Id == '#')
            {
                Box(Shell, Base+FVector(0,0,160), FVector(Tile,Tile,320), Steel, true)->SetCastShadow(true);
                Box(Shell, Base+FVector(0,0,24), FVector(Tile+4,Tile+4,48), Rubber);
                Box(Shell, Base+FVector(0,0,182), FVector(Tile+2,Tile+2,9), X < 12 ? Teal : Orange);
                continue;
            }
            if (Y == 6)
            {
                for (int Side : {-1,1})
                    Box(Shell, Base+FVector(0,Side*70,.6), FVector(190,6,1), X < 12 ? Teal : Orange);
                if (X%2 == 1)
                {
                    Box(Shell, Base+FVector(0,0,304), FVector(18,200,32), Rubber);
                    Box(Shell, Base+FVector(0,0,287), FVector(14,116,3), White);
                }
            }
            if (Id == 'D')
            {
                Gate = GetWorld()->SpawnActor<AZeroDoor>(Base+FVector(0,0,160), FRotator::ZeroRotator);
                Gate->SectorGate = true;
                Gate->bRequiresKeycard = true;
                Gate->DoorMesh->SetStaticMesh(Cube);
                Gate->DoorMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
                Gate->SetActorScale3D(FVector(.26,2.02,3.2));
                Tint(Gate->DoorMesh, Orange);
                Box(Shell,Base+FVector(0,0,288),FVector(62,203,64),Rubber);
                for (int Side : {-1,1})
                    Box(Shell,Base+FVector(0,Side*94,128),FVector(55,14,256),Rubber);
                continue;
            }
            if (Id == 'R')
            {
                Box(Shell,Base+FVector(0,0,257),FVector(12,176,52),Rubber);
                for (int Side : {-1,1})
                {
                    auto* Sign = NewObject<UTextRenderComponent>(Shell);
                    Sign->SetupAttachment(Shell->GetRootComponent());
                    Sign->SetRelativeLocation(Base+FVector(Side*7,0,256));
                    Sign->SetRelativeRotation(FRotator(0, Side>0 ? 0 : 180, 0));
                    Sign->SetHorizontalAlignment(EHTA_Center);
                    Sign->SetVerticalAlignment(EVRTA_TextCenter);
                    Sign->SetWorldSize(24);
                    Sign->RegisterComponent();
                    Signs.Add(Sign);
                }
                ReturnLight = Light(Shell, Base+FVector(0,0,215), Teal, 900.f, 560.f);
            }
            if (Id=='H')
            {
                // Match the obstacle footprint used by the pathfinder.
                Box(Shell, Base+FVector(0,0,115), FVector(Tile,Tile,230), Rubber, true);
                Box(Shell, Base+FVector(0,0,158), FVector(Tile+2,Tile+2,12), Orange);
            }
            if (Id!='L' && Id!='N' && Id!='K' && Id!='F' && Id!='B' && Id!='b'
                && Id!='P' && Id!='G' && Id!='T' && Id!='X') continue;

            auto* Item = GetWorld()->SpawnActor<AZeroStation>(Base, FRotator::ZeroRotator);
            Item->Id = Id;
            Stations.Add(Item);
            const bool Console = Id=='P' || Id=='G' || Id=='T' || Id=='X';
            const FLinearColor Mark = (Id=='G' || Id=='F' || Id=='P') ? Orange : Teal;
            Box(Item,FVector(0,0,43),FVector(44,60,86),Rubber);
            Box(Item,FVector(0,0,88),FVector(62,74,6),Steel);
            Box(Item,FVector(0,0,79),FVector(47,63,9),Mark);
            if (Console)
            {
                Box(Item,FVector(0,0,125),FVector(44,67,67),Rubber);
                Box(Item,FVector(0,0,132),FVector(47,70,31),Mark);
                for (int I=-2; I<=2; ++I)
                    Box(Item,FVector(0,I*10,106),FVector(48,6,10),White);
                if (Id=='G')
                    for (int I=-2; I<=2; ++I)
                        Box(Item,FVector(0,I*14,54),FVector(92,9,94),Steel);
            }
            else if (Id=='N' || Id=='K')
            {
                Box(Item,FVector(0,0,95),Id=='N' ? FVector(37,49,5) : FVector(20,32,5),White);
                Box(Item,FVector(0,0,98),FVector(5,29,2),Mark);
            }
            else
            {
                Box(Item,FVector(0,0,105),FVector(20,22,28),Mark);
                Box(Item,FVector(0,0,123),Id=='L' ? FVector(32,32,12) : FVector(15,16,8),White);
            }
            Light(Item,FVector(-32,6,179),Mark,260.f,275.f);
        }
    }
    for (int X : {2,6,10,14,18,21})
        for (int Y : {2,6,10})
            Light(Shell, FVector(X*Tile,Y*Tile,230), X < 12 ? FLinearColor(.61f,.85f,1.f) :
                  FLinearColor(1.f,.48f,.31f), 2700.f, 875.f);

    Figure = GetWorld()->SpawnActor<AZeroStation>();
    Box(Figure,FVector(0,0,123),FVector(44,47,95),Rubber);
    Box(Figure,FVector(0,0,191),FVector(33,36,39),Rubber);
    for (int Side : {-1,1})
    {
        Box(Figure,FVector(0,Side*35,98),FVector(15,14,137),Rubber);
        Box(Figure,FVector(0,Side*16,41),FVector(18,15,82),Rubber);
        Box(Figure,FVector(0,Side*12,207),FVector(17,9,30),Rubber);
    }
    Box(Figure,FVector(0,0,188),FVector(37,41,5),Orange);
    Light(Figure,FVector(0,0,208),Orange,375.f,240.f);
}
