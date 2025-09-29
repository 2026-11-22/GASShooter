// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GSHeroAIController.generated.h"

/**
 * GASShooter游戏中的英雄AI控制器类
 * 负责控制AI英雄角色的行为、决策和移动
 * 继承自UE4的AAIController，提供了基础的AI控制功能
 */
UCLASS()
class GASSHOOTER_API AGSHeroAIController : public AAIController
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化AI控制器的默认设置
	 * 可以在这里设置AI感知组件、行为树和其他AI相关配置
	 */
	AGSHeroAIController();
};
