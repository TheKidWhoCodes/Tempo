
#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "Characters/BaseCharacter.h"
#include "PlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;

UCLASS()
class PROJECT_B_API APlayerCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:

	APlayerCharacter();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Attack() override;
	virtual void ComboEnded() override;
	virtual void AttackEnded() override;

private:

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void ActivateLockOn(const FInputActionValue& Value);
	void DeactivateLockOn(const FInputActionValue& Value);
	FRotator GetRotationToTarget(const float InPitch = 0, const bool FromCamera = false) const;
	bool InCombat() const;

	FHitResult LockOnHitResult;

	UPROPERTY(EditDefaultsOnly, Category = Combat)
	TSubclassOf<UUserWidget> TimingWidgetClass;

	UPROPERTY(VisibleAnywhere, Category = Combat)
	UUserWidget* TimingWidget;

	/* Combat */

	UPROPERTY(EditDefaultsOnly, Category = Combat, meta = (AllowPrivateAccess))
	float ComboPerfectTime = 0.5f;

	/* Camera properties */

	UPROPERTY(EditDefaultsOnly, Category = Camera, meta = (AllowPrivateAccess))
	FVector DefaultCameraOffset = FVector(0.f, 50.f, 0.f);

	UPROPERTY(EditDefaultsOnly, Category = Camera, meta = (AllowPrivateAccess))
	FVector LockOnCameraOffset = FVector(0.f, 60.f, -20.f);

	/* Lock on box properties */
	
	UPROPERTY(EditDefaultsOnly)
	FVector LockOnBoxExtent = FVector(1.f, 250.f, 100.f);

	UPROPERTY(EditDefaultsOnly)
	float BoxTraceDistance = 600.f;

	/* Components */

	UPROPERTY(EditDefaultsOnly)
	UCameraComponent* Camera;

	UPROPERTY(EditDefaultsOnly)
	USpringArmComponent* SpringArmComponent;

	/* Input */

	UPROPERTY()
	APlayerController* PlayerController;

	UPROPERTY(EditDefaultsOnly, Category = Input)
	UInputMappingContext* MappingContext;

	UPROPERTY(EditDefaultsOnly, Category = Input)
	UInputAction* MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = Input)
	UInputAction* LookAction;

	UPROPERTY(EditDefaultsOnly, Category = Input)
	UInputAction* LockOnAction;

	UPROPERTY(EditDefaultsOnly, Category = Input)
	UInputAction* AttackAction;
	
};
