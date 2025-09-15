// Fill out your copyright notice in the Description page of Project Settings.


#include "GP2PlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Character/GP2Character.h"
#include "Component/CombatComponent.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/GameMode.h"
#include "GameMode/GPGameMode.h"
#include "GameState/GPGameState.h"
#include "HUD/CharacterOverlay.h"
#include "HUD/GPHUD.h"
#include "HUD/GPQuit.h"
#include "HUD/Notify.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PlayerState/GP2PlayerState.h"

class UEnhancedInputLocalPlayerSubsystem;

void AGP2PlayerController::BeginPlay()
{
	Super::BeginPlay();

	//매핑 컨텍스트 추가, 플레이어 컨트롤러가 데이터 받아오기 위해
	AddMappingContextToController(GPContext);
	
	ServerCheckMatchState();
	
}

void AGP2PlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGP2PlayerController, MatchState);
}

void AGP2PlayerController::SetHUDHealth(float Health, float MaxHealth)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;

	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->HealthBar && GPHUD->CharacterOverlay->HealthText)
	{
		const float HealthPercent = Health/MaxHealth;
		GPHUD->CharacterOverlay->HealthBar->SetPercent(HealthPercent);
		FString HealthText = FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth));
		GPHUD->CharacterOverlay->HealthText->SetText(FText::FromString(HealthText));
	}
	else
	{
		bInitHealth = true;
		HUDHealth = Health;
		HUDMaxHealth = MaxHealth;
	}
}

void AGP2PlayerController::SetHUDShield(float Shield, float MaxShield)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;

	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->ShieldBar && GPHUD->CharacterOverlay->ShieldText)
	{
		const float ShieldPercent = Shield/MaxShield;
		GPHUD->CharacterOverlay->ShieldBar->SetPercent(ShieldPercent);
		FString ShieldText = FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Shield), FMath::CeilToInt(MaxShield));
		GPHUD->CharacterOverlay->ShieldText->SetText(FText::FromString(ShieldText));
	}
	else
	{
		bInitShield = true;
		HUDShield = Shield;
		HUDMaxShield = MaxShield;
	}
}

void AGP2PlayerController::SetHUDScore(float Score)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->ScoreAmount)
	{
		 FString ScoreText = FString::Printf(TEXT("%d"), FMath::FloorToInt(Score));
		GPHUD->CharacterOverlay->ScoreAmount->SetText(FText::FromString(ScoreText));
	}
	else
	{
		bInitScore = true;
		HUDScore = Score;
	}
}

void AGP2PlayerController::SetHUDDeath(int32 Death)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->DeathAmount)
	{
		FString DeathText = FString::Printf(TEXT("%d"), Death);
		GPHUD->CharacterOverlay->DeathAmount->SetText(FText::FromString(DeathText));
	}
	else
	{
		bInitDeath = true;
		HUDDeath = Death;
	}
		
}

void AGP2PlayerController::SetHUDWeaponAmmo(int32 Ammo)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->WeaponAmmoAmount)
	{
		FString AmmoText = FString::Printf(TEXT("%d"), Ammo);
		GPHUD->CharacterOverlay->WeaponAmmoAmount->SetText(FText::FromString(AmmoText));
	}
	else
	{
		bInitWeaponAMmo = true;
		HUDWeaponAmmo = Ammo;
	}
}

void AGP2PlayerController::SetHUDCarriedAmmo(int32 Ammo)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->CarriedAmmoAmount)
	{
		FString AmmoText = FString::Printf(TEXT("%d"), Ammo);
		GPHUD->CharacterOverlay->CarriedAmmoAmount->SetText(FText::FromString(AmmoText));
	}
	else
	{
		bInitCarriedAmmo = true;
		HUDCarriedAmmo = Ammo;
	}
}

