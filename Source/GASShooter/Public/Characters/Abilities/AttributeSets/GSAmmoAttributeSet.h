// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GSAmmoAttributeSet.generated.h"

// 使用AttributeSet.h中的宏定义
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * @brief 弹药属性集类
 * @details 定义了游戏中各种武器类型的弹药储备和最大弹药储备属性，用于管理玩家的弹药系统
 */
UCLASS()
class GASSHOOTER_API UGSAmmoAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	/**
	 * @brief 构造函数
	 * @details 初始化标签缓存和默认属性值
	 */
	UGSAmmoAttributeSet();

	/**
	 * @brief 步枪储备弹药数量
	 * @details 当前玩家拥有的步枪弹药数量，受最大弹药数量限制
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_RifleReserveAmmo)
	FGameplayAttributeData RifleReserveAmmo;
	ATTRIBUTE_ACCESSORS(UGSAmmoAttributeSet, RifleReserveAmmo)

	/**
	 * @brief 最大步枪储备弹药数量
	 * @details 玩家最多可以携带的步枪弹药数量上限
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_MaxRifleReserveAmmo)
	FGameplayAttributeData MaxRifleReserveAmmo;
	ATTRIBUTE_ACCESSORS(UGSAmmoAttributeSet, MaxRifleReserveAmmo)

	/**
	 * @brief 火箭筒储备弹药数量
	 * @details 当前玩家拥有的火箭筒弹药数量，受最大弹药数量限制
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_RocketReserveAmmo)
	FGameplayAttributeData RocketReserveAmmo;
	ATTRIBUTE_ACCESSORS(UGSAmmoAttributeSet, RocketReserveAmmo)

	/**
	 * @brief 最大火箭筒储备弹药数量
	 * @details 玩家最多可以携带的火箭筒弹药数量上限
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_MaxRocketReserveAmmo)
	FGameplayAttributeData MaxRocketReserveAmmo;
	ATTRIBUTE_ACCESSORS(UGSAmmoAttributeSet, MaxRocketReserveAmmo)

	/**
	 * @brief 霰弹枪储备弹药数量
	 * @details 当前玩家拥有的霰弹枪弹药数量，受最大弹药数量限制
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_ShotgunReserveAmmo)
	FGameplayAttributeData ShotgunReserveAmmo;
	ATTRIBUTE_ACCESSORS(UGSAmmoAttributeSet, ShotgunReserveAmmo)

	/**
	 * @brief 最大霰弹枪储备弹药数量
	 * @details 玩家最多可以携带的霰弹枪弹药数量上限
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_MaxShotgunReserveAmmo)
	FGameplayAttributeData MaxShotgunReserveAmmo;
	ATTRIBUTE_ACCESSORS(UGSAmmoAttributeSet, MaxShotgunReserveAmmo)

	/**
	 * @brief 属性变更前的预处理函数
	 * @param Attribute 将要变更的属性
	 * @param NewValue 属性的新值
	 * @details 在属性值实际变更前被调用，可用于验证或修改新值
	 */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	
	/**
	 * @brief 游戏效果执行后的处理函数
	 * @param Data 包含效果执行结果的数据
	 * @details 在游戏效果应用后被调用，用于处理弹药数量的限制和调整
	 */
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
	
	/**
	 * @brief 设置需要网络复制的属性
	 * @param OutLifetimeProps 用于存储需要复制的属性的数组
	 * @details 定义所有弹药相关属性的网络复制规则
	 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * @brief 根据标签获取对应的弹药储备属性
	 * @param PrimaryAmmoTag 弹药类型标签
	 * @return 对应的弹药储备属性
	 * @details 静态方法，用于根据标签动态获取对应的弹药储备属性
	 */
	static FGameplayAttribute GetReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag);
	
	/**
	 * @brief 根据标签获取对应的最大弹药储备属性
	 * @param PrimaryAmmoTag 弹药类型标签
	 * @return 对应的最大弹药储备属性
	 * @details 静态方法，用于根据标签动态获取对应的最大弹药储备属性
	 */
	static FGameplayAttribute GetMaxReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag);

protected:
	// 缓存标签，用于快速访问
	FGameplayTag RifleAmmoTag;     // 步枪弹药标签
	FGameplayTag RocketAmmoTag;    // 火箭筒弹药标签
	FGameplayTag ShotgunAmmoTag;   // 霰弹枪弹药标签

	/**
	 * @brief 辅助函数，当属性最大值变更时按比例调整当前值
	 * @param AffectedAttribute 受影响的属性数据
	 * @param MaxAttribute 对应的最大值属性数据
	 * @param NewMaxValue 新的最大值
	 * @param AffectedAttributeProperty 受影响的属性
	 * @details 当最大属性值变更时，保持当前值与最大值的比例关系
	 */
	void AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, const FGameplayAttributeData& MaxAttribute, float NewMaxValue, const FGameplayAttribute& AffectedAttributeProperty);

	/**
	* 以下OnRep函数用于确保能力系统内部表示在网络复制期间正确同步
	**/
	
	/**
	 * @brief 步枪储备弹药属性复制通知函数
	 * @param OldRifleReserveAmmo 旧的步枪储备弹药值
	 * @details 当属性从服务器复制到客户端时被调用
	 */
	UFUNCTION()
	virtual void OnRep_RifleReserveAmmo(const FGameplayAttributeData& OldRifleReserveAmmo);

	/**
	 * @brief 最大步枪储备弹药属性复制通知函数
	 * @param OldMaxRifleReserveAmmo 旧的最大步枪储备弹药值
	 * @details 当属性从服务器复制到客户端时被调用
	 */
	UFUNCTION()
	virtual void OnRep_MaxRifleReserveAmmo(const FGameplayAttributeData& OldMaxRifleReserveAmmo);

	/**
	 * @brief 火箭筒储备弹药属性复制通知函数
	 * @param OldRocketReserveAmmo 旧的火箭筒储备弹药值
	 * @details 当属性从服务器复制到客户端时被调用
	 */
	UFUNCTION()
	virtual void OnRep_RocketReserveAmmo(const FGameplayAttributeData& OldRocketReserveAmmo);

	/**
	 * @brief 最大火箭筒储备弹药属性复制通知函数
	 * @param OldMaxRocketReserveAmmo 旧的最大火箭筒储备弹药值
	 * @details 当属性从服务器复制到客户端时被调用
	 */
	UFUNCTION()
	virtual void OnRep_MaxRocketReserveAmmo(const FGameplayAttributeData& OldMaxRocketReserveAmmo);

	/**
	 * @brief 霰弹枪储备弹药属性复制通知函数
	 * @param OldShotgunReserveAmmo 旧的霰弹枪储备弹药值
	 * @details 当属性从服务器复制到客户端时被调用
	 */
	UFUNCTION()
	virtual void OnRep_ShotgunReserveAmmo(const FGameplayAttributeData& OldShotgunReserveAmmo);

	/**
	 * @brief 最大霰弹枪储备弹药属性复制通知函数
	 * @param OldMaxShotgunReserveAmmo 旧的最大霰弹枪储备弹药值
	 * @details 当属性从服务器复制到客户端时被调用
	 */
	UFUNCTION()
	virtual void OnRep_MaxShotgunReserveAmmo(const FGameplayAttributeData& OldMaxShotgunReserveAmmo);
};
