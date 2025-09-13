
#include "Characters/PlayerCharacter.h"
#include "EnhancedInputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputMappingContext.h"
#include "EnhancedInputSubsystems.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/KismetMathLibrary.h"

APlayerCharacter::APlayerCharacter()
{
	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArmComponent->SetupAttachment(GetRootComponent());
	
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArmComponent);

	Tags.Add(TEXT("Player"));
	TargetNameCheck = "Enemy";
}

void APlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if(CombatTarget)
	{
		// Set camera rotation then character rotation
		GetController()->SetControlRotation(FMath::RInterpTo(GetController()->GetControlRotation(), GetRotationToTarget(-10.f, true), DeltaSeconds, 6.f));
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), GetRotationToTarget(), DeltaSeconds, 10.f));
		
		SpringArmComponent->SocketOffset = FMath::VInterpTo(
			SpringArmComponent->SocketOffset,
			LockOnCameraOffset,
			DeltaSeconds,
			5.f);
	}
	else
	{
		SpringArmComponent->SocketOffset = FMath::VInterpTo(
			SpringArmComponent->SocketOffset,
			DefaultCameraOffset,
			DeltaSeconds,
			5.f);
	}
	
	// if(GetWorld()->GetTimerManager().IsTimerActive(ComboTimeoutTImer))
	// {
	// 	UE_LOG(LogTemp, Warning, TEXT("ACTIVE"))
	// }
	// else
	// {
	// 	UE_LOG(LogTemp, Warning, TEXT("INACTIVE"))
	// }
	// UE_LOG(LogTemp, Warning, TEXT("%f %f %f"), SpringArmComponent->SocketOffset.X, SpringArmComponent->SocketOffset.Y, SpringArmComponent->SocketOffset.Z)
	// UE_LOG(LogTemp, Warning, TEXT("%s"), CanAttack ? TEXT("True") : TEXT("False"))
	// UE_LOG(LogTemp, Warning, TEXT("%d"), ComboStage)
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	PlayerController = Cast<APlayerController>(GetController());

	if(PlayerController)
	{
		if(UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if(UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Started, this, &APlayerCharacter::ActivateLockOn);
		EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Completed, this, &APlayerCharacter::DeactivateLockOn);
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Attack);
	}
}

void APlayerCharacter::Attack()
{
	if(!CanAttack()) return;

	if(TimingWidget && TimingWidget->IsInViewport())
	{
		// TimingWidget->RemoveFromParent();
		DamageMultiplier = GetWorld()->GetTimerManager().GetTimerElapsed(ComboTimeoutTImer) / ComboPerfectTime;

		if(DamageMultiplier > 1.f && DamageMultiplier < 1.05f)
		{
			DamageMultiplier = 1.f;
		}
		else if(DamageMultiplier > 1.05f)
		{
			DamageMultiplier = 0.f;
		}
	}
	else
	{
		DamageMultiplier = 0.5f;
	}
	UE_LOG(LogTemp, Warning, TEXT("DAMAGE  MULTIPLIER: %f, DAMAGE: %.2f"), DamageMultiplier, Damage*DamageMultiplier)

	Super::Attack();
}

void APlayerCharacter::ComboEnded()
{
	Super::ComboEnded();
	
	if(TimingWidget)
	{
		TimingWidget->RemoveFromParent();
	}
}

void APlayerCharacter::AttackEnded()
{
	Super::AttackEnded();

	// Create timing widget
	if(TimingWidgetClass)
	{
		// Create widget once, and only if the player has a target
		if(TimingWidget && TimingWidget->IsInViewport() || !CombatTarget) return;
		
		TimingWidget = Cast<UUserWidget>(CreateWidget(GetWorld(), TimingWidgetClass));

		if(TimingWidget)
		{
			TimingWidget->AddToViewport();
		}
	}
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if(InCombat() && StepMontage)
	{
		const FVector2D Direction = Value.Get<FVector2D>();
		
		Step(Direction);

		return;
	}
	
	const FVector2D Input = Value.Get<FVector2D>();
	// Get controller's yaw
	const FRotator ControllerYaw = FRotator(0.f, GetController()->GetControlRotation().Yaw, 0.f);

	// Get direction for input using matrices
	// const FVector ForwardDirection = FRotationMatrix(ControllerYaw).GetUnitAxis(EAxis::X);
	// const FVector RightDirection = FRotationMatrix(ControllerYaw).GetUnitAxis(EAxis::Y);
	const FVector ForwardDirection = UKismetMathLibrary::GetForwardVector(ControllerYaw);
	const FVector RightDirection = UKismetMathLibrary::GetRightVector(ControllerYaw);

	AddMovementInput(ForwardDirection, Input.Y);
	AddMovementInput(RightDirection, Input.X);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	if(InCombat()) return;
		
	const FVector2D Input = Value.Get<FVector2D>();

	if(PlayerController)
	{
		PlayerController->AddYawInput(Input.X);
		PlayerController->AddPitchInput(Input.Y);
	}
}

void APlayerCharacter::ActivateLockOn(const FInputActionValue& Value)
{
	const FRotator ControllerYaw = FRotator(0.f, GetController()->GetControlRotation().Yaw, 0.f);

	// Box trace to find closest enemy in front of the player
	// DrawDebugBox(GetWorld(), GetActorLocation() - GetActorForwardVector() * 25.f, LockOnBoxExtent, FQuat(FRotator(0.f, GetController()->GetControlRotation().Yaw, 0.f)), FColor::Red);
	GetWorld()->SweepSingleByChannel(
		LockOnHitResult,
		GetActorLocation(),
		GetActorLocation() + UKismetMathLibrary::GetForwardVector(ControllerYaw) * FVector(BoxTraceDistance),
		FQuat(ControllerYaw),
		ECC_GameTraceChannel1,
		FCollisionShape::MakeBox(LockOnBoxExtent)
		);
	// DrawDebugBox(GetWorld(), GetActorLocation() + UKismetMathLibrary::GetForwardVector(FRotator(0.f, GetController()->GetControlRotation().Yaw, 0.f)) * BoxTraceDistance, LockOnBoxExtent, FQuat(FRotator(0.f, GetController()->GetControlRotation().Yaw, 0.f)), FColor::Red, true, 2.f);

	// Target acquired, enter combat.
	if(LockOnHitResult.GetActor())
	{
		CombatTarget = LockOnHitResult.GetActor();
		CombatState = ECombatState::ECS_Engaged;
	}
}

void APlayerCharacter::DeactivateLockOn(const FInputActionValue& Value)
{
	// Reset combat target, combat state, and end combo
	CombatTarget = nullptr;
	CombatState = ECombatState::ECS_Neutral;
	ComboEnded();
}

FRotator APlayerCharacter::GetRotationToTarget(float InPitch, bool FromCamera) const
{
	if(FromCamera)
	{
		return FRotator(InPitch, UKismetMathLibrary::FindLookAtRotation(Camera->GetComponentLocation(), CombatTarget->GetActorLocation()).Yaw, 0.f);
	}
	return FRotator(InPitch, UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), CombatTarget->GetActorLocation()).Yaw, 0.f);
}

bool APlayerCharacter::InCombat() const
{
	return CombatState == ECombatState::ECS_Engaged;
}