void AGP2PlayerController::SetHUDMatchTime(float Time)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->MatchTimeText)
	{
		if(Time < 0.f)
		{
			GPHUD->CharacterOverlay->MatchTimeText->SetText(FText());
			return;
		}
		int32 Minute = FMath::FloorToInt(Time / 60.f);
		int32 Second = Time - Minute * 60;

		
		FString TimeText = FString::Printf(TEXT("%02d:%02d"), Minute, Second);
		GPHUD->CharacterOverlay->MatchTimeText->SetText(FText::FromString(TimeText));
	}
}

void AGP2PlayerController::SetHUDNotifyTime(float Time)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->Notify && GPHUD->Notify->WarmupTime)
	{
		if(Time < 0.f)
		{
			GPHUD->Notify->WarmupTime->SetText(FText());
			return;
		}
		
		int32 Minute = FMath::FloorToInt(Time / 60.f);
		int32 Second = Time - Minute * 60;

		
		FString TimeText = FString::Printf(TEXT("%02d:%02d"), Minute, Second);
		GPHUD->Notify->WarmupTime->SetText(FText::FromString(TimeText));
	}
}

void AGP2PlayerController::SetHUDGrenadeAmount(int32 Grenade)
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->GrenadeAmount)
	{
		FString Amount = FString::Printf(TEXT("%d"), Grenade);
		GPHUD->CharacterOverlay->GrenadeAmount->SetText(FText::FromString(Amount));
	}
	else
	{
		
		bInitGrenade = true;
		HUDGrenade = Grenade;
	}
}

//Tick 마다 실행
void AGP2PlayerController::SetHUDTime()
{
	float TimeLeft = 0.f;
	if(MatchState == MatchState::WaitingToStart)
	{
		TimeLeft = WarmupTime - GetServerTime() + LevelStartingTime;
	}
	else if(MatchState == MatchState::InProgress)
	{
		TimeLeft = WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
	}
	else if(MatchState == MatchState::Cooldown)
	{
		TimeLeft = CooldownTime + WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
	}
	// MatchTime - 게임 시작하고 나서 흐른 시간
	uint32 SecondsLeft = FMath::CeilToInt(TimeLeft);

	
	//서버라면 직접 접근
	if(HasAuthority())
	{
		GPGameMode = GPGameMode == nullptr ? Cast<AGPGameMode>(UGameplayStatics::GetGameMode(this)) : GPGameMode;
		if(GPGameMode)
		{
			SecondsLeft = FMath::CeilToInt(GPGameMode->GetCountdownTime() + LevelStartingTime);
		}
	}
	
	//초가 바뀌었을 때에만 HUD Set
	if(CountdownInt != SecondsLeft)
	{
		if(MatchState == MatchState::WaitingToStart || MatchState == MatchState::Cooldown)
		{
			SetHUDNotifyTime(SecondsLeft);
		}
		if(MatchState == MatchState::InProgress)
		{
			SetHUDMatchTime(SecondsLeft);
		}
		
	}
	CountdownInt = SecondsLeft;
}

//Tick 함수에서 실행
void AGP2PlayerController::PollInit()
{
	if(CharacterOverlay == nullptr)
	{
		if(GPHUD && GPHUD->CharacterOverlay)
		{
			CharacterOverlay = GPHUD->CharacterOverlay;
			if(CharacterOverlay)
			{
				if(bInitHealth)
				{
					SetHUDHealth(HUDHealth, HUDMaxHealth);
				}
				
				if(bInitShield)
				{
					SetHUDShield(HUDShield, HUDMaxShield);
				}
				if(bInitScore)
				{
					SetHUDScore(HUDScore);
				}
					
				if(bInitDeath)
				{
					SetHUDDeath(HUDDeath);
				}
					
				if(bInitCarriedAmmo)
				{
					SetHUDCarriedAmmo(HUDCarriedAmmo);
				}
					
				if(bInitWeaponAMmo)
				{
					SetHUDWeaponAmmo(HUDWeaponAmmo);
				}
				
				AGP2Character* GP2Character = Cast<AGP2Character>(GetPawn());
				if(GP2Character && GP2Character->GetCombatComponent())
				{
					if(bInitGrenade)
						SetHUDGrenadeAmount(GP2Character->GetCombatComponent()->GetGrenade());
				}
			}
		}
	}
	
	
	
}


