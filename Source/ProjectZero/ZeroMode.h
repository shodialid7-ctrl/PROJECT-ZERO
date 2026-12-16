#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Station.h"
#include "ZeroMode.generated.h"

UCLASS()
class AZeroMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 AZeroMode();
 virtual void RestartPlayer(AController* NewPlayer) override;
};

UCLASS()
class AZeroPawn : public APawn
{
 GENERATED_BODY()
public:
 AZeroPawn();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 zero::Station S;
 bool HasSave=false;
 FString Line() const;
private:
 UPROPERTY() class UCameraComponent* Eye;
 UPROPERTY() class USpotLightComponent* Torch;
 UPROPERTY() UStaticMesh* Cube;
 UPROPERTY() UMaterialInterface* Paint;
 UPROPERTY() USceneComponent* Shade;
 UPROPERTY() TArray<UActorComponent*> Pieces;
 float Pitch=0;
 double NextBeat=0;
 int Level=0,Stage=0,Pages=0;
 void Save();
 void Build();
 void Tone(float Hz,float Seconds,float Strength);
};
UCLASS()
class AZeroHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
