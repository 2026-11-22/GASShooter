// Copyright 2024 Dan Kestranek.

/**
 * GSHeroAIController实现文件
 * 实现英雄AI控制器的核心功能
 */

#include "AI/GSHeroAIController.h"

/**
 * 构造函数，初始化AI控制器的默认设置
 * 设置bWantsPlayerState为true，表示AI控制器需要拥有PlayerState
 * 这允许AI角色拥有与玩家角色相似的游戏状态，如等级、分数等
 */
AGSHeroAIController::AGSHeroAIController()
{
	// 设置AI控制器需要拥有PlayerState
	// 这在多人游戏或需要共享游戏状态的场景中非常重要
	bWantsPlayerState = true;
}