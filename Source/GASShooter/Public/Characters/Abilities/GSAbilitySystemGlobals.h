// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"
#include "GSAbilitySystemGlobals.generated.h"

/**
 * UAbilitySystemGlobals的子类，用于游戏能力系统的全局配置和初始化
 * 提供了项目特定的游戏能力效果上下文创建和全局标签管理功能
 * 注意：不要尝试在其他UObject的构造函数中获取对此类的引用或调用其方法，这会导致打包游戏崩溃
 */
UCLASS()
class GASSHOOTER_API UGSAbilitySystemGlobals : public UAbilitySystemGlobals
{
	GENERATED_BODY()
	
public:
	// 构造函数
	UGSAbilitySystemGlobals();

	/**
	* 在此缓存常用的游戏标签，这样做的好处是：
	* 1. 集中管理标签名称，便于在标签名称变更时进行统一修改
	* 2. 调用UGSAbilitySystemGlobals::GSGet()获取标签比直接调用FGameplayTag::RequestGameplayTag()更高效
	* 3. 其他类可以通过UGSAbilitySystemGlobals::GSGet().DeadTag等方式访问这些标签
	* 注意：在本示例项目中并未使用此缓存机制（各个类在自己的构造函数中手动缓存标签），但这里保留作为参考实现
	*/

	// 表示角色死亡状态的游戏标签
	UPROPERTY()
	FGameplayTag DeadTag;

	// 表示角色被击倒状态的游戏标签
	UPROPERTY()
	FGameplayTag KnockedDownTag;

	// 表示角色正在交互状态的游戏标签
	UPROPERTY()
	FGameplayTag InteractingTag;

	// 表示移除交互状态的游戏标签
	UPROPERTY()
	FGameplayTag InteractingRemovalTag;

	/**
	 * 获取GSAbilitySystemGlobals的单例实例
	 * 这是一个类型安全的包装函数，确保返回的是UGSAbilitySystemGlobals类型而非基类UAbilitySystemGlobals类型
	 * 
	 * @return UGSAbilitySystemGlobals的单例引用
	 */
	static UGSAbilitySystemGlobals& GSGet()
	{
		return dynamic_cast<UGSAbilitySystemGlobals&>(Get());
	}

	/**
	 * 分配一个项目特定的GameplayEffectContext结构体
	 * 覆盖基类方法以创建自定义的效果上下文，用于处理游戏中特殊的效果需求
	 * 调用者负责释放分配的内存
	 * 
	 * @return 新分配的GameplayEffectContext指针
	 */
	virtual FGameplayEffectContext* AllocGameplayEffectContext() const override;

	/**
	 * 初始化全局标签
	 * 在游戏启动时被调用，用于设置和注册游戏中使用的各种全局标签
	 * 覆盖此方法可以添加项目特定的全局标签初始化逻辑
	 */
	virtual void InitGlobalTags() override;
};
