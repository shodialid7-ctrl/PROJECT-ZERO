#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SaveGame.h"
#include "ZeroRun.h"
#include "ZeroEcho.h"
#include "ZeroGameMode.generated.h"

class UStaticMesh;
class UPointLightComponent;
class AZeroPlayer;
class AZeroStation;
class AZeroDoor;
class UTextRenderComponent;

UCLASS()
class PROJECT_ZERO_API UZeroSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Version = 0;
    UPROPERTY() int32 Bits = 0;
    UPROPERTY() float Charge = 0;
    UPROPERTY() int32 Sequence = 0;
};

enum class EZeroScreen { Start, Play, Pause, Journal, Caught, End };

UCLASS()
class PROJECT_ZERO_API AZeroGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AZeroGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void RestartPlayer(AController* NewPlayer) override;

    bool Playing() const { return Screen == EZeroScreen::Play; }
    void Use(char Id);
    void Command(char Id);
    FString Tr(const TCHAR* Ru, const TCHAR* En) const { return English ? En : Ru; }
    FString Label(char Id) const;

    EZeroScreen Screen = EZeroScreen::Start;
    Zero::Run Session;
    Zero::Echo Enemy;
    bool CanLoad = false;
    bool English = false;
    bool Reduced = false;
    bool Large = false;
    bool Muted = false;
    int32 FieldOfView = 90;
    float Sensitivity = 1.f;
    int32 GraphicsQuality = INDEX_NONE;
    int32 RenderPercent() const { return GraphicsQuality == 0 ? 75 : GraphicsQuality == 1 ? 85 : 100; }
    int32 FrameLimit() const { return GraphicsQuality == 0 ? 30 : 60; }
    FString Message;
    float MessageTime = 0.f;
    float AlertTime = 0.f;
    bool Loud = false;
    bool SaveFailed = false;
    bool InvalidSave = false;
    char Focus = 0;
    char JournalPage = 0;

private:
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<AZeroDoor> Gate;
    UPROPERTY() TObjectPtr<AZeroStation> Figure;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Signs;
    UPROPERTY() TArray<TObjectPtr<AZeroStation>> Stations;
    UPROPERTY() TObjectPtr<UPointLightComponent> ReturnLight;

    Zero::Run Snapshot;
    int32 Sequence = 0;
    bool Awake = false;
    float EnemyBeat = 0.f;
    float Footstep = 0.f;
    void SetScreen(EZeroScreen Next);
    void BuildSector();
    void Sync();
    void StartRun(bool Resume);
    void Checkpoint();
    void LoadCheckpoint();
    void Settings(bool Write);
    void ApplyGraphics(int32 Level, bool Save);
    void Result(Zero::EResult Feedback);
    void Sense(AZeroPlayer* Player, float Dt);
    void Pulse(float Pitch, FVector Position, float Volume = .5f);
};
