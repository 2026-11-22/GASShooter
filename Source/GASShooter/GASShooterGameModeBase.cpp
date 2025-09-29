// Copyright 2024 Dan Kestranek.

/**
 * GASShooter游戏模式实现文件
 * 负责管理游戏核心流程，包括英雄重生、死亡处理和游戏规则
 */

#include "GASShooterGameModeBase.h"
#include "Engine/World.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "Player/GSPlayerController.h"
#include "Player/GSPlayerState.h"
#include "GameFramework/SpectatorPawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

/**
 * 构造函数，初始化游戏模式的默认设置
 * 设置重生延迟时间和英雄角色类
 */
AGASShooterGameModeBase::AGASShooterGameModeBase()
{
	// 设置英雄死亡后重生的延迟时间为5秒
	RespawnDelay = 5.0f;

	// 从Content目录加载英雄角色类
	// 路径指向游戏内容中的英雄角色蓝图类
	HeroClass = StaticLoadClass(UObject::StaticClass(), nullptr, TEXT("/Game/GASShooter/Characters/Hero/BP_HeroCharacter.BP_HeroCharacter_C"));
	if (!HeroClass)
	{
		// 如果未能找到英雄类，输出错误日志
		// 提示开发者可能需要更新路径引用
		UE_LOG(LogTemp, Error, TEXT("%s() Failed to find HeroClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
	}
}

/**
 * 处理英雄死亡事件，将玩家转换为观察者模式并设置重生计时器
 * @param Controller 死亡英雄的控制器，用于控制重生过程和UI显示
 */
void AGASShooterGameModeBase::HeroDied(AController* Controller)
{
	// 设置生成参数，调整碰撞处理方式以便始终能够生成
	// 使用AdjustIfPossibleButAlwaysSpawn确保在任何情况下都能生成观察者角色
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	
	// 在英雄死亡位置生成一个观察者角色，让玩家能够在重生前继续观察游戏
	ASpectatorPawn* SpectatorPawn = GetWorld()->SpawnActor<ASpectatorPawn>(SpectatorClass, Controller->GetPawn()->GetActorTransform(), SpawnParameters);

	// 让控制器解除对原角色的控制，并控制观察者角色
	// 这一步将玩家视角从死亡角色切换到观察者角色
	Controller->UnPossess();
	Controller->Possess(SpectatorPawn);

	// 设置重生计时器，在指定延迟时间后重生英雄
	FTimerHandle RespawnTimerHandle;
	FTimerDelegate RespawnDelegate;

	// 创建重生委托，在延迟后调用RespawnHero函数
	// 绑定当前对象的RespawnHero方法，并传入控制器参数
	RespawnDelegate = FTimerDelegate::CreateUObject(this, &AGASShooterGameModeBase::RespawnHero, Controller);
	GetWorldTimerManager().SetTimer(RespawnTimerHandle, RespawnDelegate, RespawnDelay, false);

	// 如果是玩家控制器，设置重生倒计时UI，让玩家知道何时能够重生
	AGSPlayerController* PC = Cast<AGSPlayerController>(Controller);
	if (PC)
	{
		PC->SetRespawnCountdown(RespawnDelay);
	}
}

/**
 * 游戏开始时执行的初始化逻辑
 * 主要功能是查找敌人英雄出生点，为后续AI角色重生做准备
 */
void AGASShooterGameModeBase::BeginPlay()
{
	// 调用父类的BeginPlay函数，确保基础游戏模式逻辑正确执行
	Super::BeginPlay();

	// 获取场景中的所有Actor，用于查找敌人出生点
	TArray<AActor*> Actors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActor::StaticClass(), Actors);
	
	// 遍历所有Actor，查找名为"EnemyHeroSpawn"的Actor作为敌人出生点
	for (AActor* Actor : Actors)
	{
		// 查找名为 "EnemyHeroSpawn" 的Actor作为敌人出生点
		// 这个名称应该在编辑器中预先设置好
		if (Actor->GetName() == FString("EnemyHeroSpawn"))
		{
			EnemySpawnPoint = Actor;
			break;
		}
	}

	// 如果未找到敌人出生点，输出错误日志
	// 这通常表示地图中缺少必要的游戏元素
	if (!EnemySpawnPoint)
	{
		UE_LOG(LogTemp, Error, TEXT("%s EnemySpawnPoint is null."), *FString(__FUNCTION__));
	}
}

/**
 * 重生英雄角色，根据控制器类型选择不同的重生位置
 * @param Controller 要重生的英雄的控制器，可以是玩家控制器或AI控制器
 */
void AGASShooterGameModeBase::RespawnHero(AController* Controller)
{
	// 检查控制器是否有效，避免处理无效控制器导致的运行时错误
	if (!IsValid(Controller))
	{
		return;
	}

	// 判断是玩家控制器还是AI控制器，分别处理重生逻辑
	// 玩家和AI角色使用不同的出生点和重生逻辑
	if (Controller->IsPlayerController())
	{
		// 重生玩家英雄：使用玩家出生点系统查找合适的出生位置
		AActor* PlayerStart = FindPlayerStart(Controller);

		// 设置生成参数，确保角色能够顺利生成
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		// 在玩家出生点生成新的英雄角色
		AGSHeroCharacter* Hero = GetWorld()->SpawnActor<AGSHeroCharacter>(HeroClass, PlayerStart->GetActorLocation(), PlayerStart->GetActorRotation(), SpawnParameters);

		// 销毁原有的观察者角色并让控制器控制新生成的英雄
		// 这一系列操作确保玩家能够无缝地从观察者模式切换回游戏
		APawn* OldSpectatorPawn = Controller->GetPawn();
		Controller->UnPossess();
		OldSpectatorPawn->Destroy();
		Controller->Possess(Hero);
		
		// 设置玩家控制器的旋转角度，使玩家视角与出生点方向一致
		AGSPlayerController* PC = Cast<AGSPlayerController>(Controller);
		if (PC)
		{
			PC->ClientSetControlRotation(PlayerStart->GetActorRotation());
		}
	}
	else
	{
		// 重生AI英雄：使用预设的敌人出生点
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		// 在敌人出生点生成新的英雄角色
		AGSHeroCharacter* Hero = GetWorld()->SpawnActor<AGSHeroCharacter>(HeroClass, EnemySpawnPoint->GetActorTransform(), SpawnParameters);

		// 销毁原有的观察者角色并让AI控制器控制新生成的英雄
		APawn* OldSpectatorPawn = Controller->GetPawn();
		Controller->UnPossess();
		OldSpectatorPawn->Destroy();
		Controller->Possess(Hero);
	}
}
