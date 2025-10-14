// Copyright 2024 Dan Kestranek.


#include "GSEngineSubsystem.h"
#include "AbilitySystemGlobals.h"

/**
 * 引擎子系统初始化函数
 * @param Collection 子系统集合，用于访问其他子系统
 * @note 重写自UEngineSubsystem基类的Initialize方法
 */
void UGSEngineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// 调用父类的Initialize方法完成基础初始化
	Super::Initialize(Collection);

	// 初始化全局能力系统数据
	// 这是GAS（Gameplay Ability System）的关键初始化步骤，为整个游戏的能力系统提供全局支持
	UAbilitySystemGlobals::Get().InitGlobalData();
}