// Copyright 2024 Dan Kestranek.


#include "Characters/GSCharacterBase.h"
#include "Characters/Abilities/AttributeSets/GSAttributeSetBase.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "Characters/GSCharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"
#include "UI/GSDamageTextWidgetComponent.h"

/**
 * 构造函数，设置角色的默认属性
 * @param ObjectInitializer 对象初始化器，用于设置子对象类
 */
AGSCharacterBase::AGSCharacterBase(const class FObjectInitializer& ObjectInitializer) :
	Super(ObjectInitializer.SetDefaultSubobjectClass<UGSCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// 禁用角色的Tick更新
	PrimaryActorTick.bCanEverTick = false;

	// 设置碰撞响应
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);

	// 确保角色在所有客户端上都是相关的
	bAlwaysRelevant = true;

	// 缓存游戏标签
	DeadTag = FGameplayTag::RequestGameplayTag("State.Dead");
	EffectRemoveOnDeathTag = FGameplayTag::RequestGameplayTag("Effect.RemoveOnDeath");

	// 硬编码伤害数字类，避免为每个蓝图子类手动设置
	DamageNumberClass = StaticLoadClass(UObject::StaticClass(), nullptr, TEXT("/Game/GASShooter/UI/WC_DamageText.WC_DamageText_C"));
	if (!DamageNumberClass)
	{
		UE_LOG(LogTemp, Error, TEXT("%s() Failed to find DamageNumberClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
	}
}

/**
 * 获取角色的能力系统组件
 * @return 能力系统组件指针
 */
UAbilitySystemComponent* AGSCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

/**
 * 检查角色是否存活
 * @return 如果角色生命值大于0则返回true，否则返回false
 */
bool AGSCharacterBase::IsAlive() const
{
	return GetHealth() > 0.0f;
}

/**
 * 获取特定能力的等级
 * @param AbilityID 能力输入ID
 * @return 能力等级（当前硬编码为1，待实现）
 */
int32 AGSCharacterBase::GetAbilityLevel(EGSAbilityInputID AbilityID) const
{
	//TODO：实现基于AbilityID的能力等级获取
	return 1;
}

/**
 * 移除所有角色能力
 * 注意：此方法只能在服务器上调用
 */
void AGSCharacterBase::RemoveCharacterAbilities()
{
	// 仅在服务器上执行，且确保能力系统组件有效且已授予能力
	if (GetLocalRole() != ROLE_Authority || !IsValid(AbilitySystemComponent) || !AbilitySystemComponent->bCharacterAbilitiesGiven)
	{
		return;
	}

	// 收集所有需要移除的能力。这会检查确保能力在启动时的'CharacterAbilities'数组中
	TArray<FGameplayAbilitySpecHandle> AbilitiesToRemove;
	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if ((Spec.SourceObject == this) && CharacterAbilities.Contains(Spec.Ability->GetClass()))
		{
			AbilitiesToRemove.Add(Spec.Handle);
		}
	}

	// 使用两次遍历来确保移除操作在收集完所有需要移除的能力后进行
	for (int32 i = 0; i < AbilitiesToRemove.Num(); i++)
	{
		AbilitySystemComponent->ClearAbility(AbilitiesToRemove[i]);
	}

	// 标记能力已被移除
	AbilitySystemComponent->bCharacterAbilitiesGiven = false;
}

/**
 * 处理角色死亡过程
 * 注意：此方法仅在服务器上运行
 */
void AGSCharacterBase::Die()
{
	// 仅在服务器上执行
	RemoveCharacterAbilities();

	// 禁用胶囊体碰撞
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// 停止角色移动
	GetCharacterMovement()->GravityScale = 0;
	GetCharacterMovement()->Velocity = FVector(0);

	// 广播角色死亡事件
	OnCharacterDied.Broadcast(this);

	// 处理能力系统相关的死亡逻辑
	if (IsValid(AbilitySystemComponent))
	{
		// 取消所有能力
		AbilitySystemComponent->CancelAllAbilities();

		// 移除死亡时需要移除的效果
		FGameplayTagContainer EffectTagsToRemove;
		EffectTagsToRemove.AddTag(EffectRemoveOnDeathTag);
		int32 NumEffectsRemoved = AbilitySystemComponent->RemoveActiveEffectsWithTags(EffectTagsToRemove);

		// 添加死亡标签
		AbilitySystemComponent->AddLooseGameplayTag(DeadTag);
	}

	// 播放死亡音效
	//TODO：替换为本地执行的GameplayCue
	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}

	// 播放死亡动画蒙太奇或直接完成死亡
	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}
	else
	{
		FinishDying();
	}
}

