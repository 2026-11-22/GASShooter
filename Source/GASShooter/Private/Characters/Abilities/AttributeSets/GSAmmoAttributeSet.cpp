// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AttributeSets/GSAmmoAttributeSet.h"
#include "GameplayEffect.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

/**
 * @brief 构造函数，初始化弹药相关标签缓存
 * @details 缓存步枪、火箭筒和霰弹枪的弹药类型标签，用于后续快速访问
 */
UGSAmmoAttributeSet::UGSAmmoAttributeSet()
{
	// 缓存各种武器的弹药类型标签
	RifleAmmoTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Rifle"));
	RocketAmmoTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Rocket"));
	ShotgunAmmoTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Shotgun"));
}

/**
 * @brief 属性变更前的预处理函数
 * @param Attribute 将要变更的属性
 * @param NewValue 属性的新值
 * @details 此函数在属性值实际变更前被调用，可以对新值进行验证或修改
 */
void UGSAmmoAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
}

/**
 * @brief 游戏效果执行后的处理函数
 * @param Data 包含效果执行结果的数据
 * @details 此函数在游戏效果应用后被调用，用于处理弹药数量的限制和调整
 */
void UGSAmmoAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// 确保步枪弹药数量在0到最大值之间
	if (Data.EvaluatedData.Attribute == GetRifleReserveAmmoAttribute())
	{
		float Ammo = GetRifleReserveAmmo();
		SetRifleReserveAmmo(FMath::Clamp<float>(Ammo, 0, GetMaxRifleReserveAmmo()));
	}
	// 确保火箭筒弹药数量在0到最大值之间
	else if (Data.EvaluatedData.Attribute == GetRocketReserveAmmoAttribute())
	{
		float Ammo = GetRocketReserveAmmo();
		SetRocketReserveAmmo(FMath::Clamp<float>(Ammo, 0, GetMaxRocketReserveAmmo()));
	}
	// 确保霰弹枪弹药数量在0到最大值之间
	else if (Data.EvaluatedData.Attribute == GetShotgunReserveAmmoAttribute())
	{
		float Ammo = GetShotgunReserveAmmo();
		SetShotgunReserveAmmo(FMath::Clamp<float>(Ammo, 0, GetMaxShotgunReserveAmmo()));
	}
}

/**
 * @brief 设置需要网络复制的属性
 * @param OutLifetimeProps 用于存储需要复制的属性的数组
 * @details 定义了所有弹药相关属性的网络复制规则，确保客户端和服务器之间的属性同步
 */
void UGSAmmoAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 设置所有弹药属性都需要网络复制，并在复制时通知
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAmmoAttributeSet, RifleReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAmmoAttributeSet, MaxRifleReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAmmoAttributeSet, RocketReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAmmoAttributeSet, MaxRocketReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAmmoAttributeSet, ShotgunReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGSAmmoAttributeSet, MaxShotgunReserveAmmo, COND_None, REPNOTIFY_Always);
}

/**
 * @brief 根据标签获取对应的弹药储备属性
 * @param PrimaryAmmoTag 弹药类型标签
 * @return 对应的弹药储备属性
 * @details 根据传入的弹药类型标签，返回对应的弹药储备属性，用于动态访问不同类型的弹药属性
 */
