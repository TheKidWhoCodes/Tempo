
#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Enemy.generated.h"

struct FAIStimulus;
class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class AAIController;

/**
 * 
 */
UCLASS()
class PROJECT_B_API AEnemy : public ABaseCharacter
{
	GENERATED_BODY()

public:

	AEnemy();
	virtual void Tick(float DeltaTime) override;

protected:
	
	virtual void BeginPlay() override;

private:

	bool IsSameType(AActor* Actor);
	bool InCombatRange();
	void MoveToTarget();
	void StartMovementTimer();
	void StartActionTimer();
	void SelectAction();
	void StepForward();

	UFUNCTION()
	void PawnSeen(AActor* SourceActor, FAIStimulus Stimulus);
	
	TArray<FString> Actions;
	FString Selection;
	bool bInRange = false;

	FTimerHandle MovementTimerHandle;
	float MovementTimer = 0.8f;

	FTimerHandle StepTimerHandle;
	float StepTimer = 0.5f;

	FTimerHandle ActionTimerHandle;
	float ActionTimer = 2.f;

	/* AI */

	UPROPERTY()
	AAIController* EnemyController;

	UPROPERTY()
	UAISenseConfig_Sight* SightConfig;

	/* Components */

	UPROPERTY(EditDefaultsOnly)
	UAIPerceptionComponent* AIPerception;
	
};
