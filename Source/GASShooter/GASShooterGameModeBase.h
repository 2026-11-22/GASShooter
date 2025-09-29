// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GASShooterGameModeBase.generated.h"

/**
 * GASShooter游戏模式基类
 * 负责管理游戏核心流程，包括英雄重生机制、死亡处理和基础游戏规则
 * 该类扩展了UE4的AGameModeBase，提供了特定于GASShooter项目的游戏逻辑
 */
UCLASS()
class GASSHOOTER_API AGASShooterGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化游戏模式的默认设置
	 * 设置重生延迟时间和英雄角色类引用
	 */
	AGASShooterGameModeBase();

	/**
	 * 处理英雄死亡事件，将玩家转换为观察者模式并设置重生计时器
	 * @param Controller 死亡英雄的控制器，用于控制重生过程和UI显示
	 */
	void HeroDied(AController* Controller);

protected:
	/** 英雄死亡后重生的延迟时间（秒），默认为5秒 */
	float RespawnDelay;

	/** 英雄角色的类类型，用于动态生成新的英雄角色 */
	TSubclassOf<class AGSHeroCharacter> HeroClass;

	/** 敌人英雄的出生点，用于AI角色的重生位置 */
	AActor* EnemySpawnPoint;

	/**
	 * 游戏开始时执行的初始化逻辑
	 * 重写自AGameModeBase，主要用于查找场景中的敌人出生点
	 */
	virtual void BeginPlay() override;

	/**
	 * 重生英雄角色，根据控制器类型选择不同的重生位置
	 * 玩家控制器使用玩家出生点系统，AI控制器使用预设的敌人出生点
	 * @param Controller 要重生的英雄的控制器，可以是玩家控制器或AI控制器
	 */
	void RespawnHero(AController* Controller);
};
