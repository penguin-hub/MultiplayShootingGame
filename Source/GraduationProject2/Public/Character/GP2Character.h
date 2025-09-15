// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/TimelineComponent.h"
#include "GameFramework/Character.h"
#include "GP2Types/CombatState.h"
#include "GP2Types/TurningInPlace.h"
#include "GraduationProject2/Public/Interface/CrosshairInterface.h"
#include "GP2Character.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UGPQuit;
class UGPLagCompensationComponent;
class UBoxComponent;
class UGPEffectComponent;
class AGP2PlayerState;
class UCombatComponent;
class AGPWeapon;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;
class AGP2PlayerController;
struct FInputActionValue;
class UGPQuit;
class USkeletalMesh;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitGame);

UCLASS()
class GRADUATIONPROJECT2_API AGP2Character : public ACharacter, public ICrosshairInterface
{
	GENERATED_BODY()

public:
	AGP2Character();
	void RotateInPlace(float DeltaTime);

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	//Variables Replicating 을 위해 필요한 오버라이드 함수
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitializeComponents() override;

	// MMontage 플레이
	void PlayFireMontage(bool bAiming);
	void PlayReloadMontage();
	void PlayElimMontage();
	void PlayThrowGrenadeMontage();
	void PlaySwapMontage();
	
	virtual void Destroyed() override;

	void UpdateHUDHealth();
	void UpdateHUDShield();
	void UpdateHUDAmmo();

	virtual void OnRep_ReplicatedMovement() override;

	void Elim(bool bPlayerQuitGame); //서버에서만 실행
	UFUNCTION(NetMulticast, Reliable)
	void MulticastElim(bool bPlayerQuitGame);
	
	//카메라 돌려 보는 것만 가능
	UPROPERTY(Replicated)
	bool bDisableGameplay = false;
	
	UFUNCTION(BlueprintImplementableEvent)
	void ShowScopeWidget(bool bShowScope);

	void SpawnDefaultWeapon();

	UPROPERTY()
	TMap<FName, UBoxComponent*> HitCollisionBoxes;
	
	// Hit Boxes for Server Side Rewind
	UPROPERTY(EditAnywhere)
	UBoxComponent* head;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Pelvis;
	UPROPERTY(EditAnywhere)
	UBoxComponent* spine_02;
	UPROPERTY(EditAnywhere)
	UBoxComponent* spine_03;
	UPROPERTY(EditAnywhere)
	UBoxComponent* UpperArm_L;
	UPROPERTY(EditAnywhere)
	UBoxComponent* UpperArm_R;
	UPROPERTY(EditAnywhere)
	UBoxComponent* lowerarm_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* lowerarm_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Hand_L;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Hand_R;
	UPROPERTY(EditAnywhere)
	UBoxComponent* BackSocket;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Thigh_L;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Thigh_R;
	UPROPERTY(EditAnywhere)
	UBoxComponent* calf_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* calf_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Foot_L;
	UPROPERTY(EditAnywhere)
	UBoxComponent* Foot_R;
	UPROPERTY(EditAnywhere)
	USkeletalMesh* BackPackS;
	bool bFinishSwap = false;
	
	UFUNCTION(Server, Reliable) // Quit 사실을 서버에게 알림
	void ServerQuitGame();
	FOnQuitGame OnQuitGame;
	UFUNCTION(NetMulticast, Reliable)
	void MulticastLeader();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastNotLeader();
protected:
	virtual void BeginPlay() override;
	virtual void Jump() override;

	void CalculateAO_Pitch();
	
	void PlayHitReactMontage();
	//Damage 이벤트에 Binding 될 함수
	UFUNCTION()
	void ReceiveDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, class AController* InstigatorController, AActor* DamageCauser);
	
	// poll for any relevant classes and initialize our HUD
	void PollInit();
