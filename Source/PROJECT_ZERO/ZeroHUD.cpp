#include "ZeroHUD.h"
#include "ZeroGameMode.h"
#include "ZeroLayout.h"
#include "ZeroPlayer.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

FString AZeroGameMode::Label(char Id) const
{
    switch (Id)
    {
    case 'L': return Tr(TEXT("Фонарь"), TEXT("Torch"));
    case 'N': return Tr(TEXT("Записка смены"), TEXT("Shift note"));
    case 'F': return Tr(TEXT("Предохранитель"), TEXT("Fuse"));
    case 'K': return Tr(TEXT("Карта доступа"), TEXT("Keycard"));
    case 'P': return Tr(TEXT("Электрощит"), TEXT("Fuse box"));
    case 'G': return Tr(TEXT("Генератор"), TEXT("Generator"));
    case 'T': return Tr(TEXT("Архив камеры 07"), TEXT("Camera 07 archive"));
    case 'D': return Tr(TEXT("Контрольная дверь"), TEXT("Control gate"));
    case 'X': return Tr(TEXT("Эвакуационный шлюз"), TEXT("Evacuation lock"));
    case 'B': case 'b': return Tr(TEXT("Запасная батарейка"), TEXT("Spare battery"));
    default: return {};
    }
}

void AZeroHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Game = GetWorld()->GetAuthGameMode<AZeroGameMode>();
    const auto* Player = PlayerOwner ? Cast<AZeroPlayer>(PlayerOwner->GetPawn()) : nullptr;
    if (!Canvas || !Game || !Player) return;
    using Zero::Run;
    using Screen = EZeroScreen;
    const Run& RunState = Game->Session;
    const float W = static_cast<float>(Canvas->SizeX), H = static_cast<float>(Canvas->SizeY);
    const float S = FMath::Min(W / 1280.f, H / 720.f);
    if (S <= 0) return;
    const auto Tr = [&](const TCHAR* Ru, const TCHAR* En) { return Game->Tr(Ru, En); };
    const FLinearColor Paper(.85f,.93f,.92f), Mint(.23f,.96f,.77f), Gold(1.f,.51f,.16f);
    const FLinearColor Night(.006f,.015f,.02f,.91f), Dim(.49f,.67f,.7f);
    UFont* Font = UEngine::GetSmallFont();
    auto Line = [&](const FString& Text, float X, float Y, float Size, FLinearColor Ink, float Limit=1140.f)
    {
        float TW=0, TH=0;
        GetTextSize(Text, TW, TH, Font, 1.f);
        const float Scale = FMath::Min(Size * (Game->Large ? 1.22f : 1.f), Limit / FMath::Max(TW,1.f));
        DrawText(Text, Ink, X*S, Y*S, Font, Scale*S);
    };
    auto Rect = [&](float X, float Y, float DX, float DY, FLinearColor C)
    {
        DrawRect(C,X*S,Y*S,DX*S,DY*S);
    };
    const char Goal = RunState.Objective();
    const FVector Position = Player->GetActorLocation() / Zero::Tile;
    const Zero::Cell Tile = Zero::Find(Goal);
    const FString GoalLabel = Tr(TEXT("ЦЕЛЬ    /    "), TEXT("TARGET    /    ")) + Game->Label(Goal);

    if (Game->Playing())
    {
        const float Distance = static_cast<float>(FVector::Dist2D(Position, FVector(Tile.X,Tile.Y,0))*2.);
        const double Angle = FRotator::NormalizeAxis(
            (FVector(Tile.X,Tile.Y,0) - Position).Rotation().Yaw - Player->GetActorRotation().Yaw);
        const FString Bearing = FMath::Abs(Angle) < 19 ? Tr(TEXT("впереди"), TEXT("ahead")) :
            FMath::Abs(Angle) > 145 ? Tr(TEXT("сзади"), TEXT("behind")) :
            Angle > 0 ? Tr(TEXT("правее"), TEXT("right")) : Tr(TEXT("левее"), TEXT("left"));
        Rect(32,28,723,52,Night);
        Rect(32,28,4,52,Mint);
        Line(GoalLabel + FString::Printf(TEXT("     /    %.0f m    ·    %s"), Distance, *Bearing), 51,41,1.48f,Paper,686);
        DrawRect(Game->Focus ? Mint : Paper, W*.5f-2*S,H*.5f-2*S,4*S,4*S);
        if (Game->Focus)
        {
            const auto Text = FString(TEXT("[ E ]   ")) + Game->Label(Game->Focus);
            DrawRect(Night,W*.5f-178*S,H*.5f+20*S,356*S,47*S);
            float TW=0, TH=0;
            GetTextSize(Text,TW,TH,Font,1.f);
            const float Scale=FMath::Min(Game->Large ? 1.85f : 1.5f,325.f/FMath::Max(TW,1.f));
            DrawText(Text,Mint,W*.5f-.5f*TW*S*Scale,H*.5f+31*S,Font,Scale*S);
        }
        if (Game->MessageTime > 0.f)
        {
            Rect(32,555,935,48,Night);
            Line(Game->Message,51,566,1.5f,Paper,885);
        }
        Rect(32,612,1216,79,Night);
        Line(Tr(TEXT("[Tab] Журнал     [P] Пауза     [E] Действие"), TEXT("[Tab] Log     [P] Pause     [E] Use")),51,623,1.26f,Dim,540);
        const FString Battery = RunState.Has(Run::Lamp)
            ? FString::Printf(TEXT("[F]  %d%%     [R]  %d / 1"), FMath::CeilToInt(RunState.Charge/1.8f), RunState.Has(Run::Spare) ? 1 : 0)
            : Tr(TEXT("Фонаря нет"), TEXT("No torch"));
        Line(Battery,51,651,1.4f,Mint,410);
        const bool Pursued = Game->Enemy.Phase == Zero::EPhase::Chase;
        const bool Investigates = Game->Enemy.Phase == Zero::EPhase::Investigate || Game->Enemy.Phase == Zero::EPhase::Search;
        const FString State = Pursued ? Tr(TEXT("ПОГОНЯ  /  Скройся за стеной"), TEXT("CHASE  /  Break sight")) :
            Investigates ? Tr(TEXT("ПОИСК  /  Выключи фонарь"), TEXT("SEARCH  /  Torch off")) :
            Game->Loud ? Tr(TEXT("Слышны шаги  /  Ctrl тише"), TEXT("Audible  /  Ctrl to sneak")) :
                         Tr(TEXT("Тихо"), TEXT("Quiet"));
        Line(State,773,624,1.45f,Pursued || Investigates ? Gold : Paper,445);
        if (Game->SaveFailed)
            Line(Tr(TEXT("Сохранение только в памяти"), TEXT("Checkpoint in RAM only")),773,655,1.3f,Gold,448);
        else if (RunState.Has(Run::Power))
            Line(Tr(TEXT("Контрольная точка"), TEXT("Checkpoint active")),773,655,1.3f,Mint,448);
        if (Game->AlertTime > 0.f) DrawRect(Gold,W*.5f-80*S,H*.5f+80*S,160*S,5*S);
        return;
    }

    DrawRect(Night,0,0,W,H);
    Rect(72,57,72,6,Mint);
    Line(TEXT("ZERO     /     C-07      +      2041"),72,83,1.4f,Mint);
    if (Game->Screen == Screen::Journal)
    {
        Line(Tr(TEXT("Журнал смены"),TEXT("Shift log")),72,128,2.8f,Paper);
        Line(GoalLabel,72,206,1.68f,Mint,710);
        const auto Yes = [&](int Flag) { return RunState.Has(Flag) ? TEXT("  +") : TEXT("  -"); };
        const FString Gear = Game->Label('K') + Yes(Run::Card) + TEXT("      /      ") + Game->Label('F') + Yes(Run::Fuse);
        Line(Gear,72,261,1.45f,Paper,710);
        Line(Game->Label('P') + Yes(Run::Panel) + TEXT("      /      ") + Game->Label('G') + Yes(Run::Power),72,298,1.45f,Paper,710);
        if (RunState.Has(Run::Read))
        {
            Line(Tr(TEXT("03:17  /  Записка электрика"),TEXT("03:17  /  Electrician")),72,365,1.32f,Game->JournalPage=='N' ? Gold : Mint);
            Line(Tr(TEXT("У входа в сектор было 07. Я дважды проверил."),TEXT("The entrance said 07. I checked twice.")),72,400,1.5f,Paper,706);
        }
        if (RunState.Has(Run::Feed))
        {
            Line(Tr(TEXT("03:24  /  Архив камеры 07"),TEXT("03:24  /  Camera 07 archive")),72,465,1.32f,Game->JournalPage=='T' ? Gold : Mint);
            Line(Tr(TEXT("Шлюз выпустил одного. Камера видела двоих."),TEXT("The lock logged one exit. The camera saw two.")),72,500,1.5f,Paper,708);
            Line(Tr(TEXT("За дверью сверни влево и иди тихо."),TEXT("Turn left beyond the gate and move quietly.")),72,540,1.4f,Dim,705);
        }
        // North is +X. Both the cells and the symbols come from the live sector.
        auto TileBox = [&](int X, int Y, FLinearColor C)
        {
            Rect(883.f+Y*18,108.f+(Zero::Width-1-X)*18,16,16,C);
        };
        for (int Y=0; Y<Zero::Height; ++Y)
            for (int X=0; X<Zero::Width; ++X)
                if (Zero::Sector[Y][X]!='#' && Zero::Sector[Y][X]!='H') TileBox(X,Y,FLinearColor(.08f,.15f,.18f));
        if (!RunState.Has(Run::Open)) TileBox(Zero::Find('D').X,Zero::Find('D').Y,Dim);
        TileBox(Tile.X,Tile.Y,Gold);
        const float PX = 891.f+static_cast<float>(Position.Y)*18;
        const float PY = 116.f+(Zero::Width-1-static_cast<float>(Position.X))*18;
        Rect(PX-4,PY-4,8,8,Mint);
        const FVector Forward=Player->GetActorForwardVector();
        DrawLine(PX*S,PY*S,(PX+14.f*static_cast<float>(Forward.Y))*S,(PY-14.f*static_cast<float>(Forward.X))*S,Mint,2*S);
        Line(Tr(TEXT("▪ Ты    /    ■ Цель"),TEXT("▪ You    /    ■ Goal")),881,547,1.28f,Paper,320);
        Line(Tr(TEXT("[Tab]   Вернуться"),TEXT("[Tab]   Return")),72,642,1.55f,Mint);
        return;
    }
    const bool End = Game->Screen == Screen::End;
    const bool Caught = Game->Screen == Screen::Caught;
    const bool Pause = Game->Screen == Screen::Pause;
    const FString Heading = End ? Tr(TEXT("ШЛЮЗ ОТКРЫТ"),TEXT("LOCK OPEN")) :
        Caught ? Tr(TEXT("СИГНАЛ ПОТЕРЯН"),TEXT("SIGNAL LOST")) :
        Pause ? Tr(TEXT("ПАУЗА"),TEXT("PAUSED")) : FString(TEXT("PROJECT  ZERO"));
    Line(Heading,70,135,3.65f,Paper,1090);
    const FString Subtitle = End ? Tr(TEXT("Система сообщает, что ты уже вышел семь минут назад."),TEXT("The system says you left seven minutes ago.")) :
        Caught ? Tr(TEXT("Спрячься за углом. Выключи свет. Двигайся на Ctrl."),TEXT("Turn a corner. Lights off. Hold Ctrl to sneak.")) :
        Tr(TEXT("Технический сектор    /    Первая смена"),TEXT("Service wing    /    First shift"));
    Line(Subtitle,73,224,1.6f,Dim);
    Rect(72,303,595,69,FLinearColor(.022f,.14f,.14f));
    const FString Accept = Pause ? Tr(TEXT("Продолжить"),TEXT("Resume")) :
        (Game->CanLoad && !End) ? Tr(TEXT("С контрольной точки"),TEXT("Load checkpoint")) : Tr(TEXT("Начать смену"),TEXT("Start shift"));
    Line(FString(TEXT("[ Enter ]     ")) + Accept,94,321,1.85f,Mint,548);
    Line(Tr(TEXT("[ N ]     Новая игра"),TEXT("[ N ]     New game")),94,400,1.67f,Paper,525);
    Line(Tr(TEXT("[ Q ]     Выход"),TEXT("[ Q ]     Quit")),94,467,1.67f,Paper,525);
    if (Game->GraphicsQuality != INDEX_NONE)
    {
        const FString Preset = Game->GraphicsQuality == 0 ? Tr(TEXT("Низкая"),TEXT("Low")) :
            Game->GraphicsQuality == 1 ? Tr(TEXT("Средняя"),TEXT("Medium")) : Tr(TEXT("Высокая"),TEXT("High"));
        Line(Tr(TEXT("[ G ]     Графика    "),TEXT("[ G ]     Graphics    "))+Preset,94,532,1.5f,Mint,550);
        Line(Tr(TEXT("Масштаб "),TEXT("Render scale ")) + FString::FromInt(Game->RenderPercent()) +
            Tr(TEXT("%    /    До "),TEXT("%    /    Cap ")) + FString::FromInt(Game->FrameLimit()) +
            TEXT(" FPS"),94,568,1.32f,Dim,550);
    }
    else
        Line(Tr(TEXT("Графика доступна в режиме -game"),TEXT("Graphics available in -game mode")),94,532,1.35f,Dim,550);
    auto Toggle = [&](bool On) { return On ? Tr(TEXT("да"),TEXT("on")) : Tr(TEXT("нет"),TEXT("off")); };
    Line(Tr(TEXT("[ L ]   Язык      RU"),TEXT("[ L ]   Language      EN")),735,309,1.45f,Paper,475);
    Line(Tr(TEXT("[ T ]   Крупный текст    "),TEXT("[ T ]   Large text    "))+Toggle(Game->Large),735,355,1.45f,Paper,475);
    Line(Tr(TEXT("[ V ]   Меньше эффектов    "),TEXT("[ V ]   Fewer effects    "))+Toggle(Game->Reduced),735,401,1.45f,Paper,475);
    Line(Tr(TEXT("[ M ]   Звук    "),TEXT("[ M ]   Sound    "))+Toggle(!Game->Muted),735,447,1.45f,Paper,475);
    Line(FString::Printf(TEXT("[ O ]   FOV    %d"),Game->FieldOfView),735,493,1.45f,Paper,475);
    Line(Tr(TEXT("[ I ]   Мышь    "),TEXT("[ I ]   Mouse    "))+FString::Printf(TEXT("%.1fx"),Game->Sensitivity),735,539,1.45f,Paper,475);
    if (Game->InvalidSave || Game->SaveFailed)
        Line(Tr(TEXT("Проверь сохранение. Один из файлов недоступен."),TEXT("Check your saves. One slot is unavailable.")),72,615,1.45f,Gold);
    Line(Tr(TEXT("WASD   Ходьба       Shift   Бег       Ctrl   Тише       E   Действие       F   Свет       R   Батарея"),TEXT("WASD   Walk       Shift   Run       Ctrl   Sneak       E   Use       F   Light       R   Battery")),72,655,1.32f,Dim);
}
