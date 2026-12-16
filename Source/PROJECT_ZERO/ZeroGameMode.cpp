#include "ZeroGameMode.h"
#include "ZeroDoor.h"
#include "ZeroHUD.h"
#include "ZeroLayout.h"
#include "ZeroStation.h"
#include "ZeroPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
FVector SpawnAt(char Id)
{
    const auto Cell = Zero::Find(Id);
    return FVector(Cell.X * Zero::Tile, Cell.Y * Zero::Tile, 100);
}

FString Slot(int32 Number)
{
    return Number % 2 ? TEXT("ZeroSectorA") : TEXT("ZeroSectorB");
}
}

AZeroGameMode::AZeroGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = AZeroPlayer::StaticClass();
    HUDClass = AZeroHUD::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Basic(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Cube = Basic.Object;
}

void AZeroGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    if (!Cube)
    {
        ErrorMessage = TEXT("PROJECT ZERO: missing /Engine/BasicShapes/Cube");
        return;
    }
    GetWorld()->SpawnActor<APlayerStart>(SpawnAt('S'), FRotator::ZeroRotator);
}

void AZeroGameMode::RestartPlayer(AController* NewPlayer)
{
    RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, SpawnAt('S')));
}

void AZeroGameMode::StartPlay()
{
    BuildSector();
    Settings(false);
    LoadCheckpoint();
    Sync();
    Super::StartPlay();
    SetScreen(EZeroScreen::Start);
}

