// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "GASShooter/GASShooter.h"
#include "TimerManager.h"
#include "GSCharacterBase.generated.h"

/**
 * 角色死亡委托，当角色死亡时触发
 * @param Character 死亡的角色对象
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterDiedDelegate, AGSCharacterBase*, Character);

/**
 * 伤害数字结构体，用于显示伤害数值和相关标签
 */
USTRUCT(BlueprintType)
struct GASSHOOTER_API FGSDamageNumber
{
	GENERATED_USTRUCT_BODY()

	/** 伤害数值 */
	float DamageAmount;

	/** 与伤害相关的游戏标签容器 */
	FGameplayTagContainer Tags;

	/** 默认构造函数 */
	FGSDamageNumber() {}

	/**
	 * 带参数的构造函数
	 * @param InDamageAmount 伤害数值
	 * @param InTags 伤害相关标签
	 */
	FGSDamageNumber(float InDamageAmount, FGameplayTagContainer InTags) : DamageAmount(InDamageAmount)
	{
		// 复制标签容器
		Tags.AppendTags(InTags);
	}
};

/**
* 游戏中的角色基类，所有具有能力系统组件的角色都将继承自此类。
* 此类不应被直接实例化，而应被继承使用。
*/
UCLASS()
class GASSHOOTER_API AGSCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	/**
	 * 构造函数，设置角色的默认属性
	 * @param ObjectInitializer 对象初始化器
	 */
	AGSCharacterBase(const class FObjectInitializer& ObjectInitializer);

	/** 角色死亡时触发的委托 */
	UPROPERTY(BlueprintAssignable, Category = "GASShooter|GSCharacter")
	FCharacterDiedDelegate OnCharacterDied;

	/**
	 * 实现IAbilitySystemInterface接口，获取角色的能力系统组件
	 * @return 能力系统组件指针
	 */
	virtual class UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/**
	 * 检查角色是否存活
	 * @return 如果角色存活返回true，否则返回false
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter")
	virtual bool IsAlive() const;

	/**
	 * 根据能力ID获取特定能力的等级
	 * @param AbilityID 能力输入ID
	 * @return 能力等级
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter")
	virtual int32 GetAbilityLevel(EGSAbilityInputID AbilityID) const;

	/**
	 * 移除所有角色能力。只能由服务器调用。在服务器上移除后，客户端也会同步移除。
	 */
	virtual void RemoveCharacterAbilities();

	/**
	 * 角色死亡处理函数
	 */
	virtual void Die();

	/**
	 * 完成角色死亡过程
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter")
	virtual void FinishDying();

	/**
	 * 添加伤害数字显示
	 * @param Damage 伤害数值
	 * @param DamageNumberTags 伤害数字标签
	 */
	virtual void AddDamageNumber(float Damage, FGameplayTagContainer DamageNumberTags);


	/**
	* 从GSAttributeSetBase获取属性的访问器
	**/

	/**
	 * 获取角色等级
	 * @return 角色等级
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	int32 GetCharacterLevel() const;

	/**
	 * 获取当前生命值
	 * @return 当前生命值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetHealth() const;

	/**
	 * 获取最大生命值
	 * @return 最大生命值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMaxHealth() const;

	/**
	 * 获取当前魔法值
	 * @return 当前魔法值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMana() const;

	/**
	 * 获取最大魔法值
	 * @return 最大魔法值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMaxMana() const;

	/**
	 * 获取当前耐力值
	 * @return 当前耐力值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetStamina() const;

	/**
	 * 获取最大耐力值
	 * @return 最大耐力值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMaxStamina() const;

	/**
	 * 获取当前护盾值
	 * @return 当前护盾值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetShield() const;

	/**
	 * 获取最大护盾值
	 * @return 最大护盾值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMaxShield() const;

	/**
	 * 获取当前移动速度值
	 * @return 当前移动速度
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMoveSpeed() const;

	/**
	 * 获取移动速度的基础值
	 * @return 移动速度基础值
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSCharacter|Attributes")
	float GetMoveSpeedBaseValue() const;

protected:
	/** 死亡状态标签 */
	FGameplayTag DeadTag;
	/** 死亡时需要移除的效果标签 */
	FGameplayTag EffectRemoveOnDeathTag;

	/** 伤害数字队列 */
	TArray<FGSDamageNumber> DamageNumberQueue;
	/** 伤害数字计时器句柄 */
	FTimerHandle DamageNumberTimer;
	
	/** 能力系统组件引用。如果角色有PlayerState，它将存在于PlayerState上，否则存在于这里。 */
	UPROPERTY()
	class UGSAbilitySystemComponent* AbilitySystemComponent;

	/** 属性集基础引用。如果角色有PlayerState，它将存在于PlayerState上，否则存在于这里。 */
	UPROPERTY()
	class UGSAttributeSetBase* AttributeSetBase;

	/** 角色名称 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|GSCharacter")
	FText CharacterName;

	/** 死亡动画蒙太奇 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Animation")
	UAnimMontage* DeathMontage;

	/** 死亡音效 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Audio")
	class USoundCue* DeathSound;

	/** 角色的默认能力。角色死亡时会被移除，重生时会重新授予。 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Abilities")
	TArray<TSubclassOf<class UGSGameplayAbility>> CharacterAbilities;

	/** 角色在生成/重生时初始化的默认属性。
	 * 这是一个即时游戏效果，用于覆盖在生成/重生时需要重置的属性值。 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Abilities")
	TSubclassOf<class UGameplayEffect> DefaultAttributes;

	/** 这些效果只在启动时应用一次 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Abilities")
	TArray<TSubclassOf<class UGameplayEffect>> StartupEffects;

	/** 伤害数字组件类 */
	UPROPERTY(EditAnywhere, Category = "GASShooter|UI")
	TSubclassOf<class UGSDamageTextWidgetComponent> DamageNumberClass;

	/**
	 * 游戏开始或角色生成时调用
	 */
	virtual void BeginPlay() override;

	/**
	 * 在服务器上授予能力。能力规格会复制到拥有的客户端。
	 */
	virtual void AddCharacterAbilities();

	/**
	 * 初始化角色的属性。必须在服务器上运行，但我们也在客户端上运行，
	 * 这样就不必等待。由于值应该相同，服务器向客户端的复制不会有影响。
	 */
	virtual void InitializeAttributes();

	/**
	 * 添加启动效果
	 */
	virtual void AddStartupEffects();

	/**
	 * 显示伤害数字
	 */
	virtual void ShowDamageNumber();


	/**
	* 属性设置器。仅在特殊情况下使用，如重生，否则使用游戏效果来改变属性。
	* 这些函数会改变属性的基础值。
	*/

	/**
	 * 设置生命值
	 * @param Health 新的生命值
	 */
	virtual void SetHealth(float Health);
	
	/**
	 * 设置魔法值
	 * @param Mana 新的魔法值
	 */
	virtual void SetMana(float Mana);
	
	/**
	 * 设置耐力值
	 * @param Stamina 新的耐力值
	 */
	virtual void SetStamina(float Stamina);
	
	/**
	 * 设置护盾值
	 * @param Shield 新的护盾值
	 */
	virtual void SetShield(float Shield);
};
