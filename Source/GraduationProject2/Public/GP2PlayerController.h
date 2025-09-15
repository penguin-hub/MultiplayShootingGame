// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GP2PlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class UGPQuit;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHighPingDelegate, bool, PingisHigh);

class AGPGameMode;
class UCharacterOverlay;
class AGPHUD;

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGP2PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	void SetHUDHealth(float Health, float MaxHealth);
	void SetHUDShield(float Shield, float MaxShield);
	void SetHUDScore(float Score);
	void SetHUDDeath(int32 Death);
	void SetHUDWeaponAmmo(int32 Ammo);
	void SetHUDCarriedAmmo(int32 Ammo);
	void SetHUDMatchTime(float Time);
	void SetHUDNotifyTime(float Time);
	void SetHUDGrenadeAmount(int32 Grenade);
	virtual void OnPossess(APawn* InPawn) override;

	void CheckPing(float DeltaSeconds);
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual float GetServerTime(); // 서버의 world clock 과 맞게 조정
	virtual void ReceivedPlayer() override; //서버와 시간 맞출 수 있는 빠른 시간

	void OnMatchStateSet(FName State);
	void HandleMatchHasStarted();
	void HandleCooldown();
	void HandleWaitingToStart();

	float STT = 0.f;

	FHighPingDelegate HighPingDelegate;

	void BroadcastElim(APlayerState* Kill, APlayerState* Death);

	void PollInit();
protected:
	virtual void BeginPlay() override;
	void SetHUDTime(); //Tick 에서 매 프레임 실행
	
	//클라이언트와 서버 시간 조정
	
	UFUNCTION(Server, Reliable) // 클라이언트가 서버의 현재 시간 요청, 클라리언트가 요청할 때의 시간 포함 전달
	void ServerRequestServerTime(float TimeOfClientRequest);
	UFUNCTION(Client, Reliable) // 서버가 클라이언트에게 클라이언트가 요청한 시간과 현재 서버 시간 전달
	void ClientReportServerTime(float TimeOfClientRequest, float TimeServerReceivedClientRequest);

	float ClientServerDelta = 0.f; // 서버와 클라이언트의 시간 차이

	//언제마다 Time 맞추어  ClientServerDelta 업데이트 할 것인지 결정
	UPROPERTY(EditAnywhere) 
	float TimeSyncFrequency = 5.f;
	float TimeSyncRunningTime = 0.f; //TimeSync 후에 얼마나 시간 지났는지 저장

	void CheckTimeSync(float DeltaSeconds);

	UFUNCTION(Server, Reliable)
	void ServerCheckMatchState();

	UFUNCTION(Client, Reliable)
	void ClientJoinMidGame(FName StateOfMatch, float Warmup, float Match, float Cooldown, float StartingTime);

	void HighPingWarning();
	void StopHighPingWarning();

	void QuitToMainMenu();
	UPROPERTY(EditAnywhere, Category= HUD)
	TSubclassOf<class UUserWidget> QuitToMainMenuWidget;
	UPROPERTY()
	UGPQuit* Quit;

	bool bQuitOpen = false;
	UFUNCTION(Client, Reliable)
	void ClientElimInform(APlayerState* Kill, APlayerState* Death);
	
private:
	//입력 매핑 컨텍스트 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> GPContext;
	//Quit 인풋 액션 지정
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> Quit_Action;
	//Quit 액션에 바인딩 하기 위한 함수
	void QuitClicked(const FInputActionValue& InputActionValue);
	virtual void SetupInputComponent() override;
	void AddMappingContextToController(UInputMappingContext* InputMappingContext) const;
	
	UPROPERTY()
	AGPHUD* GPHUD;
	UPROPERTY()
	AGPGameMode* GPGameMode;

	float MatchTime = 0.f;
	float WarmupTime = 0.f;
	float LevelStartingTime = 0.f;
	float CooldownTime = 0.f;
	uint32 CountdownInt = 0;
	
	UPROPERTY(ReplicatedUsing= OnRep_MatchState)
	FName MatchState;
	UFUNCTION()
	void OnRep_MatchState();

	UPROPERTY()
	UCharacterOverlay* CharacterOverlay;
	
	//CharacterOverlay 활성화 안 됐을 때 캐시 용
	float HUDHealth;
	bool bInitHealth = false;
	float HUDMaxHealth;
	float HUDScore;
	bool bInitScore = false;
	int32 HUDDeath;
	bool bInitDeath = false;
	int32 HUDGrenade;
	bool bInitGrenade = false;
	float HUDShield;
	bool bInitShield = false;
	float HUDMaxShield;
	float HUDCarriedAmmo;
	bool bInitCarriedAmmo = false;
	float HUDWeaponAmmo;
	bool bInitWeaponAMmo = false;
	// Warning 이후에 지난 시간 추적
	float HighPingRunningTime = 0.f;
	// Warning 보여주는 시간
	UPROPERTY(EditAnywhere)
	float HighPingDuration = 5.f;
	float PingAnimationRunningTime = 0.f;
	// 언제 마다 Ping 을 확인할 것인지
	UPROPERTY(EditAnywhere)
	float CheckPingFrequency = 10.f;
	UFUNCTION(Server, Reliable)
	void ServerReportPingStatus(bool isHighPing);
	UPROPERTY(EditAnywhere)
	float HighPing = 500.f;
};
