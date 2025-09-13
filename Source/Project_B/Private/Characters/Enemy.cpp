
#include "Characters/Enemy.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

AEnemy::AEnemy()
{
	AIPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComponent"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);

	AIPerception->ConfigureSense(*SightConfig);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->PeripheralVisionAngleDegrees = 45.f;
	
	Tags.Add(TEXT("Enemy"));
	TargetNameCheck = "Player";

	Actions.Add("Attack");
	Actions.Add("Move");
}

void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if(CombatTarget)
	{
		// Set actor yaw rotation to look at target
		SetActorRotation(FMath::RInterpTo(
			GetActorRotation(),
			UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), CombatTarget->GetActorLocation()),
			DeltaTime,
			5.f
			));
		
		// Move to target if not in combat range
		if(!InCombatRange())
		{
			// Disengage and clear action timer
			CombatState = ECombatState::ECS_Neutral;
			GetWorld()->GetTimerManager().ClearTimer(ActionTimerHandle);

			// If actor is standing still and the timer is not active
			if(GetCharacterMovement()->Velocity.Length() == 0.f  && !GetWorld()->GetTimerManager().IsTimerActive(MovementTimerHandle))
			{
				StartMovementTimer();
			}
		}
		else
		{
			// Engage and stop moving
			CombatState = ECombatState::ECS_Engaged;
			GetWorld()->GetTimerManager().ClearTimer(MovementTimerHandle);
			EnemyController->StopMovement();

			if(!GetWorld()->GetTimerManager().IsTimerActive(ActionTimerHandle) && bInRange)
			{
				StartActionTimer();
			}
		}
	}

	// UE_LOG(LogTemp, Warning, TEXT("%s"), GetWorld()->GetTimerManager().IsTimerActive(MovementTimerHandle) ? TEXT("True") : TEXT("False"))
	// UE_LOG(LogTemp, Warning, TEXT("Movement: %f"), GetWorld()->GetTimerManager().GetTimerRemaining(MovementTimerHandle))
	// UE_LOG(LogTemp, Warning, TEXT("Step: %f"), GetWorld()->GetTimerManager().GetTimerRemaining(StepTimerHandle))
}

void AEnemy::BeginPlay()
{
	Super::BeginPlay();

	EnemyController = Cast<AAIController>(GetController());

	AIPerception->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemy::PawnSeen);
}

bool AEnemy::IsSameType(AActor* Actor)
{
	if(Actor)
	{
		return Actor->ActorHasTag(TEXT("Enemy"));
	}
	
	return false;
}

bool AEnemy::InCombatRange()
{
	if(!CombatTarget) return false;
	
	const float Distance = (CombatTarget->GetActorLocation() - GetActorLocation()).Size();
	UE_LOG(LogTemp, Warning, TEXT("%f"), Distance)

	if(Distance <= 130.f)
	{
		bInRange = true;
		return true;
	}
	
	// If the player is in combat range but out of reach, take a step forward
	if(Distance <= 320.f && CombatState == ECombatState::ECS_Engaged)
	{
		if(GetCharacterMovement()->Velocity.Length() == 0.f  && !GetWorld()->GetTimerManager().IsTimerActive(StepTimerHandle))
		{
			StartMovementTimer();
		}
		bInRange = false;
		return true;
	}
	
	return false;
}

void AEnemy::MoveToTarget()
{
	if(EnemyController)
	{
		FAIMoveRequest MoveRequest;
		MoveRequest.SetGoalActor(CombatTarget);
		MoveRequest.SetAcceptanceRadius(0.f);
		EnemyController->MoveTo(MoveRequest);
	}

	GetWorld()->GetTimerManager().ClearTimer(MovementTimerHandle);
}

void AEnemy::StartMovementTimer()
{
	if(CombatState == ECombatState::ECS_Neutral)
	{
		GetWorld()->GetTimerManager().SetTimer(MovementTimerHandle, this, &AEnemy::MoveToTarget, MovementTimer, false);
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(StepTimerHandle, this, &AEnemy::StepForward, StepTimer, false);
	}
}

void AEnemy::StartActionTimer()
{
	GetWorld()->GetTimerManager().SetTimer(ActionTimerHandle, this, &AEnemy::SelectAction, ActionTimer, false);
}

void AEnemy::SelectAction()
{
	Selection = Actions[FMath::RandRange(0, 1)];

	if(Selection == "Attack")
	{
		Attack();
	}
	if(Selection == "Move")
	{
		// TODO
	}
}

void AEnemy::StepForward()
{
	Step(FVector2D(0.f, 1.f));

	GetWorld()->GetTimerManager().ClearTimer(StepTimerHandle);
}

void AEnemy::PawnSeen(AActor* SourceActor, FAIStimulus Stimulus)
{
	if(CombatTarget) return;
	
	if(!Stimulus.WasSuccessfullySensed() || IsSameType(SourceActor)) return;

	CombatTarget = SourceActor;
	CombatState = ECombatState::ECS_Engaged;
	
	// if(GEngine)
	// {
	// 	GEngine->AddOnScreenDebugMessage(0, 1.f, FColor::Red, FString(SourceActor->GetName()));
	// }
}