/**
 * 完成角色死亡过程
 * 销毁角色Actor
 */
void AGSCharacterBase::FinishDying()
{
	Destroy();
}

/**
 * 添加伤害数字到队列
 * @param Damage 伤害数值
 * @param DamageNumberTags 伤害数字相关标签
 */
void AGSCharacterBase::AddDamageNumber(float Damage, FGameplayTagContainer DamageNumberTags)
{
	// 将伤害数字添加到队列
	DamageNumberQueue.Add(FGSDamageNumber(Damage, DamageNumberTags));

	// 如果伤害数字计时器未激活，则启动它
	if (!GetWorldTimerManager().IsTimerActive(DamageNumberTimer))
	{
		GetWorldTimerManager().SetTimer(DamageNumberTimer, this, &AGSCharacterBase::ShowDamageNumber, 0.1f, true, 0.0f);
	}
}

/**
 * 获取角色等级
 * @return 角色等级（当前硬编码为1，待实现）
 */
int32 AGSCharacterBase::GetCharacterLevel() const
{
	//TODO：实现角色等级获取
	return 1;
}

/**
 * 获取当前生命值
 * @return 当前生命值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetHealth() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetHealth();
	}

	return 0.0f;
}

/**
 * 获取最大生命值
 * @return 最大生命值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMaxHealth() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMaxHealth();
	}
	
	return 0.0f;
}

/**
 * 获取当前魔法值
 * @return 当前魔法值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMana() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMana();
	}

	return 0.0f;
}

/**
 * 获取最大魔法值
 * @return 最大魔法值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMaxMana() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMaxMana();
	}

	return 0.0f;
}

/**
 * 获取当前耐力值
 * @return 当前耐力值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetStamina() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetStamina();
	}

	return 0.0f;
}

/**
 * 获取最大耐力值
 * @return 最大耐力值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMaxStamina() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMaxStamina();
	}

	return 0.0f;
}

/**
 * 获取当前护盾值
 * @return 当前护盾值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetShield() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetShield();
	}

	return 0.0f;
}

/**
 * 获取最大护盾值
 * @return 最大护盾值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMaxShield() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMaxShield();
	}

	return 0.0f;
}

/**
 * 获取当前移动速度
 * @return 当前移动速度，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMoveSpeed() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMoveSpeed();
	}

	return 0.0f;
}

/**
 * 获取移动速度的基础值（不计算任何临时加成）
 * @return 移动速度基础值，如果属性集无效则返回0
 */
float AGSCharacterBase::GetMoveSpeedBaseValue() const
{
	if (IsValid(AttributeSetBase))
	{
		return AttributeSetBase->GetMoveSpeedAttribute().GetGameplayAttributeData(AttributeSetBase)->GetBaseValue();
	}

	return 0.0f;
}

/**
 * 游戏开始或角色生成时调用
 */
void AGSCharacterBase::BeginPlay()
{
	Super::BeginPlay();
}

/**
 * 向角色授予能力
 * 注意：此方法仅在服务器上执行
 */
void AGSCharacterBase::AddCharacterAbilities()
{
	// 仅在服务器上执行，且确保能力系统组件有效且尚未授予能力
	if (GetLocalRole() != ROLE_Authority || !IsValid(AbilitySystemComponent) || AbilitySystemComponent->bCharacterAbilitiesGiven)
	{
		return;
	}

	// 遍历所有默认角色能力并授予它们
	for (TSubclassOf<UGSGameplayAbility>& StartupAbility : CharacterAbilities)
	{
		AbilitySystemComponent->GiveAbility(
			FGameplayAbilitySpec(StartupAbility, GetAbilityLevel(StartupAbility.GetDefaultObject()->AbilityID), static_cast<int32>(StartupAbility.GetDefaultObject()->AbilityInputID), this));
	}

	// 标记能力已被授予
	AbilitySystemComponent->bCharacterAbilitiesGiven = true;
}

