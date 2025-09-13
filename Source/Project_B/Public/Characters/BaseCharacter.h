
#pragma once

#include "CoreMinimal.h"
#include "CharacterStates.h"
#include "GameFramework/Character.h"
#include "BaseCharacter.generated.h"

class UBoxComponent;
class UAttributeComponent;

UCLASS()
class PROJECT_B_API ABaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	
	ABaseCharacter();
	virtual void Tick(float DeltaTime) override;
	void SetCanAttack(bool Value);

	UFUNCTION(BlueprintCallable)
	virtual void ComboEnded();

	UFUNCTION(BlueprintCallable)
	void SetRightBoxCollision(bool Enabled);

	UFUNCTION(BlueprintCallable)
	void SetLeftBoxCollision(bool Enabled);

	UFUNCTION(BlueprintCallable)
	virtual void AttackEnded();

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/* Combat */

	UPROPERTY(VisibleAnywhere, Category = Combat)
	AActor* CombatTarget;

	UPROPERTY(BlueprintReadWrite, Category = Combat)
	bool bCanAttack = true;

	UPROPERTY(BlueprintReadOnly, Category = Combat)
	FTimerHandle ComboTimeoutTImer;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Combat)
	float ComboTimeoutTime = 0.7f;

protected:
	
	virtual void BeginPlay() override;
	virtual void Attack();
	bool CanAttack() const;
	void Step(const FVector2D& Direction);

	int8 ComboStage = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly)
	ECombatState CombatState = ECombatState::ECS_Neutral;

	/* Combat */
	
	float Damage = 25.f;
	FName TargetNameCheck = "Enemy";

	UPROPERTY(BlueprintReadOnly, Category = Combat)
	float DamageMultiplier = 1.f;

	/* Animation */

	UPROPERTY(EditDefaultsOnly, Category = Montages)
	UAnimMontage* AttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = Montages)
	UAnimMontage* StepMontage;

	/* Components */

	UPROPERTY(VisibleAnywhere)
	UAttributeComponent* Attributes;

	UPROPERTY(EditDefaultsOnly)
	UBoxComponent* RightHandBox;

	UPROPERTY(EditDefaultsOnly)
	UBoxComponent* LeftHandBox;

private:

	UFUNCTION()
	void HandBoxOverlapped(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
};