void AZeroGameMode::Settings(bool Write)
{
    if (!GConfig) return;
    const TCHAR* Section = TEXT("Zero.Accessibility");
    auto Flag = [&](const TCHAR* Key, bool& Value)
    {
        if (Write) GConfig->SetBool(Section, Key, Value, GGameUserSettingsIni);
        else GConfig->GetBool(Section, Key, Value, GGameUserSettingsIni);
    };
    Flag(TEXT("English"), English);
    Flag(TEXT("Reduced"), Reduced);
    Flag(TEXT("LargeText"), Large);
    Flag(TEXT("Muted"), Muted);
    if (Write)
    {
        GConfig->SetInt(Section, TEXT("FOV"), FieldOfView, GGameUserSettingsIni);
        GConfig->SetFloat(Section, TEXT("Sensitivity"), Sensitivity, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    else
    {
        GConfig->GetInt(Section, TEXT("FOV"), FieldOfView, GGameUserSettingsIni);
        GConfig->GetFloat(Section, TEXT("Sensitivity"), Sensitivity, GGameUserSettingsIni);
        FieldOfView = FMath::Clamp(FieldOfView, 75, 105);
        if (!Zero::Finite(Sensitivity) || Sensitivity < .5f || Sensitivity > 2.f) Sensitivity = 1.f;
        int32 Level = 0;
        GConfig->GetInt(TEXT("Zero.Graphics"), TEXT("Preset"), Level, GGameUserSettingsIni);
        ApplyGraphics(Level, false);
    }
}

void AZeroGameMode::ApplyGraphics(int32 Level, bool Save)
{
    // In PIE scalability and the frame cap belong to the editor process.
    if (GIsEditor || IsRunningDedicatedServer() || !GConfig) return;
    auto* Video = UGameUserSettings::GetGameUserSettings();
    if (!Video) return;
    GraphicsQuality = Level >= 0 && Level <= 2 ? Level : 0;
    // Overall quality sets shadows, textures, reflections and post-processing.
    // Set the render scale last, since the overall preset also sets a scale.
    Video->SetOverallScalabilityLevel(GraphicsQuality);
    Video->SetDynamicResolutionEnabled(false);
    Video->SetResolutionScaleValueEx(static_cast<float>(RenderPercent()));
    Video->SetFrameRateLimit(static_cast<float>(FrameLimit()));
    Video->ApplyNonResolutionSettings();
    if (Save)
    {
        GConfig->SetInt(TEXT("Zero.Graphics"), TEXT("Preset"), GraphicsQuality, GGameUserSettingsIni);
        Video->SaveSettings();
        GConfig->Flush(false, GGameUserSettingsIni);
    }
}

void AZeroGameMode::LoadCheckpoint()
{
    for (int Index = 0; Index < 2; ++Index)
    {
        if (!UGameplayStatics::DoesSaveGameExist(Slot(Index), 0)) continue;
        auto* Data = Cast<UZeroSave>(UGameplayStatics::LoadGameFromSlot(Slot(Index), 0));
        Zero::Run Candidate;
        if (!Data || Data->Sequence <= 0 || Data->Sequence % 2 != Index ||
            !Candidate.Restore(Data->Version, Data->Bits, Data->Charge))
        {
            InvalidSave = true;
            continue;
        }
        if (Data->Sequence > Sequence)
        {
            Sequence = Data->Sequence;
            Snapshot = Candidate;
            CanLoad = true;
        }
    }
}

void AZeroGameMode::Checkpoint()
{
    Snapshot = Session;
    Snapshot.Lit = false;
    CanLoad = true;
    SaveFailed = true;
    if (Sequence == MAX_int32) return;
    auto* Data = NewObject<UZeroSave>();
    Data->Version = 1;
    Data->Bits = Snapshot.Flags;
    Data->Charge = Snapshot.Charge;
    Data->Sequence = Sequence + 1;
    if (UGameplayStatics::SaveGameToSlot(Data, Slot(Data->Sequence), 0))
    {
        ++Sequence;
        SaveFailed = false;
    }
}

void AZeroGameMode::Sync()
{
    using Zero::Run;
    for (AZeroStation* Item : Stations)
    {
        const bool Removed = Session.Gone(Item->Id);
        Item->SetActorHiddenInGame(Removed);
        Item->SetActorEnableCollision(!Removed);
    }
    Gate->ApplyOpen(Session.Has(Run::Open));
    const bool Changed = Session.Has(Run::Changed);
    for (UTextRenderComponent* Sign : Signs)
        Sign->SetText(FText::FromString(Changed ? TEXT("C / 00") : TEXT("C / 07")));
    ReturnLight->SetLightColor(Changed && !Reduced ? FLinearColor(1.f,.16f,.03f) : FLinearColor(.05f,.75f,.8f));
    Figure->SetActorHiddenInGame(!Awake);
    if (auto* Player = Cast<AZeroPlayer>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        Player->Camera->SetFieldOfView(static_cast<float>(FieldOfView));
        Player->Flashlight->SetVisibility(Session.Lit);
    }
}

void AZeroGameMode::StartRun(bool Resume)
{
    auto* Player = Cast<AZeroPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Player || (Resume && !CanLoad)) return;
    Session = Resume ? Snapshot : Zero::Run{};
    Awake = false;
    const auto Home = Zero::Find('M');
    Enemy.Reset(Home.X, Home.Y);
    Figure->SetActorLocation(FVector(Home.X*Zero::Tile, Home.Y*Zero::Tile, 0));
    Player->GetCharacterMovement()->StopMovementImmediately();
    Player->GetCharacterMovement()->MaxWalkSpeed = 300.f;
    Player->UnCrouch();
    Player->StopJumping();
    // Move away from the gate before restoring collision.
    Player->SetActorLocation(SpawnAt(Resume ? 'R' : 'S'), false, nullptr, ETeleportType::TeleportPhysics);
    Player->GetController()->SetControlRotation(FRotator(0, Resume && !Session.Has(Zero::Run::Feed) ? 180 : 0, 0));
    SetScreen(EZeroScreen::Play);
    Focus = JournalPage = 0;
    EnemyBeat = Footstep = AlertTime = 0.f;
    MessageTime = 5.f;
    Message = Resume ? Tr(TEXT("Контрольная точка   /   Фонарь выключен"), TEXT("Checkpoint   /   Torch off"))
                     : Tr(TEXT("Сектор C / 07   ·   Не отвечайте на голоса."), TEXT("Sector C / 07   ·   Do not answer voices."));
    Sync();
}

void AZeroGameMode::SetScreen(EZeroScreen Next)
{
    Screen = Next;
    if (auto* Player = Cast<AZeroPlayer>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        auto* Movement = Player->GetCharacterMovement();
        Movement->SetComponentTickEnabled(Playing());
        if (!Playing()) Movement->MaxWalkSpeed = 300.f;
    }
}

void AZeroGameMode::Command(char Id)
{
    if (Screen == EZeroScreen::Journal)
    {
        if (Id=='J' || Id=='P' || Id=='Y') SetScreen(EZeroScreen::Play);
        return;
    }
    if (Playing())
    {
        if (Id=='P') SetScreen(EZeroScreen::Pause);
        if (Id=='J') { JournalPage = 0; SetScreen(EZeroScreen::Journal); }
        if (Id=='R' || Id=='F')
        {
            Result(Session.Torch(Id=='R'));
            Sync();
        }
        return;
    }
    if (Id=='Y' || (Id=='P' && Screen==EZeroScreen::Pause))
    {
        if (Screen==EZeroScreen::Pause) SetScreen(EZeroScreen::Play);
        else StartRun(CanLoad && Screen!=EZeroScreen::End);
        return;
    }
    if (Id=='N') { StartRun(false); return; }
    if (Id=='Q')
    {
        UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
        return;
    }
    switch (Id)
    {
    case 'L': English = !English; break;
    case 'V': Reduced = !Reduced; break;
    case 'T': Large = !Large; break;
    case 'M': Muted = !Muted; break;
    case 'O': FieldOfView = FieldOfView >= 105 ? 75 : FieldOfView + 15; break;
    case 'I': Sensitivity = Sensitivity >= 2.f ? .5f : Sensitivity + .5f; break;
    case 'G':
        if (GraphicsQuality != INDEX_NONE) ApplyGraphics((GraphicsQuality + 1) % 3, true);
        return;
    default: return;
    }
    Settings(true);
    Sync();
}

void AZeroGameMode::Use(char Id)
{
    if (!Playing()) return;
    const int Previous = Session.Flags;
    const auto Feedback = Session.Use(Id);
    if (Session.Has(Zero::Run::Power) && Previous != Session.Flags) Checkpoint();
    Sync();
    Result(Feedback);
}

void AZeroGameMode::Result(Zero::EResult Feedback)
{
    using R = Zero::EResult;
    float Pitch = 450.f;
    MessageTime = 3.f;
    switch (Feedback)
    {
    case R::Taken: Message = Tr(TEXT("Готово"), TEXT("Confirmed")); break;
    case R::LampFirst: Message = Tr(TEXT("Возьми фонарь у входа"), TEXT("Collect the torch by the entrance")); break;
    case R::NeedFuse: Message = Tr(TEXT("Нужен предохранитель"), TEXT("Find a fuse")); break;
    case R::NeedPanel: Message = Tr(TEXT("Сначала восстанови щит"), TEXT("Repair the panel first")); break;
    case R::NeedPower: Message = Tr(TEXT("Нет питания"), TEXT("No power")); break;
    case R::NeedCard: Message = Tr(TEXT("Нужна карта доступа"), TEXT("Keycard required")); break;
    case R::NeedLog: Message = Tr(TEXT("Проверь запись у входа"), TEXT("Check the terminal by the entrance")); break;
    case R::Powered: Message = Tr(TEXT("Питание восстановлено. Вернись к терминалу."), TEXT("Power restored. Return to the terminal.")); Pitch = 96.f; break;
    case R::Unlocked: Message = Tr(TEXT("За дверью слышны шаги. Пригнись и сверни за угол."), TEXT("Footsteps beyond the gate. Crouch and turn the corner.")); Pitch = 152.f; break;
    case R::Full: Message = Tr(TEXT("Нет места или полный заряд"), TEXT("Spare slot or charge full")); break;
    case R::Empty: Message = Tr(TEXT("Нужна батарейка"), TEXT("Battery required")); break;
    case R::Reloaded: Message = Tr(TEXT("Батарейка заменена"), TEXT("Fresh battery")); break;
    case R::Note: case R::Camera:
        SetScreen(EZeroScreen::Journal);
        JournalPage = Feedback == R::Note ? 'N' : 'T';
        MessageTime = 0.f;
        break;
    case R::Win: SetScreen(EZeroScreen::End); Pitch = 210.f; break;
    case R::Light: MessageTime = 0.f; Pitch = 780.f; break;
    default: Message = Tr(TEXT("Уже выполнено"), TEXT("Already active")); break;
    }
    Pulse(Pitch, UGameplayStatics::GetPlayerPawn(this, 0)->GetActorLocation());
}

void AZeroGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = Cast<AZeroPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Player || !Playing()) return;
    MessageTime -= DeltaSeconds;
    Session.Drain(DeltaSeconds);
    Player->Flashlight->SetVisibility(Session.Lit);
    const FVector P = Player->GetActorLocation();
    const auto SignCell = Zero::Find('R');
    if (P.X <= (SignCell.X+2)*Zero::Tile && FMath::Abs(P.Y-SignCell.Y*Zero::Tile) < 210 && Session.Revisit())
    {
        Message = Tr(TEXT("Было C / 07. Теперь C / 00."), TEXT("It was C / 07. Now C / 00."));
        MessageTime = 4.f;
        if (!Reduced) Pulse(131.f, SpawnAt('R'));
        Sync();
        Checkpoint();
    }
    AActor* Object = Player->Target();
    const auto* Station = Cast<AZeroStation>(Object);
    Focus = Station ? Station->Id : (Object && Object == Gate.Get() ? 'D' : 0);
    Sense(Player, DeltaSeconds);
}