private:
	UPROPERTY(VisibleAnywhere)
	class USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere)
	class UCameraComponent* Camera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(AllowPrivateAccess = "true"))
	class UWidgetComponent* OverheadWidget;

	//Overlap 된 Weapon
	UPROPERTY(ReplicatedUsing=OnRep_OverlappingWeapon)
	AGPWeapon* OverlappingWeapon;

	UFUNCTION()
	void OnRep_OverlappingWeapon(AGPWeapon* LastWeapon);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(AllowPrivateAccess = "true"))
	UCombatComponent* CombatComponent;

	UPROPERTY(VisibleAnywhere)
	UGPEffectComponent* EffectComponent;
	UPROPERTY(VisibleAnywhere)
	UGPLagCompensationComponent* LagCompensationComponent;

	//클라이언트에서 call, server에서 execute
	UFUNCTION(Server, Reliable)
	void ServerEquipButtonPressed();

	//입력 매핑 컨텍스트 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> GP2Context;

	UPROPERTY()
	AGP2PlayerController* GP2PlayerController;

	//캐릭터 이동 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction;
	//카메라 이동 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Look_Mouse_Action;
	//캐릭터 점프 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Jump_Action;
	//Equip 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Equip_Action;
	//Crouch 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Crouch_Action;
	//Aim 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Aim_Action;
	//Fire 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Fire_Action;
	//Reload 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Reload_Action;
	//ThrowGrenade 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> ThrowGrenade_Action;
	
	//캐릭터 이동 인풋 액션에 바인딩 하기 위한 함수
	void Move(const FInputActionValue& InputActionValue);
	//카메라 이동 인풋 액션에 바인딩 하기 위한 함수
	void Look_Mouse(const FInputActionValue& InputActionValue);
	//Equip 인풋 액션에 바인딩 하기 위한 함수
	void EquipButtonPressed(const FInputActionValue& InputActionValue);
	//Crouch 인풋 액션에 바인딩 하기 위한 함수
	void CrouchButtonPressed(const FInputActionValue& InputActionValue);
	//Aim 인풋 액션에 바인딩 하기 위한 함수
	void AimButtonPressed(const FInputActionValue& InputActionValue);
	void AimButtonReleased(const FInputActionValue& InputActionValue);
	//Fire 인풋 액션에 바인딩 하기 위한 함수
	void FireButtonPressed(const FInputActionValue& InputActionValue);
	void FireButtonReleased(const FInputActionValue& InputActionValue);
	//Reload 액션에 바인딩 하기 위한 함수
	void ReloadButtonPressed(const FInputActionValue& InputActionValue);
	//ThrowGrenade 액션에 바인딩 하기 위한 함수
	void ThrowGrenadeButtonPressed(const FInputActionValue& InputActionValue);
	
	void MoveCharacterByInputAxisVector(FVector2d InputAxisVector);
	
	void BindingFunctionToInputAction();
	void RotateControllerByInputAxisVector(FVector2d InputAxisVector);

	void AimOffset(float DeltaSeconds); //Tick 마다 실행
	void SimProxiesTurn(); //Tick 마다 실행X 루트 본 Rotate X, 네트워크 업데이트는 Tick 보다 느리기 때문
	

	float AO_Yaw;
	//Turn In Place 시에 0으로 보간
	float InterpAO_Yaw;
	float AO_Pitch;
	FRotator StartingAimRotation;

	ETurningInPlace TurningInPlace;
	void TurnInPlace(float DeltaSeconds);
	
	float CalculateSpeed();

	
	float TurnThreshold = 0.5f;
	FRotator ProxyRotationLastFrame;
	FRotator ProxyRotation;
	float ProxyYaw;
	float TimeSinceLastMovementRoplication;

	//애니메이션 몽타주
	UPROPERTY(EditAnywhere)
	UAnimMontage* FireWeaponMontage;

	UPROPERTY(EditAnywhere)
	UAnimMontage* HitReactMontage;

	UPROPERTY(EditAnywhere)
	UAnimMontage* ElimMontage;

	UPROPERTY(EditAnywhere)
	UAnimMontage* ReloadMontage;

	UPROPERTY(EditAnywhere)
	UAnimMontage* ThrowGrenadeMonatge;

	UPROPERTY(EditAnywhere)
	UAnimMontage* SwapMontage;
	
	void HideCharacter();

	UPROPERTY(EditAnywhere)
	float CameraThreshold = 200.f;

	bool bRotateRootBone;

	//Player Health
	UPROPERTY(EditAnywhere)
	float MaxHealth = 100.f;
	UPROPERTY(ReplicatedUsing= OnRep_Health, VisibleAnywhere)
	float Health = 100.f;
	UFUNCTION()
	void OnRep_Health(float LastHealth);

	//Player Shield
	UPROPERTY(EditAnywhere)
	float MaxShield = 100.f;
	UPROPERTY(ReplicatedUsing= OnRep_Shield, EditAnywhere)
	float Shield = 0.f;
	UFUNCTION()
	void OnRep_Shield(float LastShield);

	bool bElimmed = false;

	FTimerHandle ElimTimer; //타이머 후에 캐릭터 리스폰
	UPROPERTY(EditDefaultsOnly)
	float ElimDelay = 3.f;
	void ElimTimerFinished();

	bool bQuitGame = false;
	
	

	//Dissolve Effect
	UPROPERTY(VisibleAnywhere)
	UTimelineComponent* DissolveTimeline;
	FOnTimelineFloat DissolveTrack;
	UPROPERTY(EditAnywhere)
	UCurveFloat* DissolveCurve;
	UFUNCTION()
	void UpdateDissolveMaterial(float DissolveValue);
	void StartDissolve();
	UPROPERTY(VisibleAnywhere)
	UMaterialInstanceDynamic* DynamicDissolveMaterialInstance; //Run time 중에 바꿀 수 있는 다이나믹 인스턴스
	UPROPERTY(EditAnywhere)
	UMaterialInstance* DissolveMaterialInstance; //블루프린트에서 set

	UPROPERTY(EditAnywhere)
	UNiagaraSystem* LeadPlayerEffect;
	UPROPERTY(EditAnywhere)
	UNiagaraComponent* LeadPlayerEffectComponent;
	

	
	UPROPERTY()
	AGP2PlayerState* GP2PlayerState;

	// Grenade
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* AttachedGrenade;

	// Default Weapon
	UPROPERTY(EditAnywhere)
	TSubclassOf<AGPWeapon> DefaultWeaponClass;
