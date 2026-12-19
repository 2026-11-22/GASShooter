// Copyright 2024 Dan Kestranek.


#include "Player/GSPlayerState.h"
#include "Characters/Abilities/AttributeSets/GSAmmoAttributeSet.h"
#include "Characters/Abilities/AttributeSets/GSAttributeSetBase.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "Player/GSPlayerController.h"
#include "UI/GSFloatingStatusBarWidget.h"
#include "UI/GSHUDWidget.h"
#include "Weapons/GSWeapon.h"

/**
 * 构造函数，初始化能力系统组件、属性集和游戏标签
 */
AGSPlayerState::AGSPlayerState()
{
	// 创建能力系统组件并设置为显式复制
	AbilitySystemComponent = CreateDefaultSubobject<UGSAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);

	// 混合模式意味着只向自己复制GEs，而不向模拟代理复制。如果另一个GDPlayerState（英雄）收到GE，
	// 服务器不会告诉我们。属性、游戏标签和游戏提示仍然会复制给我们。
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// 创建属性集，默认情况下会复制
	// 将其作为AbilitySystemComponent拥有者的子对象添加
	// 会自动将AttributeSet注册到AbilitySystemComponent
	AttributeSetBase = CreateDefaultSubobject<UGSAttributeSetBase>(TEXT("AttributeSetBase"));

	// 创建弹药属性集
	AmmoAttributeSet = CreateDefaultSubobject<UGSAmmoAttributeSet>(TEXT("AmmoAttributeSet"));

	// 将PlayerState的NetUpdateFrequency设置为与Character相同。
	// 默认情况下PlayerStates的更新频率非常低，会在能力系统中引入明显的延迟。
	// 100对于发布游戏可能太高，可以根据需要调整。
	SetNetUpdateFrequency(100.0f);

	// 设置游戏标签
	DeadTag = FGameplayTag::RequestGameplayTag("State.Dead");
	KnockedDownTag = FGameplayTag::RequestGameplayTag("State.KnockedDown");
}

/**
 * 获取能力系统组件（实现IAbilitySystemInterface接口）
 * @return 能力系统组件指针
 */
UAbilitySystemComponent* AGSPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

/**
 * 获取基本属性集组件
 * @return 基本属性集组件指针
 */
UGSAttributeSetBase* AGSPlayerState::GetAttributeSetBase() const
{
	return AttributeSetBase;
}

/**
 * 获取弹药属性集组件
 * @return 弹药属性集组件指针
 */
UGSAmmoAttributeSet* AGSPlayerState::GetAmmoAttributeSet() const
{
	return AmmoAttributeSet;
}

/**
 * 检查玩家是否存活
 * @return 如果生命值大于0则返回true
 */
bool AGSPlayerState::IsAlive() const
{
	return GetHealth() > 0.0f;
}

/**
 * 显示能力确认提示
 * @param bShowPrompt 是否显示提示
 */
void AGSPlayerState::ShowAbilityConfirmPrompt(bool bShowPrompt)
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(GetOwner());
	if (PC)
	{
		UGSHUDWidget* HUD = PC->GetGSHUD();
		if (HUD)
		{
			HUD->ShowAbilityConfirmPrompt(bShowPrompt);
		}
	}
}

/**
 * 显示交互提示
 * @param InteractionDuration 交互持续时间
 */
void AGSPlayerState::ShowInteractionPrompt(float InteractionDuration)
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(GetOwner());
	if (PC)
	{
		UGSHUDWidget* HUD = PC->GetGSHUD();
		if (HUD)
		{
			HUD->ShowInteractionPrompt(InteractionDuration);
		}
	}
}

/**
 * 隐藏交互提示
 */
void AGSPlayerState::HideInteractionPrompt()
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(GetOwner());
	if (PC)
	{
		UGSHUDWidget* HUD = PC->GetGSHUD();
		if (HUD)
		{
			HUD->HideInteractionPrompt();
		}
	}
}

/**
 * 开始交互计时器
 * @param InteractionDuration 交互持续时间
 */
void AGSPlayerState::StartInteractionTimer(float InteractionDuration)
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(GetOwner());
	if (PC)
	{
		UGSHUDWidget* HUD = PC->GetGSHUD();
		if (HUD)
		{
			HUD->StartInteractionTimer(InteractionDuration);
		}
	}
}

/**
 * 停止交互计时器（交互被中断时调用）
 */
void AGSPlayerState::StopInteractionTimer()
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(GetOwner());
	if (PC)
	{
		UGSHUDWidget* HUD = PC->GetGSHUD();
		if (HUD)
		{
			HUD->StopInteractionTimer();
		}
	}
}

/**
 * 获取当前生命值
 * @return 当前生命值
 */
float AGSPlayerState::GetHealth() const
{
	return AttributeSetBase->GetHealth();
}

/**
 * 获取最大生命值
 * @return 最大生命值
 */
float AGSPlayerState::GetMaxHealth() const
{
	return AttributeSetBase->GetMaxHealth();
}

/**
 * 获取生命回复速率
 * @return 生命回复速率
 */
float AGSPlayerState::GetHealthRegenRate() const
{
	return AttributeSetBase->GetHealthRegenRate();
}

/**
 * 获取当前魔法值
 * @return 当前魔法值
 */
float AGSPlayerState::GetMana() const
{
	return AttributeSetBase->GetMana();
}

/**
 * 获取最大魔法值
 * @return 最大魔法值
 */
float AGSPlayerState::GetMaxMana() const
{
	return AttributeSetBase->GetMaxMana();
}

/**
 * 获取魔法回复速率
 * @return 魔法回复速率
 */
float AGSPlayerState::GetManaRegenRate() const
{
	return AttributeSetBase->GetManaRegenRate();
}

