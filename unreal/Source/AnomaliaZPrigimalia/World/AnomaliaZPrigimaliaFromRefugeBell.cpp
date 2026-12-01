#include "AnomaliaZPrigimaliaFromRefugeBell.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

AAnomaliaZPrigimaliaFromRefugeBell::AAnomaliaZPrigimaliaFromRefugeBell()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BellPosition")));
    bReplicates = true;
    bAlwaysRelevant = true;
}

bool AAnomaliaZPrigimaliaFromRefugeBell::SignalDusk(int32 DayIndex)
{
    if (!HasAuthority() || DayIndex <= LastSignalledDay || StrikesRemaining != 0 ||
        !BellSound || !BellAttenuation ||
        UGameplayStatics::GetCurrentLevelName(this, true) != TEXT("PRIGIMALIA_FROM")) return false;

    LastSignalledDay = DayIndex;
    StrikesRemaining = 3;
    Strike();
    return true;
}

void AAnomaliaZPrigimaliaFromRefugeBell::Strike()
{
    if (StrikesRemaining <= 0) return;
    --StrikesRemaining;
    MulticastStrike();
    if (StrikesRemaining > 0)
    {
        GetWorldTimerManager().SetTimer(StrikeTimer, this, &AAnomaliaZPrigimaliaFromRefugeBell::Strike,
            FMath::Clamp(SecondsBetweenStrikes, 0.5f, 8.f), false);
    }
}

void AAnomaliaZPrigimaliaFromRefugeBell::MulticastStrike_Implementation()
{
    if (GetNetMode() != NM_DedicatedServer && BellSound && BellAttenuation)
    {
        UGameplayStatics::PlaySoundAtLocation(this, BellSound, GetActorLocation(), 1.f, 1.f, 0.f,
            BellAttenuation);
    }
}