/**
 * 初始化角色属性
 * 注意：此方法可以在服务器和客户端上运行
 */
void AGSCharacterBase::InitializeAttributes()
{
	// 确保能力系统组件有效
	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	// 检查是否设置了默认属性
	if (!DefaultAttributes)
	{
		UE_LOG(LogTemp, Error, TEXT("%s() Missing DefaultAttributes for %s. Please fill in the character's Blueprint."), *FString(__FUNCTION__), *GetName());
		return;
	}

	// 可以在服务器和客户端上运行
	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	// 创建并应用默认属性效果
	FGameplayEffectSpecHandle NewHandle = AbilitySystemComponent->MakeOutgoingSpec(DefaultAttributes, GetCharacterLevel(), EffectContext);
	if (NewHandle.IsValid())
	{
		FActiveGameplayEffectHandle ActiveGEHandle = AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*NewHandle.Data.Get());
	}
}

/**
 * 添加启动效果到角色
 * 注意：此方法仅在服务器上执行
 */
void AGSCharacterBase::AddStartupEffects()
{
	// 仅在服务器上执行，且确保能力系统组件有效且尚未应用启动效果
	if (GetLocalRole() != ROLE_Authority || !IsValid(AbilitySystemComponent) || AbilitySystemComponent->bStartupEffectsApplied)
	{
		return;
	}

	// 创建效果上下文
	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	// 遍历所有启动效果并应用它们
	for (TSubclassOf<UGameplayEffect> GameplayEffect : StartupEffects)
	{
		FGameplayEffectSpecHandle NewHandle = AbilitySystemComponent->MakeOutgoingSpec(GameplayEffect, GetCharacterLevel(), EffectContext);
		if (NewHandle.IsValid())
		{
			FActiveGameplayEffectHandle ActiveGEHandle = AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*NewHandle.Data.Get(), AbilitySystemComponent);
		}
	}

	// 标记启动效果已被应用
	AbilitySystemComponent->bStartupEffectsApplied = true;
}

/**
 * 显示伤害数字
 * 从队列中获取伤害数字并创建相应的UI组件显示
 */
void AGSCharacterBase::ShowDamageNumber()
{
	// 检查伤害数字队列是否有内容且角色仍然有效
	if (DamageNumberQueue.Num() > 0 && IsValid(this))
	{
		// 创建伤害数字组件
		UGSDamageTextWidgetComponent* DamageText = NewObject<UGSDamageTextWidgetComponent>(this, DamageNumberClass);
		// 注册组件
		DamageText->RegisterComponent();
		// 附加到角色根组件
		DamageText->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		// 设置伤害数字和标签
		DamageText->SetDamageText(DamageNumberQueue[0].DamageAmount, DamageNumberQueue[0].Tags);

		// 如果队列为空，清除计时器
		if (DamageNumberQueue.Num() < 1)
		{
			GetWorldTimerManager().ClearTimer(DamageNumberTimer);
		}

		// 从队列中移除已处理的伤害数字
		DamageNumberQueue.RemoveAt(0);
	}
}

/**
 * 设置角色生命值
 * @param Health 新的生命值
 */
void AGSCharacterBase::SetHealth(float Health)
{
	if (IsValid(AttributeSetBase))
	{
		AttributeSetBase->SetHealth(Health);
	}
}

/**
 * 设置角色魔法值
 * @param Mana 新的魔法值
 */
void AGSCharacterBase::SetMana(float Mana)
{
	if (IsValid(AttributeSetBase))
	{
		AttributeSetBase->SetMana(Mana);
	}
}

/**
 * 设置角色耐力值
 * @param Stamina 新的耐力值
 */
void AGSCharacterBase::SetStamina(float Stamina)
{
	if (IsValid(AttributeSetBase))
	{
		AttributeSetBase->SetStamina(Stamina);
	}
}

/**
 * 设置角色护盾值
 * @param Shield 新的护盾值
 */
void AGSCharacterBase::SetShield(float Shield)
{
	if (IsValid(AttributeSetBase))
	{
		AttributeSetBase->SetShield(Shield);
	}
}