void AZeroGameMode::Sense(AZeroPlayer* Player, float Dt)
{
    const FVector P = Player->GetActorLocation();
    const float Speed = static_cast<float>(Player->GetVelocity().Size2D());
    const bool Moving = Speed > 25.f && Player->GetCharacterMovement()->IsMovingOnGround();
    const bool Crouched = Player->GetCharacterMovement()->IsCrouching();
    Loud = Moving && !Crouched;
    Footstep -= Dt;
    const bool Step = Moving && Footstep <= 0;
    if (Step)
    {
        Footstep = Speed > 340 ? .30f : .52f;
        Pulse(107.f, P, Crouched ? .035f : .16f);
    }
    if (!Session.Has(Zero::Run::Open)) return;
    if (!Awake && P.X >= (Zero::Find('A').X-.5f)*Zero::Tile)
    {
        Awake = true;
        Figure->SetActorHiddenInGame(false);
    }
    if (!Awake) return;

    const FVector Eye = Figure->GetActorLocation() + FVector(0,0,161);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ZeroSight), false, Player);
    Params.AddIgnoredActor(Figure.Get());
    const bool Clear = !GetWorld()->LineTraceTestByChannel(Eye, Player->Camera->GetComponentLocation(), ECC_Camera, Params);
    const double Distance = FVector::Dist2D(Eye, P);
    const bool Sees = Clear && Distance < (Session.Lit ? 1450. : Crouched ? 310. : 770.);
    const bool Heard = Step && Loud && Distance < (Speed > 340 ? 1200. : 500.) * (Clear ? 1. : .6);
    constexpr auto Waypoint = Zero::Find('W');
    Enemy.Step(Dt, Awake, Sees, Heard, static_cast<float>(P.X / Zero::Tile), static_cast<float>(P.Y / Zero::Tile),
               Zero::Sector, Zero::Width, Zero::Height, Session.Has(Zero::Run::Open), Waypoint.X, Waypoint.Y);
    Figure->SetActorLocation(FVector(Enemy.X*Zero::Tile, Enemy.Y*Zero::Tile, 0));
    EnemyBeat -= Dt;
    if (EnemyBeat <= 0.f)
    {
        EnemyBeat = Sees ? .43f : 1.1f;
        Pulse(Sees ? 69.f : 83.f, Eye, static_cast<float>(.65 * FMath::Clamp(1.-Distance/1800.,0.,1.)));
    }
    AlertTime = Clear && Distance < 106. ? AlertTime + Dt : 0.f;
    if (AlertTime >= .42f) SetScreen(EZeroScreen::Caught);
}
