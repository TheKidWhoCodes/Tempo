
#include "Characters/BaseCharacter.h"
#include "Components/AttributeComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	Attributes = CreateDefaultSubobject<UAttributeComponent>(TEXT("Attributes"));
	RightHandBox = CreateDefaultSubobject<UBoxComponent>(TEXT("RightHandBox"));
	LeftHandBox = CreateDefaultSubobject<UBoxComponent>(TEXT("LeftHandBox"));

	RightHandBox->SetupAttachment(GetRootComponent());
	LeftHandBox->SetupAttachment(GetRootComponent());

	RightHandBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LeftHandBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RightHandBox->SetBoxExtent(FVector(7.f, 7.f, 13.f));
	LeftHandBox->SetBoxExtent(FVector(7.f, 7.f, 13.f));

	Tags.Add(TEXT("Pawn"));

	GetCharacterMovement()->MaxAcceleration = 700.f;
	GetCharacterMovement()->MaxWalkSpeed = 400.f;
	GetCharacterMovement()->BrakingFriction = 5.f;
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Attach collision boxes to hands
	RightHandBox->SetWorldLocation(GetMesh()->GetSocketLocation(FName("RightHandSocket")));
	RightHandBox->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, FName("RightHandSocket"));
	LeftHandBox->SetWorldLocation(GetMesh()->GetSocketLocation(FName("LeftHandSocket")));
	LeftHandBox->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, FName("LeftHandSocket"));

	if(RightHandBox && LeftHandBox)
	{
		RightHandBox->OnComponentBeginOverlap.AddDynamic(this, &ABaseCharacter::HandBoxOverlapped);
		LeftHandBox->OnComponentBeginOverlap.AddDynamic(this, &ABaseCharacter::HandBoxOverlapped);
	}
}

void ABaseCharacter::Attack()
{
	if(!CanAttack()) return;

	if(AttackMontage)
	{
		// Reset timeout timer, play montage, and increment ComboStage
		GetWorld()->GetTimerManager().ClearTimer(ComboTimeoutTImer);
		GetMesh()->GetAnimInstance()->Montage_Play(AttackMontage);
		GetMesh()->GetAnimInstance()->Montage_JumpToSection(FName(*FString::FromInt(ComboStage)), AttackMontage);
		SetCanAttack(false);
		ComboStage++;
	}

	// UE_LOG(LogTemp, Warning, TEXT("%f"), GetWorld()->GetTimerManager().GetTimerElapsed(ComboTimeoutTImer))
}

bool ABaseCharacter::CanAttack() const
{
	return CombatTarget && AttackMontage && bCanAttack;
}

void ABaseCharacter::Step(const FVector2D& Direction)
{
	// Determine direction and adjust the Section string accordingly
	if(!GetMesh()->GetAnimInstance()->Montage_IsPlaying(nullptr))
	{
		FName Section;

		if(Direction.X > 0.f)
		{
			Section = "Right";
		}
		else if(Direction.X < 0.f)
		{
			Section = "Left";
		}
		else if(Direction.Y > 0)
		{
			Section = "Forward";
		}
		else if(Direction.Y < 0)
		{
			Section = "Backward";
		}
			
		GetMesh()->GetAnimInstance()->Montage_Play(StepMontage);
		GetMesh()->GetAnimInstance()->Montage_JumpToSection(Section, StepMontage);
	}
}

void ABaseCharacter::HandBoxOverlapped(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                                       UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if(!OtherActor) return;
	if(!OtherActor->ActorHasTag(TargetNameCheck)) return;

	DamageMultiplier = FMath::Floor(DamageMultiplier * 100.f) / 100.f;

	const float TotalDamage = Damage * DamageMultiplier;

	UGameplayStatics::ApplyDamage(OtherActor, TotalDamage, GetInstigatorController(), this, UDamageType::StaticClass());
}

void ABaseCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ABaseCharacter::ComboEnded()
{
	// Clear timer and reset combo
	GetWorld()->GetTimerManager().ClearTimer(ComboTimeoutTImer);
	ComboStage = 0;
	SetCanAttack(true);
}

void ABaseCharacter::SetCanAttack(bool Value)
{
	bCanAttack = Value;
}

void ABaseCharacter::SetRightBoxCollision(bool Enabled)
{
	if(Enabled)
	{
		RightHandBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		RightHandBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ABaseCharacter::SetLeftBoxCollision(bool Enabled)
{
	if(Enabled)
	{
		LeftHandBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		LeftHandBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ABaseCharacter::AttackEnded()
{
	// Start combo timeout timer
	GetWorld()->GetTimerManager().SetTimer(ComboTimeoutTImer, this, &ABaseCharacter::ComboEnded, ComboTimeoutTime);
	SetCanAttack(true);
}

float ABaseCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	Attributes->ReceiveDamage(DamageAmount);
	return DamageAmount;
}