void AGP2PlayerController::ServerRequestServerTime_Implementation(float TimeOfClientRequest)
{
	//클라이언트가 서버에게 요청
	//서버는 현재 시간 주면 된다
	float ServerTimeOfReceipt = GetWorld()->GetTimeSeconds();
	ClientReportServerTime(TimeOfClientRequest, ServerTimeOfReceipt);
	
}

void AGP2PlayerController::ClientReportServerTime_Implementation(float TimeOfClientRequest,
	float TimeServerReceivedClientRequest)
{
	//클라이언트가 받고 나서 RTT 계산
	float RTT = GetWorld()->GetTimeSeconds() - TimeOfClientRequest;
	STT = 0.5f * RTT;
	float CurrentServerTime = TimeServerReceivedClientRequest + STT;
	// ClientServerDelta 값 계산
	ClientServerDelta = CurrentServerTime - GetWorld()->GetTimeSeconds();
}

float AGP2PlayerController::GetServerTime()
{
	//서버라면 서버의 시간 전달
	if(HasAuthority()) return GetWorld()->GetTimeSeconds();
	//클라이언트라면 조정한 값 전달
	else
	{
		return GetWorld()->GetTimeSeconds() + ClientServerDelta;
	}
	
}

void AGP2PlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();

	if(IsLocalController())
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
	}
}

//GameMode 에서 MatchState 바뀔 때 실행
void AGP2PlayerController::OnMatchStateSet(FName State)
{
	//서버
	//Replicated
	MatchState = State;
	if(MatchState == MatchState::WaitingToStart)
	{
		HandleWaitingToStart();
	}
	if(MatchState == MatchState::InProgress)
	{
		HandleMatchHasStarted();
	}
	else if(MatchState == MatchState::Cooldown)
	{
		HandleCooldown();
	}
	
}

//Client
void AGP2PlayerController::OnRep_MatchState()
{
	if(HasAuthority()) return;
	if(MatchState == MatchState::InProgress)
	{
		HandleMatchHasStarted();
	}
	else if(MatchState == MatchState::Cooldown)
	{
		HandleCooldown();
	}
}



void AGP2PlayerController::HandleMatchHasStarted()
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD)
	{
		if(GPHUD->CharacterOverlay == nullptr)
		{
			GPHUD->AddCharacterOverlay();
		}
			
		if(GPHUD->Notify)
		{
			GPHUD->Notify->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void AGP2PlayerController::HandleCooldown()
{
	//캐릭터 오버레이 안 보이고 다시 Notify 보이게 한다.
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD && GPHUD->CharacterOverlay)
	{
		GPHUD->CharacterOverlay->RemoveFromParent();
		
		if(!GPHUD->Notify)
		{
			GPHUD->AddNotify();
		}
		if(GPHUD->Notify && GPHUD->Notify->NotifyText && GPHUD->Notify->InfoText)
		{
			
			GPHUD->Notify->SetVisibility(ESlateVisibility::Visible);
			FString NotifyText("New Match Starts In: ");
			GPHUD->Notify->NotifyText->SetText(FText::FromString(NotifyText));

			AGPGameState* GPGameState = Cast<AGPGameState>(UGameplayStatics::GetGameState(this));
			AGP2PlayerState* GP2PlayerState = GetPlayerState<AGP2PlayerState>();
			if(GPGameState && GP2PlayerState)
			{
				TArray<AGP2PlayerState*> TopPlayers = GPGameState->TopScoringPlayers;
				FString InfoTextString;
				if(TopPlayers.Num() == 0)
				{
					InfoTextString = FString("No Winner");
				}
				else if(TopPlayers.Num() == 1 && TopPlayers[0] == GP2PlayerState)
				{
					InfoTextString = FString("You are Winner");
				}
				else if(TopPlayers.Num() == 1)
				{
					InfoTextString = FString::Printf(TEXT("Winner: \n%s"), *TopPlayers[0]->GetPlayerName());
				}
				else if(TopPlayers.Num() > 1)
				{
					InfoTextString = FString("Players tied for the win: \n");
					for(auto TiedPlayer : TopPlayers)
					{
						InfoTextString.Append(FString::Printf(TEXT("%s\n"), *TiedPlayer->GetPlayerName()));
					}
				}
				GPHUD->Notify->InfoText->SetText(FText::FromString(InfoTextString));
			}
		}
	}

	AGP2Character* Gp2Character = Cast<AGP2Character>(GetPawn());
	if(Gp2Character && Gp2Character->GetCombatComponent())
	{
		Gp2Character->bDisableGameplay = true;
		Gp2Character->GetCombatComponent()->FireButtonPressed(false);
	}
}

void AGP2PlayerController::HandleWaitingToStart()
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
	if(GPHUD)
	{
		if(GPHUD->Notify)
		{
			GPHUD->Notify->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			GPHUD->AddNotify();
			GPHUD->Notify->SetVisibility(ESlateVisibility::Visible);
		}
	}
}


