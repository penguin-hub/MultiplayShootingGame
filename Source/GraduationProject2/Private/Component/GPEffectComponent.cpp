// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/GPEffectComponent.h"

#include "Character/GP2Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UGPEffectComponent::UGPEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UGPEffectComponent::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void UGPEffectComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	HealRampUp(DeltaTime);
	ShieldRampUp(DeltaTime);
}

void UGPEffectComponent::HPUp(float HealAmount, float HealingTime)
{
	bHealing = true;
	HealingRate = HealAmount / HealingTime;
	AmountToHeal += HealAmount;
}

void UGPEffectComponent::Shield(float ShieldAmount, float ShieldTime)
{
	bShield = true;
	ShieldRate = ShieldAmount/ShieldTime;
	AmountToShield += ShieldAmount;
}

void UGPEffectComponent::HealRampUp(float DeltaTime)
{
	if(!bHealing || GP2Character == nullptr || GP2Character->IsElimmed())
		return;

	const float HealPerFrame = HealingRate * DeltaTime;
	
	GP2Character->SetHealth(FMath::Clamp(GP2Character->GetHealth() + HealPerFrame, 0.f, GP2Character->GetMaxHealth()));
	// Health 가 Replicated Variable 이므로 서버에서 처리 완료
	GP2Character->UpdateHUDHealth();
	// up 한 만큼 up 해야 하는 Health 감소
	AmountToHeal -= HealPerFrame;
	// Up 해야 하는 Health 만큼 up 하고 나면 bHealing false로
	if(AmountToHeal <= 0.f  || GP2Character->GetHealth() >= GP2Character->GetMaxHealth())
	{
		bHealing = false;
		AmountToHeal = 0.f;
	}
}

void UGPEffectComponent::ShieldRampUp(float DeltaTime)
{
	if(!bShield || GP2Character == nullptr || GP2Character->IsElimmed())
		return;

	const float ShieldPerFrame = ShieldRate * DeltaTime;
	GP2Character->SetShield(FMath::Clamp(GP2Character->GetShield() + ShieldPerFrame, 0.f, GP2Character->GetMaxShield()));
	GP2Character->UpdateHUDShield();
	AmountToShield -= ShieldPerFrame;
	// Up 해야 하는 Health 만큼 up 하고 나면 bHealing false로
	if(AmountToShield <= 0.f  || GP2Character->GetShield() >= GP2Character->GetMaxShield())
	{
		bShield = false;
		AmountToShield = 0.f;
	}
}

void UGPEffectComponent::SetInitSpeed(float BaseSpeed, float CrouchSpeed)
{
	InitBaseSpeed = BaseSpeed;
	InitCrouchSpeed = CrouchSpeed;
}

void UGPEffectComponent::SetInitJump(float Jump)
{
	InitJump = Jump;
}

// Server, Clinet 는 멀티캐스트 RPC 에서
void UGPEffectComponent::SpeedUP(float UpBaseSpeed, float UpCrouchSpeed, float UpTime)
{
	if(GP2Character == nullptr) return;

	GP2Character->GetWorldTimerManager().SetTimer(SpeedUpTimer, this, &UGPEffectComponent::ResetSpeed, UpTime);

	if(GP2Character->GetCharacterMovement())
	{
		GP2Character->GetCharacterMovement()->MaxWalkSpeed = UpBaseSpeed;
		GP2Character->GetCharacterMovement()->MaxWalkSpeedCrouched = UpCrouchSpeed;
	}
	MulticastSpeedUp(UpBaseSpeed, UpCrouchSpeed);
}



void UGPEffectComponent::ResetSpeed()
{
	if(GP2Character == nullptr || GP2Character->GetCharacterMovement() == nullptr) return;
	
	GP2Character->GetCharacterMovement()->MaxWalkSpeed = InitBaseSpeed;
	GP2Character->GetCharacterMovement()->MaxWalkSpeedCrouched = InitCrouchSpeed;
	MulticastSpeedUp(InitBaseSpeed, InitCrouchSpeed);
	
}

// server
void UGPEffectComponent::JumpUp(float UpJump, float JumpUpTime)
{
	if(GP2Character == nullptr) return;

	GP2Character->GetWorldTimerManager().SetTimer(JumpUpTimer, this, &UGPEffectComponent::ResetJump, JumpUpTime);

	if(GP2Character->GetCharacterMovement())
	{
		GP2Character->GetCharacterMovement()->JumpZVelocity = UpJump;
	}
	MulticastJumpUp_Implementation(UpJump);
}

void UGPEffectComponent::ResetJump()
{
	if(GP2Character->GetCharacterMovement())
	{
		GP2Character->GetCharacterMovement()->JumpZVelocity = InitJump;
	}
	MulticastJumpUp_Implementation(InitJump);
}

void UGPEffectComponent::MulticastJumpUp_Implementation(float UpJump)
{
	if(GP2Character && GP2Character->GetCharacterMovement())
	{
		GP2Character->GetCharacterMovement()->JumpZVelocity = UpJump;
	}
}

// Client
void UGPEffectComponent::MulticastSpeedUp_Implementation(float BaseSpeed, float CrouchSpeed)
{
	if(GP2Character && GP2Character->GetCharacterMovement())
	{
		GP2Character->GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
		GP2Character->GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	}
	
}