public:
	void SetOverlappingWeapon(AGPWeapon* GPWeapon);
	bool IsWeaponEquipped();
	bool IsAiming();

	FORCEINLINE float GetAO_Yaw() const {return AO_Yaw;}
	FORCEINLINE float GetAO_Pitch() const {return AO_Pitch;}
	AGPWeapon* GetEquippedWeapon();
	FORCEINLINE ETurningInPlace GetTurningInPlace() const {return TurningInPlace;}
	FVector GetHitTarget() const;
	FORCEINLINE UCameraComponent* GetCamera() const {return Camera;}
	FORCEINLINE bool ShouldRotateRootBone() const {return  bRotateRootBone;}
	FORCEINLINE bool IsElimmed() const {return bElimmed;}
	FORCEINLINE float GetHealth() const {return Health;}
	FORCEINLINE void SetHealth(float Amount) { Health = Amount;}
	FORCEINLINE float GetMaxHealth() const {return MaxHealth;}
	FORCEINLINE float GetShield() const {return Shield;}
	FORCEINLINE void SetShield(float Amount) { Shield = Amount;}
	FORCEINLINE float GetMaxShield() const {return MaxShield;}
	ECombatState GetCombatState() const;
	FORCEINLINE UCombatComponent* GetCombatComponent() const {return CombatComponent;}
	FORCEINLINE bool GetDisableGameplay() const {return bDisableGameplay;}
	FORCEINLINE UAnimMontage* GetReloadMontage() const {return ReloadMontage;}
	FORCEINLINE UStaticMeshComponent* GetAttachedGrenade() const { return AttachedGrenade;}
	FORCEINLINE UGPEffectComponent* GetEffectComponent() const {return EffectComponent;}
	bool IsLocallyReloading();
	FORCEINLINE UGPLagCompensationComponent* GetLagCompensationComponent() const {return LagCompensationComponent;}
};
