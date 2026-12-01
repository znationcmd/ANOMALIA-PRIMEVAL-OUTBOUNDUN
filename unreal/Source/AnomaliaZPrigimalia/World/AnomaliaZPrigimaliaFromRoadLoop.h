#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AnomaliaZPrigimaliaFromRoadLoop.generated.h"

class UBoxComponent;
class ATargetPoint;

UCLASS()
class ANOMALIAZPRIGIMALIA_API AAnomaliaZPrigimaliaFromRoadLoop : public AActor
{
    GENERATED_BODY()

public:
    AAnomaliaZPrigimaliaFromRoadLoop();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="FROM")
    TObjectPtr<UBoxComponent> RoadBoundary;

    // Place on a clear road outside every loop boundary. The arrow sets travel direction.
    UPROPERTY(EditInstanceOnly, Category="FROM")
    TObjectPtr<ATargetPoint> ReturnPoint;

    UFUNCTION()
    void OnRoadBoundaryEntered(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);
};
