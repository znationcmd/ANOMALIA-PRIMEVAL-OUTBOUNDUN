#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AnomaliaZPrigimaliaNightzCycle.generated.h"

class ADirectionalLight;
class ASkyLight;

UCLASS()
class ANOMALIAZPRIGIMALIA_API UAnomaliaZPrigimaliaNightzCycle : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    bool IsTickable() const override;
    void Tick(float DeltaTime) override;
    TStatId GetStatId() const override;

private:
    TWeakObjectPtr<ADirectionalLight> Sun;
    TWeakObjectPtr<ASkyLight> Sky;
    double NextUpdate = 0.0;
};
