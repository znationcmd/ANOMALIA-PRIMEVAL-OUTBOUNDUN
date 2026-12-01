#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "AnomaliaZPrigimaliaFromRefugeBell.generated.h"

class USoundBase;
class USoundAttenuation;

UCLASS(Blueprintable)
class ANOMALIAZPRIGIMALIA_API AAnomaliaZPrigimaliaFromRefugeBell : public AActor
{
    GENERATED_BODY()

public:
    AAnomaliaZPrigimaliaFromRefugeBell();

    // Call on the server when the map clock enters dusk. DayIndex is the map's day number.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="FROM|Refuge")
    bool SignalDusk(int32 DayIndex);

private:
    UPROPERTY(EditAnywhere, Category="FROM|Refuge")
    TObjectPtr<USoundBase> BellSound;

    UPROPERTY(EditAnywhere, Category="FROM|Refuge")
    TObjectPtr<USoundAttenuation> BellAttenuation;

    UPROPERTY(EditAnywhere, Category="FROM|Refuge", meta=(ClampMin="0.5", ClampMax="8.0"))
    float SecondsBetweenStrikes = 2.f;

    UFUNCTION(NetMulticast, Reliable)
    void MulticastStrike();

    void Strike();
    int32 LastSignalledDay = INDEX_NONE;
    int32 StrikesRemaining = 0;
    FTimerHandle StrikeTimer;
};
