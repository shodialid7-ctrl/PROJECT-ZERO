#include "ZeroGameMode.h"
#include "ZeroPlayer.h"

AZeroGameMode::AZeroGameMode()
{
    DefaultPawnClass = AZeroPlayer::StaticClass();
}
