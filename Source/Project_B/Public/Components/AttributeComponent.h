
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttributeComponent.generated.h"

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJECT_B_API UAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	
	UAttributeComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void ReceiveDamage(float DamageAmount);

protected:
	
	virtual void BeginPlay() override;

	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, Category = Attributes)
	float Health = 100.f;
	
};
