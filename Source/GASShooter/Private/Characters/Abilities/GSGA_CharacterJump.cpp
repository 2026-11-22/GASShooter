// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/GSGA_CharacterJump.h"
#include "Characters/GSCharacterBase.h"
#include "GASShooter/GASShooter.h"

/**
 * UGSGA_CharacterJump类的构造函数
 * 初始化角色跳跃能力的基本属性和配置
 */
UGSGA_CharacterJump::UGSGA_CharacterJump()
{
    // 设置能力输入ID为跳跃
    AbilityInputID = EGSAbilityInputID::Jump;
    
    // UE 5.9 起 NonInstanced 已废弃，改为按 Actor 实例化
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    
    // 添加能力标签，用于标识和筛选此能力
    SetAssetTags(FGameplayTagContainer(FGameplayTag::RequestGameplayTag(FName("Ability.Jump"))));
    
    // 移除交互阻塞标签，允许角色在跳跃时仍能与环境交互
    ActivationOwnedTags.RemoveTag(FGameplayTag::RequestGameplayTag("Ability.BlocksInteraction"));
}

/**
 * 激活跳跃能力
 * 当玩家触发跳跃输入时调用，执行实际的跳跃操作
 * 
 * @param Handle 能力规格句柄，用于标识特定的能力实例
 * @param ActorInfo 包含执行能力的 actor 信息
 * @param ActivationInfo 能力激活的相关信息
 * @param TriggerEventData 触发事件的数据（如果有）
 */
void UGSGA_CharacterJump::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    // 检查是否有服务器权限或有效的预测键（用于网络同步）
    if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
    {
        // 尝试提交能力，如果提交失败则结束能力
        if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
        {
            EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
        }

        // 获取拥有此能力的角色，并调用其跳跃方法
        ACharacter* Character = CastChecked<ACharacter>(ActorInfo->AvatarActor.Get());
        Character->Jump();
    }
}

/**
 * 检查跳跃能力是否可以被激活
 * 重写基类方法，添加角色特定的跳跃条件检查
 * 
 * @param Handle 能力规格句柄
 * @param ActorInfo 执行能力的actor信息
 * @param SourceTags 源标签容器
 * @param TargetTags 目标标签容器
 * @param OptionalRelevantTags 可选的相关标签（输出参数）
 * @return 能力是否可以被激活
 */
bool UGSGA_CharacterJump::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, OUT FGameplayTagContainer* OptionalRelevantTags) const
{
    // 首先调用父类的CanActivateAbility检查基本条件
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    // 检查角色是否存在且可以跳跃（例如，是否在地面上）
    const AGSCharacterBase* Character = CastChecked<AGSCharacterBase>(ActorInfo->AvatarActor.Get(), ECastCheckedType::NullAllowed);
    return Character && Character->CanJump();
}

/**
 * 当跳跃输入被释放时调用
 * 处理跳跃输入释放的逻辑
 * 
 * @param Handle 能力规格句柄
 * @param ActorInfo 执行能力的actor信息
 * @param ActivationInfo 能力激活的相关信息
 */
void UGSGA_CharacterJump::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
    // 确保Actor信息有效
    if (ActorInfo != NULL && ActorInfo->AvatarActor != NULL)
    {
        // 取消跳跃能力
        CancelAbility(Handle, ActorInfo, ActivationInfo, true);
    }
}

// Epic的注释
/**
 * 取消一个非实例化的能力比较棘手。目前跳跃能力可以这样工作，因为即使在没有跳跃时调用
 * StopJumping() 也不会有问题。但如果是非实例化的播放蒙太奇的能力，就需要确保
 * 确实是它播放的蒙太奇仍在播放，并且在这种情况下取消它。如果需要支持这种情况，
 * 可能需要某种轻量级的数据结构来表示'正在执行的非实例化能力'，并提供取消/结束它们的方法。
 */

/**
 * 取消跳跃能力
 * 处理跳跃的取消逻辑，停止角色跳跃
 * 
 * @param Handle 能力规格句柄
 * @param ActorInfo 执行能力的actor信息
 * @param ActivationInfo 能力激活的相关信息
 * @param bReplicateCancelAbility 是否复制取消能力的操作到网络
 */
void UGSGA_CharacterJump::CancelAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateCancelAbility)
{
    // 检查是否有作用域锁，如果有则将取消操作添加到等待执行队列
    if (ScopeLockCount > 0)
    {
        WaitingToExecute.Add(FPostLockDelegate::CreateUObject(this, &UGSGA_CharacterJump::CancelAbility, Handle, ActorInfo, ActivationInfo, bReplicateCancelAbility));
        return;
    }

    // 调用父类的CancelAbility方法
    Super::CancelAbility(Handle, ActorInfo, ActivationInfo, bReplicateCancelAbility);

    // 获取角色并停止跳跃
    ACharacter* Character = CastChecked<ACharacter>(ActorInfo->AvatarActor.Get());
    Character->StopJumping();
}