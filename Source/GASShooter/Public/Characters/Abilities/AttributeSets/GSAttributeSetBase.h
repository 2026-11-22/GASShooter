// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GSAttributeSetBase.generated.h"

// 使用AttributeSet.h中的宏定义
// 此宏为属性自动生成获取器、设置器和初始化方法
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * GASShooter游戏中所有角色的基础属性集类
 * 继承自UE4的AttributeSet，实现了健康、魔法、耐力、护盾、护甲等基本角色属性
 * 该类负责处理属性的初始化、修改、复制和约束管理
 */
UCLASS()
class GASSHOOTER_API UGSAttributeSetBase : public UAttributeSet
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数
	 * 初始化属性默认值并设置必要的游戏标签
	 */
	UGSAttributeSetBase();

	// 当前生命值，当生命值降为0时角色默认会死亡（除非被能力阻止）
	// 生命值上限由MaxHealth决定
	// 正面变化（治疗）可以直接作用于此属性
	// 负面变化（伤害）应该通过Damage元属性来处理
	UPROPERTY(BlueprintReadOnly, Category = "Health", ReplicatedUsing = OnRep_Health)
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Health)

	// 最大生命值，作为独立属性以便GameplayEffect可以修改它
	UPROPERTY(BlueprintReadOnly, Category = "Health", ReplicatedUsing = OnRep_MaxHealth)
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, MaxHealth)

	// 生命回复速率，每秒自动增加的生命值
	UPROPERTY(BlueprintReadOnly, Category = "Health", ReplicatedUsing = OnRep_HealthRegenRate)
	FGameplayAttributeData HealthRegenRate;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, HealthRegenRate)

	// 当前魔法值，用于释放特殊技能
	// 魔法值上限由MaxMana决定
	UPROPERTY(BlueprintReadOnly, Category = "Mana", ReplicatedUsing = OnRep_Mana)
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Mana)

	// 最大魔法值，作为独立属性以便GameplayEffect可以修改它
	UPROPERTY(BlueprintReadOnly, Category = "Mana", ReplicatedUsing = OnRep_MaxMana)
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, MaxMana)

	// 魔法回复速率，每秒自动增加的魔法值
	UPROPERTY(BlueprintReadOnly, Category = "Mana", ReplicatedUsing = OnRep_ManaRegenRate)
	FGameplayAttributeData ManaRegenRate;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, ManaRegenRate)

	// 当前耐力值，用于执行特殊能力（如冲刺、闪避等）
	// 耐力值上限由MaxStamina决定
	UPROPERTY(BlueprintReadOnly, Category = "Stamina", ReplicatedUsing = OnRep_Stamina)
	FGameplayAttributeData Stamina;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Stamina)

	// 最大耐力值，作为独立属性以便GameplayEffect可以修改它
	UPROPERTY(BlueprintReadOnly, Category = "Stamina", ReplicatedUsing = OnRep_MaxStamina)
	FGameplayAttributeData MaxStamina;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, MaxStamina)

	// 耐力回复速率，每秒自动增加的耐力值
	UPROPERTY(BlueprintReadOnly, Category = "Stamina", ReplicatedUsing = OnRep_StaminaRegenRate)
	FGameplayAttributeData StaminaRegenRate;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, StaminaRegenRate)

	// 当前护盾值，作为临时生命值
	// 护盾耗尽后，伤害才会开始消耗普通生命值
	UPROPERTY(BlueprintReadOnly, Category = "Shield", ReplicatedUsing = OnRep_Shield)
	FGameplayAttributeData Shield;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Shield)

	// 最大护盾值
	UPROPERTY(BlueprintReadOnly, Category = "Shield", ReplicatedUsing = OnRep_MaxShield)
	FGameplayAttributeData MaxShield;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, MaxShield)

	// 护盾回复速率，每秒自动增加的护盾值
	UPROPERTY(BlueprintReadOnly, Category = "Shield", ReplicatedUsing = OnRep_ShieldRegenRate)
	FGameplayAttributeData ShieldRegenRate;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, ShieldRegenRate)

	// 护甲值，降低受到的伤害量
	UPROPERTY(BlueprintReadOnly, Category = "Armor", ReplicatedUsing = OnRep_Armor)
	FGameplayAttributeData Armor;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Armor)

	// 伤害是一个元属性，由DamageExecution用来计算最终伤害
	// 计算完成后会转换为对Health的负值影响
	// 此属性仅存在于服务器端，是临时值，不进行网络复制
	UPROPERTY(BlueprintReadOnly, Category = "Damage")
	FGameplayAttributeData Damage;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Damage)

	// 移动速度，影响角色的移动快慢
	UPROPERTY(BlueprintReadOnly, Category = "MoveSpeed", ReplicatedUsing = OnRep_MoveSpeed)
	FGameplayAttributeData MoveSpeed;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, MoveSpeed)

	// 角色等级
	UPROPERTY(BlueprintReadOnly, Category = "Character Level", ReplicatedUsing = OnRep_CharacterLevel)
	FGameplayAttributeData CharacterLevel;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, CharacterLevel)

	// 从击败敌人获得的经验值，用于升级（此项目中未实现）
	UPROPERTY(BlueprintReadOnly, Category = "XP", ReplicatedUsing = OnRep_XP)
	FGameplayAttributeData XP;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, XP)

	// 角色被击败时奖励给击杀者的经验值（此项目中未实现）
	UPROPERTY(BlueprintReadOnly, Category = "XP", ReplicatedUsing = OnRep_XPBounty)
	FGameplayAttributeData XPBounty;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, XPBounty)

	// 从击败敌人获得的金币，用于购买物品（此项目中未实现）
	UPROPERTY(BlueprintReadOnly, Category = "Gold", ReplicatedUsing = OnRep_Gold)
	FGameplayAttributeData Gold;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, Gold)

	// 角色被击败时奖励给击杀者的金币（此项目中未实现）
	UPROPERTY(BlueprintReadOnly, Category = "Gold", ReplicatedUsing = OnRep_GoldBounty)
	FGameplayAttributeData GoldBounty;
	ATTRIBUTE_ACCESSORS(UGSAttributeSetBase, GoldBounty)

	/**
	 * 在属性值更改前调用的方法
	 * 可用于限制属性值范围或执行预更改逻辑
	 * @param Attribute 即将更改的属性
	 * @param NewValue 属性的新值
	 */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	/**
	 * 在GameplayEffect执行后调用的方法
	 * 用于处理效果执行后的逻辑，如伤害计算、回复处理等
	 * @param Data 包含效果修改信息的回调数据
	 */
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/**
	 * 定义需要在网络上复制的属性
	 * @param OutLifetimeProps 输出参数，用于添加需要复制的属性
	 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// 爆头伤害标签，用于标识是否为爆头伤害
	FGameplayTag HeadShotTag;

	/**
	 * 辅助函数，当关联的最大值属性更改时，按比例调整属性值
	 * 例如：当MaxHealth增加时，Health会按相同百分比增加
	 * @param AffectedAttribute 受影响的属性（如Health）
	 * @param MaxAttribute 对应的最大值属性（如MaxHealth）
	 * @param NewMaxValue 最大值属性的新值
	 * @param AffectedAttributeProperty 受影响属性的属性对象
	 */
	void AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, const FGameplayAttributeData& MaxAttribute, float NewMaxValue, const FGameplayAttribute& AffectedAttributeProperty);

	/**
	* 这些OnRep函数用于确保能力系统内部表示在网络复制过程中正确同步
	* 当属性从服务器复制到客户端时调用
	**/

	UFUNCTION()
	virtual void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	virtual void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	virtual void OnRep_HealthRegenRate(const FGameplayAttributeData& OldHealthRegenRate);

	UFUNCTION()
	virtual void OnRep_Mana(const FGameplayAttributeData& OldMana);

	UFUNCTION()
	virtual void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana);

	UFUNCTION()
	virtual void OnRep_ManaRegenRate(const FGameplayAttributeData& OldManaRegenRate);

	UFUNCTION()
	virtual void OnRep_Stamina(const FGameplayAttributeData& OldStamina);

	UFUNCTION()
	virtual void OnRep_MaxStamina(const FGameplayAttributeData& OldMaxStamina);

	UFUNCTION()
	virtual void OnRep_StaminaRegenRate(const FGameplayAttributeData& OldStaminaRegenRate);

	UFUNCTION()
	virtual void OnRep_Shield(const FGameplayAttributeData& OldShield);

	UFUNCTION()
	virtual void OnRep_MaxShield(const FGameplayAttributeData& OldMaxShield);

	UFUNCTION()
	virtual void OnRep_ShieldRegenRate(const FGameplayAttributeData& OldShieldRegenRate);

	UFUNCTION()
	virtual void OnRep_Armor(const FGameplayAttributeData& OldArmor);

	UFUNCTION()
	virtual void OnRep_MoveSpeed(const FGameplayAttributeData& OldMoveSpeed);

	UFUNCTION()
	virtual void OnRep_CharacterLevel(const FGameplayAttributeData& OldCharacterLevel);

	UFUNCTION()
	virtual void OnRep_XP(const FGameplayAttributeData& OldXP);

	UFUNCTION()
	virtual void OnRep_XPBounty(const FGameplayAttributeData& OldXPBounty);

	UFUNCTION()
	virtual void OnRep_Gold(const FGameplayAttributeData& OldGold);

	UFUNCTION()
	virtual void OnRep_GoldBounty(const FGameplayAttributeData& OldGoldBounty);
};