void AGP2PlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	AGP2Character* GP2Character = Cast<AGP2Character>(InPawn);
	if(GP2Character)
	{
		SetHUDHealth(GP2Character->GetHealth(), GP2Character->GetMaxHealth());
	}
}

void AGP2PlayerController::CheckTimeSync(float DeltaSeconds)
{
	TimeSyncRunningTime += DeltaSeconds;
	if(IsLocalController() && TimeSyncRunningTime > TimeSyncFrequency)
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
		TimeSyncRunningTime = 0.f;
	}
}

void AGP2PlayerController::HighPingWarning()
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;

	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->HighPingImage && GPHUD->CharacterOverlay->HighPingAnimation)
	{
		GPHUD->CharacterOverlay->HighPingImage->SetOpacity(1.f);
		GPHUD->CharacterOverlay->PlayAnimation(GPHUD->CharacterOverlay->HighPingAnimation, 0.f, 5);
	}
}

void AGP2PlayerController::StopHighPingWarning()
{
	GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;

	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->HighPingImage && GPHUD->CharacterOverlay->HighPingAnimation)
	{
		GPHUD->CharacterOverlay->HighPingImage->SetOpacity(0.f);
		if(GPHUD->CharacterOverlay->IsAnimationPlaying(GPHUD->CharacterOverlay->HighPingAnimation))
		{
			GPHUD->CharacterOverlay->StopAnimation(GPHUD->CharacterOverlay->HighPingAnimation);
		}
	}
}

void AGP2PlayerController::BroadcastElim(APlayerState* Kill, APlayerState* Death)
{
	ClientElimInform(Kill, Death);
}

void AGP2PlayerController::ClientElimInform_Implementation(APlayerState* Kill, APlayerState* Death)
{
	APlayerState* Self = GetPlayerState<APlayerState>();
	if(Kill && Death && Self)
	{
		GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GetHUD()) : GPHUD;
		if(GPHUD)
		{
			if(Kill == Self && Death != Self)
			{
				GPHUD->AddInformAnnouncement("You", Death->GetPlayerName());
				return;
			}
			if(Death == Self && Kill != Self)
			{
				GPHUD->AddInformAnnouncement(Kill->GetPlayerName(), "you");
				return;
			}
			if(Kill == Death && Kill == Self)
			{
				GPHUD->AddInformAnnouncement("You", "yourself");
				return;
			}
			if(Kill == Death && Kill != Self)
			{
				GPHUD->AddInformAnnouncement(Kill->GetPlayerName(), "themselves");
				return;
			}
			GPHUD->AddInformAnnouncement(Kill->GetPlayerName(), Death->GetPlayerName());
		}
	}
}

void AGP2PlayerController::QuitClicked(const FInputActionValue& InputActionValue)
{
	QuitToMainMenu();
}