FGameplayAttribute UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag)
{
	if (PrimaryAmmoTag == FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Rifle")))
	{
		return GetRifleReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Rocket")))
	{
		return GetRocketReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Shotgun")))
	{
		return GetShotgunReserveAmmoAttribute();
	}

	return FGameplayAttribute();
}

/**
 * @brief 根据标签获取对应的最大弹药储备属性
 * @param PrimaryAmmoTag 弹药类型标签
 * @return 对应的最大弹药储备属性
 * @details 根据传入的弹药类型标签，返回对应的最大弹药储备属性，用于动态访问不同类型的最大弹药属性
 */
FGameplayAttribute UGSAmmoAttributeSet::GetMaxReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag)
{
	if (PrimaryAmmoTag == FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Rifle")))
	{
		return GetMaxRifleReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Rocket")))
	{
		return GetMaxRocketReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.Shotgun")))
	{
		return GetMaxShotgunReserveAmmoAttribute();
	}

	return FGameplayAttribute();
}

/**
 * @brief 当属性最大值变更时，按比例调整当前值
 * @param AffectedAttribute 受影响的属性数据
 * @param MaxAttribute 对应的最大值属性数据
 * @param NewMaxValue 新的最大值
 * @param AffectedAttributeProperty 受影响的属性
 * @details 当最大属性值（如最大弹药容量）变更时，此函数用于按比例调整当前属性值，以保持原有的百分比关系
 */
void UGSAmmoAttributeSet::AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, const FGameplayAttributeData& MaxAttribute, float NewMaxValue, const FGameplayAttribute& AffectedAttributeProperty)
{
	UAbilitySystemComponent* AbilityComp = GetOwningAbilitySystemComponent();
	const float CurrentMaxValue = MaxAttribute.GetCurrentValue();
	// 如果最大值确实发生了变化，并且有能力系统组件
	if (!FMath::IsNearlyEqual(CurrentMaxValue, NewMaxValue) && AbilityComp)
	{
		// 调整当前值以保持当前的Val/Max百分比
		const float CurrentValue = AffectedAttribute.GetCurrentValue();
		float NewDelta = (CurrentMaxValue > 0.f) ? (CurrentValue * NewMaxValue / CurrentMaxValue) - CurrentValue : NewMaxValue;

		AbilityComp->ApplyModToAttributeUnsafe(AffectedAttributeProperty, EGameplayModOp::Additive, NewDelta);
	}
}

/**
 * @brief 步枪储备弹药属性复制通知函数
 * @param OldRifleReserveAmmo 旧的步枪储备弹药值
 * @details 当步枪储备弹药属性从服务器复制到客户端时被调用，确保能力系统内部表示正确同步
 */
void UGSAmmoAttributeSet::OnRep_RifleReserveAmmo(const FGameplayAttributeData& OldRifleReserveAmmo)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAmmoAttributeSet, RifleReserveAmmo, OldRifleReserveAmmo);
}

/**
 * @brief 最大步枪储备弹药属性复制通知函数
 * @param OldMaxRifleReserveAmmo 旧的最大步枪储备弹药值
 * @details 当最大步枪储备弹药属性从服务器复制到客户端时被调用，确保能力系统内部表示正确同步
 */
void UGSAmmoAttributeSet::OnRep_MaxRifleReserveAmmo(const FGameplayAttributeData& OldMaxRifleReserveAmmo)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAmmoAttributeSet, MaxRifleReserveAmmo, OldMaxRifleReserveAmmo);
}

/**
 * @brief 火箭筒储备弹药属性复制通知函数
 * @param OldRocketReserveAmmo 旧的火箭筒储备弹药值
 * @details 当火箭筒储备弹药属性从服务器复制到客户端时被调用，确保能力系统内部表示正确同步
 */
void UGSAmmoAttributeSet::OnRep_RocketReserveAmmo(const FGameplayAttributeData& OldRocketReserveAmmo)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAmmoAttributeSet, RocketReserveAmmo, OldRocketReserveAmmo);
}

/**
 * @brief 最大火箭筒储备弹药属性复制通知函数
 * @param OldMaxRocketReserveAmmo 旧的最大火箭筒储备弹药值
 * @details 当最大火箭筒储备弹药属性从服务器复制到客户端时被调用，确保能力系统内部表示正确同步
 */
void UGSAmmoAttributeSet::OnRep_MaxRocketReserveAmmo(const FGameplayAttributeData& OldMaxRocketReserveAmmo)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAmmoAttributeSet, MaxRocketReserveAmmo, OldMaxRocketReserveAmmo);
}

/**
 * @brief 霰弹枪储备弹药属性复制通知函数
 * @param OldShotgunReserveAmmo 旧的霰弹枪储备弹药值
 * @details 当霰弹枪储备弹药属性从服务器复制到客户端时被调用，确保能力系统内部表示正确同步
 */
void UGSAmmoAttributeSet::OnRep_ShotgunReserveAmmo(const FGameplayAttributeData& OldShotgunReserveAmmo)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAmmoAttributeSet, ShotgunReserveAmmo, OldShotgunReserveAmmo);
}

/**
 * @brief 最大霰弹枪储备弹药属性复制通知函数
 * @param OldMaxShotgunReserveAmmo 旧的最大霰弹枪储备弹药值
 * @details 当最大霰弹枪储备弹药属性从服务器复制到客户端时被调用，确保能力系统内部表示正确同步
 */
void UGSAmmoAttributeSet::OnRep_MaxShotgunReserveAmmo(const FGameplayAttributeData& OldMaxShotgunReserveAmmo)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGSAmmoAttributeSet, MaxShotgunReserveAmmo, OldMaxShotgunReserveAmmo);
}
