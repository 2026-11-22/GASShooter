// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Abilities/GSGameplayEffectTypes.h"

/**
 * UGSAbilitySystemGlobals类的构造函数
 * 初始化游戏能力系统的全局配置对象
 * 父类UAbilitySystemGlobals负责基础能力系统的初始化
 */
UGSAbilitySystemGlobals::UGSAbilitySystemGlobals()
{
	// 构造函数体为空，所有特定的初始化逻辑都在InitGlobalTags方法中实现
}

/**
 * 分配一个自定义的游戏能力效果上下文
 * 覆盖基类UAbilitySystemGlobals的方法，创建项目特定的FGSGameplayEffectContext实例
 * 这个方法被游戏能力系统调用来创建新的效果上下文，用于处理游戏效果的应用
 * 
 * @return 指向新创建的FGSGameplayEffectContext对象的指针，调用者负责管理内存释放
 */
FGameplayEffectContext* UGSAbilitySystemGlobals::AllocGameplayEffectContext() const
{
	// 创建并返回自定义的游戏能力效果上下文对象
	return new FGSGameplayEffectContext();
}

/**
 * 初始化全局游戏标签
 * 在游戏启动时被调用，用于注册和缓存游戏中使用的各种全局标签
 * 覆盖基类方法以添加项目特定的标签初始化逻辑
 */
void UGSAbilitySystemGlobals::InitGlobalTags()
{
	// 首先调用父类的InitGlobalTags方法，确保基础游戏标签被正确初始化
	Super::InitGlobalTags();

	// 注册并缓存表示角色死亡状态的游戏标签
	DeadTag = FGameplayTag::RequestGameplayTag("State.Dead");
    
	// 注册并缓存表示角色被击倒状态的游戏标签
	KnockedDownTag = FGameplayTag::RequestGameplayTag("State.KnockedDown");
    
	// 注册并缓存表示角色正在交互状态的游戏标签
	InteractingTag = FGameplayTag::RequestGameplayTag("State.Interacting");
    
	// 注册并缓存表示移除交互状态的游戏标签
	InteractingRemovalTag = FGameplayTag::RequestGameplayTag("State.InteractingRemoval");
}