// Quit 버튼 눌렀을 때 실행
void AGP2PlayerController::QuitToMainMenu()
{
	// Quit 하여 메인 메뉴로 나가는 위젯을 보여준다.
	if(QuitToMainMenuWidget == nullptr) return;
	if(Quit == nullptr && this)
	{
		Quit = CreateWidget<UGPQuit>(this, QuitToMainMenuWidget);
	}
	if(Quit)
	{
		// 버튼 눌렀으므로 값 체인지
		bQuitOpen = !bQuitOpen;
		if(bQuitOpen)
		{
			Quit->MenuSetup();
		}
		else
		{
			Quit->MenuTearDown();
		}
	}
}

void AGP2PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	//플레이어컨트롤러의 변수 InputComponent 를 위한 Enhanced Input 을 위한 변수로 변경
	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	//Move 함수가 MoveAction 에 바인딩 됨
	EnhancedInputComponent->BindAction(Quit_Action, ETriggerEvent::Started, this, &AGP2PlayerController::QuitClicked);
}

void AGP2PlayerController::AddMappingContextToController(UInputMappingContext* InputMappingContext) const
{
	/*
	check(InputMappingContext);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	check(Subsystem);
	Subsystem->AddMappingContext(InputMappingContext, 0);
	*/
}


//server rpc
void AGP2PlayerController::ServerCheckMatchState_Implementation()
{
	AGPGameMode* GameMode = Cast<AGPGameMode>(UGameplayStatics::GetGameMode(this));
	if(GameMode)
	{
		WarmupTime = GameMode->WarmupTime;
		MatchTime = GameMode->MatchTime;
		CooldownTime = GameMode->CooldownTime;
		LevelStartingTime = GameMode->LevelStartingTime;
		MatchState = GameMode->GetMatchState();
		
		ClientJoinMidGame(MatchState, WarmupTime, MatchTime, CooldownTime, LevelStartingTime);
	}
}
//client rpc
void AGP2PlayerController::ClientJoinMidGame_Implementation(FName StateOfMatch, float Warmup, float Match, float Cooldown, float StartingTime)
{
	WarmupTime = Warmup;
	MatchTime = Match;
	CooldownTime = Cooldown;
	LevelStartingTime = StartingTime;
	MatchState = StateOfMatch;
	OnMatchStateSet(MatchState); //rep 이후에 이 함수 실행될 때를 대비

	if(GPHUD && MatchState == MatchState::WaitingToStart)
	{
		GPHUD->AddNotify();
	}
}

void AGP2PlayerController::CheckPing(float DeltaSeconds)
{
	HighPingRunningTime += DeltaSeconds;
	if(HighPingRunningTime > CheckPingFrequency)
	{
		//UE_LOG(LogTemp, Warning, TEXT("Ping: %d"), PlayerState->GetPing()*4)
		PlayerState = PlayerState == nullptr ? GetPlayerState<APlayerState>() : PlayerState;
		if(PlayerState)
		{
			// uint8 으로 압축된 값 반환되기에 4를 곱해 원래 값 복원
			if(PlayerState->GetCompressedPing()*4 > HighPing)
			{
				// 현재의 Ping 이 정해진 값 HighPing 보다 높다면 Warning
				HighPingWarning();
				PingAnimationRunningTime = 0.f;
				ServerReportPingStatus(true);
			}
			else
			{
				ServerReportPingStatus(false);
			}
		}
		HighPingRunningTime = 0.f;
	}
	if(GPHUD && GPHUD->CharacterOverlay && GPHUD->CharacterOverlay->HighPingAnimation && GPHUD->CharacterOverlay->IsAnimationPlaying(GPHUD->CharacterOverlay->HighPingAnimation))
	{
		PingAnimationRunningTime += DeltaSeconds;
		if(PingAnimationRunningTime > HighPingDuration)
		{
			StopHighPingWarning();
		}
	}
}

void AGP2PlayerController::ServerReportPingStatus_Implementation(bool isHighPing)
{
	HighPingDelegate.Broadcast(isHighPing);
}

void AGP2PlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SetHUDTime();

	//TimeSyncFrequency 마다 RPC 보내 ClientServerDelta 값 조정
	CheckTimeSync(DeltaSeconds);
	
	PollInit();

	CheckPing(DeltaSeconds);
	
}




