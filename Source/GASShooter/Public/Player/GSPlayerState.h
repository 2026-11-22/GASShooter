// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffectTypes.h"
#include "GSPlayerState.generated.h"

/**
 * 游戏属性值变化的委托声明
 * @param Attribute 发生变化的游戏属性
 * @param NewValue 属性的新值
 * @param OldValue 属性的旧值
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FGSOnGameplayAttributeValueChangedDelegate, FGameplayAttribute, Attribute, float, NewValue, float, OldValue);

/**
 * 玩家状态类，负责管理玩家的能力系统、属性和状态信息
 */
UCLASS()
class GASSHOOTER_API AGSPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化能力系统和属性集
	 */	
	AGSPlayerState();

	/**
	 * 实现IAbilitySystemInterface接口，获取能力系统组件
	 * @return 能力系统组件指针
	 */
	class UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/**
	 * 获取基本属性集组件
	 * @return 基本属性集组件指针
	 */
	class UGSAttributeSetBase* GetAttributeSetBase() const;

	/**
	 * 获取弹药属性集组件
	 * @return 弹药属性集组件指针
	 */
	class UGSAmmoAttributeSet* GetAmmoAttributeSet() const;

	/**
	 * 检查玩家是否存活
	 * @return 如果玩家存活返回true，否则返回false
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState")
	bool IsAlive() const;

	/**
	 * 显示能力确认提示
	 * @param bShowPrompt 是否显示提示
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|UI")
	void ShowAbilityConfirmPrompt(bool bShowPrompt);

	/**
	 * 显示交互提示
	 * @param InteractionDuration 交互持续时间
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|UI")
	void ShowInteractionPrompt(float InteractionDuration);

	/**
	 * 隐藏交互提示
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|UI")
	void HideInteractionPrompt();

	/**
	 * 开始交互计时器
	 * @param InteractionDuration 交互持续时间
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|UI")
	void StartInteractionTimer(float InteractionDuration);

	/**
	 * 停止交互计时器（交互被中断时调用）
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|UI")
	void StopInteractionTimer();

	/**
	 * 属性获取函数，返回当前值
	 */

	/**
	 * 获取当前生命值
	 * @return 当前生命值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetHealth() const;

	/**
	 * 获取最大生命值
	 * @return 最大生命值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetMaxHealth() const;

	/**
	 * 获取生命回复速率
	 * @return 生命回复速率
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetHealthRegenRate() const;

	/**
	 * 获取当前魔法值
	 * @return 当前魔法值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetMana() const;

	/**
	 * 获取最大魔法值
	 * @return 最大魔法值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetMaxMana() const;

	/**
	 * 获取魔法回复速率
	 * @return 魔法回复速率
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetManaRegenRate() const;

	/**
	 * 获取当前耐力值
	 * @return 当前耐力值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetStamina() const;

	/**
	 * 获取最大耐力值
	 * @return 最大耐力值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetMaxStamina() const;

	/**
	 * 获取耐力回复速率
	 * @return 耐力回复速率
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetStaminaRegenRate() const;

	/**
	 * 获取当前护盾值
	 * @return 当前护盾值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetShield() const;

	/**
	 * 获取最大护盾值
	 * @return 最大护盾值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetMaxShield() const;

	/**
	 * 获取护盾回复速率
	 * @return 护盾回复速率
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetShieldRegenRate() const;

	/**
	 * 获取护甲值
	 * @return 护甲值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetArmor() const;

	/**
	 * 获取移动速度
	 * @return 移动速度
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	float GetMoveSpeed() const;

	/**
	 * 获取角色等级
	 * @return 角色等级
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetCharacterLevel() const;

	/**
	 * 获取当前经验值
	 * @return 当前经验值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetXP() const;

	/**
	 * 获取击杀后获得的经验值奖励
	 * @return 经验值奖励
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetXPBounty() const;

	/**
	 * 获取当前金币数量
	 * @return 当前金币数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetGold() const;

	/**
	 * 获取击杀后获得的金币奖励
	 * @return 金币奖励
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetGoldBounty() const;

	/**
	 * 获取主武器弹夹弹药数量
	 * @return 主武器弹夹弹药数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetPrimaryClipAmmo() const;

	/**
	 * 获取主武器备用弹药数量
	 * @return 主武器备用弹药数量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSPlayerState|Attributes")
	int32 GetPrimaryReserveAmmo() const;

protected:
	/** 死亡状态标签 */
	FGameplayTag DeadTag;
	/** 被击倒状态标签 */
	FGameplayTag KnockedDownTag;

	/** 能力系统组件 */
	UPROPERTY()
	class UGSAbilitySystemComponent* AbilitySystemComponent;

	/** 基本属性集组件 */
	UPROPERTY()
	class UGSAttributeSetBase* AttributeSetBase;

	/** 弹药属性集组件 */
	UPROPERTY()
	class UGSAmmoAttributeSet* AmmoAttributeSet;

	/** 生命值变化委托句柄 */
	FDelegateHandle HealthChangedDelegateHandle;

	/**
	 * 游戏开始或生成时调用
	 */
	virtual void BeginPlay() override;

	/**
	 * 生命值变化回调函数
	 * @param Data 包含生命值变化信息的数据
	 */
	virtual void HealthChanged(const FOnAttributeChangeData& Data);

	/**
	 * 被击倒标签变化回调函数
	 * @param CallbackTag 变化的标签
	 * @param NewCount 标签的新计数
	 */
	virtual void KnockDownTagChanged(const FGameplayTag CallbackTag, int32 NewCount);
};
