#include "AnomaliaZPrigimaliaNightzCycle.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"

bool UAnomaliaZPrigimaliaNightzCycle::IsTickable() const
{
    const UWorld* World = GetWorld();
    return Super::IsTickable() && World && World->IsGameWorld()
        && World->GetNetMode() != NM_DedicatedServer
        && World->GetMapName().EndsWith(TEXT("PRIGIMALIA_NIGHTZ_OF_THE_DEAD"));
}

TStatId UAnomaliaZPrigimaliaNightzCycle::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UAnomaliaZPrigimaliaNightzCycle, STATGROUP_Tickables);
}

void UAnomaliaZPrigimaliaNightzCycle::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UWorld* World = GetWorld();
    const double LocalTime = World->GetTimeSeconds();
    if (LocalTime < NextUpdate)
    {
        return;
    }
    NextUpdate = LocalTime + 0.25;

    if (!Sun.IsValid())
    {
        for (TActorIterator<ADirectionalLight> It(World); It; ++It)
        {
            if (It->GetName().Contains(TEXT("DirectionalLight")))
            {
                Sun = *It;
                Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
                break;
            }
        }
    }
    if (!Sky.IsValid())
    {
        for (TActorIterator<ASkyLight> It(World); It; ++It)
        {
            Sky = *It;
            Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
            break;
        }
    }

    // One real minute per in-game hour, starting at 11:00.
    const AGameStateBase* GameState = World->GetGameState();
    const double Clock = GameState ? GameState->GetServerWorldTimeSeconds() : LocalTime;
    const double HoursSinceDawn = FMath::Fmod(FMath::Max(0.0, Clock) / 60.0, 24.0);
    const bool bDaylight = HoursSinceDawn < 2.0;
    const double DayFraction = FMath::Clamp(HoursSinceDawn / 2.0, 0.0, 1.0);
    const double SunHeight = bDaylight ? FMath::Sin(UE_PI * DayFraction) : 0.0;

    if (Sun.IsValid())
    {
        Sun->SetActorRotation(FRotator(bDaylight ? -180.0 * DayFraction : 20.0, -50.0, 0.0));
        Sun->GetLightComponent()->SetIntensity(static_cast<float>(8.0 * SunHeight));
    }
    if (Sky.IsValid())
    {
        Sky->GetLightComponent()->SetIntensity(static_cast<float>(0.08 + 0.72 * SunHeight));
    }
}