/**
 * 获取当前耐力值
 * @return 当前耐力值
 */
float AGSPlayerState::GetStamina() const
{
	return AttributeSetBase->GetStamina();
}

/**
 * 获取最大耐力值
 * @return 最大耐力值
 */
float AGSPlayerState::GetMaxStamina() const
{
	return AttributeSetBase->GetMaxStamina();
}

/**
 * 获取耐力回复速率
 * @return 耐力回复速率
 */
float AGSPlayerState::GetStaminaRegenRate() const
{
	return AttributeSetBase->GetStaminaRegenRate();
}

/**
 * 获取当前护盾值
 * @return 当前护盾值
 */
float AGSPlayerState::GetShield() const
{
	return AttributeSetBase->GetShield();
}

/**
 * 获取最大护盾值
 * @return 最大护盾值
 */
float AGSPlayerState::GetMaxShield() const
{
	return AttributeSetBase->GetMaxShield();
}

/**
 * 获取护盾回复速率
 * @return 护盾回复速率
 */
float AGSPlayerState::GetShieldRegenRate() const
{
	return AttributeSetBase->GetShieldRegenRate();
}

/**
 * 获取护甲值
 * @return 护甲值
 */
float AGSPlayerState::GetArmor() const
{
	return AttributeSetBase->GetArmor();
}

/**
 * 获取移动速度
 * @return 移动速度
 */
float AGSPlayerState::GetMoveSpeed() const
{
	return AttributeSetBase->GetMoveSpeed();
}

/**
 * 获取角色等级
 * @return 角色等级
 */
int32 AGSPlayerState::GetCharacterLevel() const
{
	return AttributeSetBase->GetCharacterLevel();
}

/**
 * 获取当前经验值
 * @return 当前经验值
 */
int32 AGSPlayerState::GetXP() const
{
	return AttributeSetBase->GetXP();
}

/**
 * 获取击杀后获得的经验值奖励
 * @return 经验值奖励
 */
int32 AGSPlayerState::GetXPBounty() const
{
	return AttributeSetBase->GetXPBounty();
}

/**
 * 获取当前金币数量
 * @return 当前金币数量
 */
int32 AGSPlayerState::GetGold() const
{
	return AttributeSetBase->GetGold();
}

/**
 * 获取击杀后获得的金币奖励
 * @return 金币奖励
 */
int32 AGSPlayerState::GetGoldBounty() const
{
	return AttributeSetBase->GetGoldBounty();
}

/**
 * 获取主武器弹夹弹药数量
 * @return 主武器弹夹弹药数量，如果没有英雄角色则返回0
 */
int32 AGSPlayerState::GetPrimaryClipAmmo() const
{
	AGSHeroCharacter* Hero = GetPawn<AGSHeroCharacter>();
	if (Hero)
	{
		return Hero->GetPrimaryClipAmmo();
	}

	return 0;
}

/**
 * 获取主武器备用弹药数量
 * @return 主武器备用弹药数量，如果没有英雄角色、当前武器或弹药类型无效则返回0
 */
int32 AGSPlayerState::GetPrimaryReserveAmmo() const
{
	AGSHeroCharacter* Hero = GetPawn<AGSHeroCharacter>();
	if (Hero && Hero->GetCurrentWeapon() && AmmoAttributeSet)
	{
		// 从武器的主要弹药类型获取对应的备用弹药属性
		FGameplayAttribute Attribute = AmmoAttributeSet->GetReserveAmmoAttributeFromTag(Hero->GetCurrentWeapon()->PrimaryAmmoType);
		if (Attribute.IsValid())
		{
			// 获取该属性的当前数值
			return AbilitySystemComponent->GetNumericAttribute(Attribute);
		}
	}

	return 0;
}

/**
 * 游戏开始时调用，设置属性变化和标签变化回调
 */
void AGSPlayerState::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		// 设置属性变化回调
		HealthChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSetBase->GetHealthAttribute()).AddUObject(this, &AGSPlayerState::HealthChanged);

		// 设置标签变化回调
		AbilitySystemComponent->RegisterGameplayTagEvent(KnockedDownTag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &AGSPlayerState::KnockDownTagChanged);
	}
}

/**
 * 生命值变化回调函数，处理击倒和死亡逻辑
 * @param Data 包含生命值变化信息的数据
 */
void AGSPlayerState::HealthChanged(const FOnAttributeChangeData& Data)
{
	// 检查并处理击倒和死亡
	AGSHeroCharacter* Hero = Cast<AGSHeroCharacter>(GetPawn());
	if (IsValid(Hero) && !IsAlive() && !AbilitySystemComponent->HasMatchingGameplayTag(DeadTag))
	{
		if (Hero)
		{
			// 如果没有被击倒标签，则执行击倒动作
			if (!AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag))
			{
				Hero->KnockDown();
			}
			// 如果已经被击倒，则执行死亡动作
			else
			{
				Hero->FinishDying();
			}
		}
	}
}

/**
 * 击倒标签变化回调函数，处理击倒和复活效果
 * @param CallbackTag 变化的标签
 * @param NewCount 标签的新计数
 */
void AGSPlayerState::KnockDownTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	AGSHeroCharacter* Hero = Cast<AGSHeroCharacter>(GetPawn());
	if (!IsValid(Hero))
	{
		return;
	}

	// 如果标签计数大于0，播放击倒效果
	if (NewCount > 0)
	{
		Hero->PlayKnockDownEffects();
	}
	// 如果标签计数小于1且没有死亡标签，播放复活效果
	else if (NewCount < 1 && !AbilitySystemComponent->HasMatchingGameplayTag(DeadTag))
	{
		Hero->PlayReviveEffects();
	}
}
