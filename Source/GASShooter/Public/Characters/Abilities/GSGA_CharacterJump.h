// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "GSGA_CharacterJump.generated.h"

/**
 * 角色跳跃游戏能力类，继承自UGSGameplayAbility
 * 实现了GAS系统中的角色跳跃功能，包括跳跃激活、条件检查、输入释放和取消跳跃等机制
 */
UCLASS()
class GASSHOOTER_API UGSGA_CharacterJump : public UGSGameplayAbility
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化跳跃能力的基本设置
	 * 可以在这里设置能力的输入绑定类型、网络复制策略等
	 */
	UGSGA_CharacterJump();

	/**
	 * 激活跳跃能力的核心方法，重写自父类
	 * 当玩家触发跳跃输入时调用，处理角色跳跃逻辑
	 * 
	 * @param Handle 能力规格句柄，标识当前激活的能力实例
	 * @param ActorInfo 拥有该能力的Actor信息
	 * @param ActivationInfo 能力激活相关信息
	 * @param TriggerEventData 触发事件数据，可选参数
	 */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/**
	 * 检查跳跃能力是否可以激活的方法，重写自父类
	 * 用于判断当前条件是否满足跳跃要求，如角色是否在地面上
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 拥有该能力的Actor信息
	 * @param SourceTags 源标签容器，可选参数
	 * @param TargetTags 目标标签容器，可选参数
	 * @param OptionalRelevantTags 输出参数，返回与此能力相关的标签
	 * @return 布尔值，表示能力是否可以激活
	 */
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	/**
	 * 处理跳跃输入释放的方法，重写自父类
	 * 当玩家松开跳跃键时调用，可以用于实现跳跃高度控制等功能
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 拥有该能力的Actor信息
	 * @param ActivationInfo 能力激活相关信息
	 */
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

	/**
	 * 取消跳跃能力的方法，重写自父类
	 * 用于中断正在执行的跳跃操作
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 拥有该能力的Actor信息
	 * @param ActivationInfo 能力激活相关信息
	 * @param bReplicateCancelAbility 是否在网络上复制取消操作
	 */
	virtual void CancelAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateCancelAbility) override;
};