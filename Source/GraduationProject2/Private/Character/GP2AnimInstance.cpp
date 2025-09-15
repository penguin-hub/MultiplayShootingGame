// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/GP2AnimInstance.h"

#include "Character/GP2Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Weapon/GPWeapon.h"

void UGP2AnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	GP2Character = Cast<AGP2Character>(TryGetPawnOwner());
}

void UGP2AnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if(GP2Character == nullptr)
	{
		GP2Character = Cast<AGP2Character>(TryGetPawnOwner());
	}
	if(GP2Character == nullptr) return;

	FVector Velocity = GP2Character->GetVelocity();
	Velocity.Z = 0.f;
	Speed = Velocity.Size();

	bIsInAir = GP2Character->GetCharacterMovement()->IsFalling();

	bIsAccelerating = GP2Character->GetCharacterMovement()->GetCurrentAcceleration().Size() > 0.f ? true : false;

	bWeaponEquipped = GP2Character->IsWeaponEquipped();

	EquippedWeapon = GP2Character->GetEquippedWeapon();
	
	bIsCrouched = GP2Character->bIsCrouched;
	bAiming = GP2Character->IsAiming();

	TurningInPlace = GP2Character->GetTurningInPlace();

	bRotateRootBone = GP2Character->ShouldRotateRootBone();

	bElimmed = GP2Character->IsElimmed();

	FRotator AimRotation = GP2Character->GetBaseAimRotation();
	//UE_LOG(LogTemp, Warning, TEXT("AimRotation Yaw %f: "), AimRotation.Yaw);
	FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(GP2Character->GetVelocity());
	//UE_LOG(LogTemp, Warning, TEXT("AimRotation Yaw %f: "), MovementRotation.Yaw);
	
	// -180 180 전환을 위한 Interplate
	FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation);
	DeltaRotation = FMath::RInterpTo(DeltaRotation, DeltaRot, DeltaSeconds, 6.f);
	// Offset Yaw
	YawOffset = DeltaRotation.Yaw;

	//Lean
	CharacterRotationLastFrame = CharacterRotation;
	CharacterRotation = GP2Character->GetActorRotation();
	const FRotator Delta = UKismetMathLibrary::NormalizedDeltaRotator(CharacterRotation, CharacterRotationLastFrame);
	const float Target = Delta.Yaw / DeltaSeconds;
	const float Interp = FMath::FInterpTo(Lean, Target, DeltaSeconds, 6.f);
	Lean = FMath::Clamp(Interp, -90.f, 90.f);

	AO_Yaw = GP2Character->GetAO_Yaw();
	AO_Pitch = GP2Character->GetAO_Pitch();
	if(bWeaponEquipped && EquippedWeapon && EquippedWeapon->GetWeaponMesh() && GP2Character->GetMesh())
	{
		LeftHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("LeftHandSocket"), RTS_World);
		//World space -> Bone Space
		FVector OutPosition;
		FRotator OutRotation;
		GP2Character->GetMesh()->TransformToBoneSpace(FName("Hand_R"), LeftHandTransform.GetLocation(), FRotator::ZeroRotator, OutPosition, OutRotation);
		LeftHandTransform.SetLocation(OutPosition);
		LeftHandTransform.SetRotation(FQuat(OutRotation));

		
		if(GP2Character->IsLocallyControlled()) //다른 플레이어들에겐 별로 안 중요해서 Bandwidth 절약 차원
		{
			bLocallyControlled = true;
			//FTransform RightHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("hand_r"), RTS_World);
			FTransform RightHandTransform = GP2Character->GetMesh()->GetSocketTransform(FName("Hand_R"), RTS_World);
			FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(RightHandTransform.GetLocation(), GP2Character->GetHitTarget());
			LookAtRotation.Roll = LookAtRotation.Roll + 180.f;
			RightHandRotation = FMath::RInterpTo(RightHandRotation, LookAtRotation, DeltaSeconds, 30.f);
		}
		
		
		//무기의 끝 방향이 조준점을 향하도록 설정
		FTransform MuzzleTipTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("MuzzleFlash"), RTS_World);
		FVector MuzzleX(FRotationMatrix(MuzzleTipTransform.GetRotation().Rotator()).GetUnitAxis(EAxis::X));

		/*
		DrawDebugLine(GetWorld(), MuzzleTipTransform.GetLocation(), MuzzleTipTransform.GetLocation() + MuzzleX * 1000.f, FColor::Red);
		DrawDebugLine(GetWorld(), MuzzleTipTransform.GetLocation(),  GP2Character->GetHitTarget(), FColor::Orange);
		*/

		/*
		bUseFABRIK = BlasterCharacter->GetCombatState() == ECombatState::ECS_Unoccupied;
		bool bFABRIKOverride = BlasterCharacter->IsLocallyControlled() &&
			BlasterCharacter->GetCombatState() != ECombatState::ECS_ThrowingGrenade && BlasterCharacter->bFinishedSwapping;
		if(bFABRIKOverride)
		{
			bUseFABRIK = !BlasterCharacter->IsLocallyReloading();
		}
		bUseAimOffset =  BlasterCharacter->GetCombatState() == ECombatState::ECS_Unoccupied && !BlasterCharacter->GetDisableGameplay();
		bTransFormRightHand =  BlasterCharacter->GetCombatState() == ECombatState::ECS_Unoccupied && !BlasterCharacter->GetDisableGameplay();
		*/
	}

	bUseFABRIK = GP2Character->GetCombatState() == ECombatState::ECS_Unoccupied;
	if(GP2Character->IsLocallyControlled() && GP2Character->GetCombatState() != ECombatState::ECS_ThrowingGrenade && GP2Character->bFinishSwap)
	{
		bUseFABRIK = !GP2Character->IsLocallyReloading();
	}
	bUseAimOffset = GP2Character->GetCombatState() == ECombatState::ECS_Unoccupied && !GP2Character->GetDisableGameplay();
	bTransformRightHand = GP2Character->GetCombatState() == ECombatState::ECS_Unoccupied && !GP2Character->GetDisableGameplay();
}
