// Copyright 2024 Dan Kestranek.

// 包含必要的头文件
#include "Characters/Abilities/GSGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Abilities/GSTargetType.h"
#include "Characters/GSCharacterBase.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "GameplayTagContainer.h"
#include "GSBlueprintFunctionLibrary.h"
#include "Player/GSPlayerController.h"
#include "Weapons/GSWeapon.h"

/**
 * UGSGameplayAbility类构造函数
 * 初始化能力的基本属性和设置默认值
 */
UGSGameplayAbility::UGSGameplayAbility()
{
	// 设置能力实例化策略为每个Actor一个实例
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// 设置能力激活相关标志
	bActivateAbilityOnGranted = false; // 授予能力时不自动激活
	bActivateOnInput = true; // 通过输入激活能力
	bSourceObjectMustEqualCurrentWeaponToActivate = false; // 不要求源对象必须等于当前武器才能激活
	bCannotActivateWhileInteracting = true; // 交互时不能激活能力

	// UGSAbilitySystemGlobals尚未初始化标签，这里直接设置阻止激活的标签
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag("State.Dead")); // 死亡状态下阻止激活
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag("State.KnockedDown")); // 被击倒状态下阻止激活

	// 添加能力拥有的标签
	ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag("Ability.BlocksInteraction")); // 激活时会阻止交互

	// 设置交互相关标签
	InteractingTag = FGameplayTag::RequestGameplayTag("State.Interacting"); // 交互状态标签
	InteractingRemovalTag = FGameplayTag::RequestGameplayTag("State.InteractingRemoval"); // 移除交互状态标签
}

/**
 * 当能力的Avatar（拥有者）设置时调用
 * @param ActorInfo 包含能力拥有者信息的结构体
 * @param Spec 能力规格信息
 */
void UGSGameplayAbility::OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnAvatarSet(ActorInfo, Spec);

	// 如果设置了授予时激活，则尝试激活能力
	if (bActivateAbilityOnGranted)
	{
		ActorInfo->AbilitySystemComponent->TryActivateAbility(Spec.Handle, false);
	}
}

/**
 * 从Actor数组创建目标数据句柄
 * @param TargetActors 目标Actor数组
 * @return 创建的目标数据句柄
 */
FGameplayAbilityTargetDataHandle UGSGameplayAbility::MakeGameplayAbilityTargetDataHandleFromActorArray(const TArray<AActor*> TargetActors)
{
	if (TargetActors.Num() > 0)
	{
		// 创建新的Actor数组目标数据
		FGameplayAbilityTargetData_ActorArray* NewData = new FGameplayAbilityTargetData_ActorArray();
		NewData->TargetActorArray.Append(TargetActors);
		return FGameplayAbilityTargetDataHandle(NewData);
	}

	return FGameplayAbilityTargetDataHandle();
}

/**
 * 从命中结果数组创建目标数据句柄
 * @param HitResults 命中结果数组
 * @return 创建的目标数据句柄
 */
FGameplayAbilityTargetDataHandle UGSGameplayAbility::MakeGameplayAbilityTargetDataHandleFromHitResults(const TArray<FHitResult> HitResults)
{
	FGameplayAbilityTargetDataHandle TargetData;

	// 为每个命中结果创建单独的目标数据
	for (const FHitResult& HitResult : HitResults)
	{
		FGameplayAbilityTargetData_SingleTargetHit* NewData = new FGameplayAbilityTargetData_SingleTargetHit(HitResult);
		TargetData.Add(NewData);
	}

	return TargetData;
}

/**
 * 从效果容器创建效果容器规格
 * @param Container 游戏效果容器
 * @param EventData 游戏事件数据
 * @param OverrideGameplayLevel 覆盖的游戏等级
 * @return 创建的效果容器规格
 */
FGSGameplayEffectContainerSpec UGSGameplayAbility::MakeEffectContainerSpecFromContainer(const FGSGameplayEffectContainer& Container, const FGameplayEventData& EventData, int32 OverrideGameplayLevel)
{
	// 首先获取Actor信息
	FGSGameplayEffectContainerSpec ReturnSpec;
	AActor* OwningActor = GetOwningActorFromActorInfo();
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	AGSCharacterBase* AvatarCharacter = Cast<AGSCharacterBase>(AvatarActor);
	UGSAbilitySystemComponent* OwningASC = UGSAbilitySystemComponent::GetAbilitySystemComponentFromActor(OwningActor);

	if (OwningASC)
	{
		// 如果有目标类型，则执行目标选择逻辑
		if (Container.TargetType.Get())
		{
			TArray<FHitResult> HitResults;
			TArray<AActor*> TargetActors;
			TArray<FGameplayAbilityTargetDataHandle> TargetData;
			const UGSTargetType* TargetTypeCDO = Container.TargetType.GetDefaultObject();
			TargetTypeCDO->GetTargets(AvatarCharacter, AvatarActor, EventData, TargetData, HitResults, TargetActors);
			ReturnSpec.AddTargets(TargetData, HitResults, TargetActors);
		}

		// 如果没有覆盖等级，则使用能力等级
		if (OverrideGameplayLevel == INDEX_NONE)
		{
			//OverrideGameplayLevel = OwningASC->GetDefaultAbilityLevel();
			OverrideGameplayLevel = GetAbilityLevel();
		}

		// 为每个应用的效果构建GameplayEffectSpecs
		for (const TSubclassOf<UGameplayEffect>& EffectClass : Container.TargetGameplayEffectClasses)
		{
			ReturnSpec.TargetGameplayEffectSpecs.Add(MakeOutgoingGameplayEffectSpec(EffectClass, OverrideGameplayLevel));
		}
	}
	return ReturnSpec;
}

/**
 * 通过容器标签创建效果容器规格
 * @param ContainerTag 容器标签
 * @param EventData 游戏事件数据
 * @param OverrideGameplayLevel 覆盖的游戏等级
 * @return 创建的效果容器规格
 */
FGSGameplayEffectContainerSpec UGSGameplayAbility::MakeEffectContainerSpec(FGameplayTag ContainerTag, const FGameplayEventData& EventData, int32 OverrideGameplayLevel)
{
	// 在效果容器映射中查找指定标签的容器
	FGSGameplayEffectContainer* FoundContainer = EffectContainerMap.Find(ContainerTag);

	if (FoundContainer)
	{
		// 如果找到容器，则从容器创建规格
		return MakeEffectContainerSpecFromContainer(*FoundContainer, EventData, OverrideGameplayLevel);
	}
	return FGSGameplayEffectContainerSpec();
}

/**
 * 应用效果容器规格
 * @param ContainerSpec 要应用的效果容器规格
 * @return 应用的游戏效果句柄数组
 */
TArray<FActiveGameplayEffectHandle> UGSGameplayAbility::ApplyEffectContainerSpec(const FGSGameplayEffectContainerSpec& ContainerSpec)
{
	TArray<FActiveGameplayEffectHandle> AllEffects;

	// 遍历效果规格列表并将它们应用到目标数据
	for (const FGameplayEffectSpecHandle& SpecHandle : ContainerSpec.TargetGameplayEffectSpecs)
	{
		AllEffects.Append(K2_ApplyGameplayEffectSpecToTarget(SpecHandle, ContainerSpec.TargetData));
	}
	return AllEffects;
}

/**
 * BlueprintCallable版本的GetSourceObject方法
 * @param Handle 能力规格句柄
 * @param ActorInfo 能力Actor信息
 * @return 能力的源对象
 */
UObject* UGSGameplayAbility::K2_GetSourceObject(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo) const
{
	return GetSourceObject(Handle, &ActorInfo);
}

/**
 * 批量RPC尝试激活能力
 * @param InAbilityHandle 要激活的能力句柄
 * @param EndAbilityImmediately 是否立即结束能力
 * @return 是否成功执行批量RPC激活
 */
bool UGSGameplayAbility::BatchRPCTryActivateAbility(FGameplayAbilitySpecHandle InAbilityHandle, bool EndAbilityImmediately)
{
	UGSAbilitySystemComponent* GSASC = Cast<UGSAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo());
	if (GSASC)
	{
		return GSASC->BatchRPCTryActivateAbility(InAbilityHandle, EndAbilityImmediately);
	}

	return false;
}

/**
 * 从外部结束能力
 */
void UGSGameplayAbility::ExternalEndAbility()
{
	check(CurrentActorInfo);

	bool bReplicateEndAbility = true;
	bool bWasCancelled = false;
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bReplicateEndAbility, bWasCancelled);
}

/**
 * 获取当前预测键状态
 * @return 预测键状态的字符串表示
 */
FString UGSGameplayAbility::GetCurrentPredictionKeyStatus()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	return ASC->ScopedPredictionKey.ToString() + " is valid for more prediction: " + (ASC->ScopedPredictionKey.IsValidForMorePrediction() ? TEXT("true") : TEXT("false"));
}

/**
 * 检查预测键是否对更多预测有效
 * @return 预测键是否有效
 */
bool UGSGameplayAbility::IsPredictionKeyValidForMorePrediction() const
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	return ASC->ScopedPredictionKey.IsValidForMorePrediction();
}

/**
 * 检查能力是否可以激活
 * @param Handle 能力规格句柄
 * @param ActorInfo 能力Actor信息
 * @param SourceTags 源标签
 * @param TargetTags 目标标签
 * @param OptionalRelevantTags 可选的相关标签
 * @return 能力是否可以激活
 */
bool UGSGameplayAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	// 检查是否在交互中
	if (bCannotActivateWhileInteracting)
	{
		UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
		if (ASC->GetTagCount(InteractingTag) > ASC->GetTagCount(InteractingRemovalTag))
		{
			return false;
		}
	}

	// 检查源对象是否必须等于当前武器
	if (bSourceObjectMustEqualCurrentWeaponToActivate)
	{
		AGSHeroCharacter* Hero = Cast<AGSHeroCharacter>(ActorInfo->AvatarActor);
		if (Hero && Hero->GetCurrentWeapon() && (UObject*)Hero->GetCurrentWeapon() == GetSourceObject(Handle, ActorInfo))
		{
			return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
		}
		else
		{
			return false;
		}
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

/**
 * 检查能力的消耗条件是否满足
 * @param Handle 能力规格句柄
 * @param ActorInfo 能力Actor信息
 * @param OptionalRelevantTags 可选的相关标签
 * @return 消耗条件是否满足
 */
bool UGSGameplayAbility::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags) && GSCheckCost(Handle, *ActorInfo);
}

/**
 * 自定义检查消耗的实现（BlueprintImplementableEvent）
 * @param Handle 能力规格句柄
 * @param ActorInfo 能力Actor信息
 * @return 消耗条件是否满足
 */
bool UGSGameplayAbility::GSCheckCost_Implementation(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo) const
{
	return true;
}

/**
 * 应用能力消耗
 * @param Handle 能力规格句柄
 * @param ActorInfo 能力Actor信息
 * @param ActivationInfo 能力激活信息
 */
void UGSGameplayAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	GSApplyCost(Handle, *ActorInfo, ActivationInfo);
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);
}

/**
 * 设置HUD准星
 * @param ReticleClass 要设置的准星类
 */
void UGSGameplayAbility::SetHUDReticle(TSubclassOf<UGSHUDReticle> ReticleClass)
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(CurrentActorInfo->PlayerController);
	if (PC)
	{
		PC->SetHUDReticle(ReticleClass);
	}
}

/**
 * 重置HUD准星为默认值
 */
void UGSGameplayAbility::ResetHUDReticle()
{
	AGSPlayerController* PC = Cast<AGSPlayerController>(CurrentActorInfo->PlayerController);
	if (PC)
	{
		AGSHeroCharacter* Hero = Cast<AGSHeroCharacter>(CurrentActorInfo->AvatarActor);
		if (Hero && Hero->GetCurrentWeapon())
		{
			// 如果有当前武器，则使用武器的主准星
			PC->SetHUDReticle(Hero->GetCurrentWeapon()->GetPrimaryHUDReticleClass());
		}
		else
		{
			// 否则清除准星
			PC->SetHUDReticle(nullptr);
		}
	}
}

/**
 * 发送目标数据到服务器（用于网络同步）
 * @param TargetData 要发送的目标数据
 */
void UGSGameplayAbility::SendTargetDataToServer(const FGameplayAbilityTargetDataHandle& TargetData)
{
	if (IsPredictingClient())
	{
		UAbilitySystemComponent* ASC = CurrentActorInfo->AbilitySystemComponent.Get();
		check(ASC);

		FScopedPredictionWindow	ScopedPrediction(ASC, IsPredictingClient());

		FGameplayTag ApplicationTag; // Fixme: where would this be useful?
		CurrentActorInfo->AbilitySystemComponent->CallServerSetReplicatedTargetData(CurrentSpecHandle,
			CurrentActivationInfo.GetActivationPredictionKey(), TargetData, ApplicationTag, ASC->ScopedPredictionKey);
	}
}

/**
 * 检查能力输入是否被按下
 * @return 输入是否被按下
 */
bool UGSGameplayAbility::IsInputPressed() const
{
	FGameplayAbilitySpec* Spec = GetCurrentAbilitySpec();
	return Spec && Spec->InputPressed;
}

/**
 * 获取指定网格组件的当前动画蒙太奇
 * @param InMesh 要检查的骨架网格组件
 * @return 当前正在播放的动画蒙太奇，如果没有则为nullptr
 */
UAnimMontage* UGSGameplayAbility::GetCurrentMontageForMesh(USkeletalMeshComponent* InMesh)
{
	FAbilityMeshMontage AbilityMeshMontage;
	if (FindAbillityMeshMontage(InMesh, AbilityMeshMontage))
	{
		return AbilityMeshMontage.Montage;
	}

	return nullptr;
}

/**
 * 为指定网格组件设置当前动画蒙太奇
 * @param InMesh 要设置的骨架网格组件
 * @param InCurrentMontage 要设置的动画蒙太奇
 */
void UGSGameplayAbility::SetCurrentMontageForMesh(USkeletalMeshComponent* InMesh, UAnimMontage* InCurrentMontage)
{
	ensure(IsInstantiated());

	FAbilityMeshMontage AbilityMeshMontage;
	if (FindAbillityMeshMontage(InMesh, AbilityMeshMontage))
	{
		AbilityMeshMontage.Montage = InCurrentMontage;
	}
	else
	{
		CurrentAbilityMeshMontages.Add(FAbilityMeshMontage(InMesh, InCurrentMontage));
	}
}

/**
 * 查找指定网格组件的能力网格蒙太奇数据
 * @param InMesh 要查找的骨架网格组件
 * @param InAbilityMeshMontage 找到的能力网格蒙太奇数据（输出参数）
 * @return 是否找到
 */
bool UGSGameplayAbility::FindAbillityMeshMontage(USkeletalMeshComponent* InMesh, FAbilityMeshMontage& InAbilityMeshMontage)
{
	for (FAbilityMeshMontage& MeshMontage : CurrentAbilityMeshMontages)
	{
		if (MeshMontage.Mesh == InMesh)
		{
			InAbilityMeshMontage = MeshMontage;
			return true;
		}
	}

	return false;
}

/**
 * 为指定网格组件的蒙太奇跳转到特定节
 * @param InMesh 要操作的骨架网格组件
 * @param SectionName 要跳转到的节名称
 */
void UGSGameplayAbility::MontageJumpToSectionForMesh(USkeletalMeshComponent* InMesh, FName SectionName)
{
	check(CurrentActorInfo);

	UGSAbilitySystemComponent* const AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (AbilitySystemComponent->IsAnimatingAbilityForAnyMesh(this))
	{
		AbilitySystemComponent->CurrentMontageJumpToSectionForMesh(InMesh, SectionName);
	}
}

/**
 * 为指定网格组件设置蒙太奇的下一个节名称
 * @param InMesh 要操作的骨架网格组件
 * @param FromSectionName 当前节名称
 * @param ToSectionName 要跳转到的下一个节名称
 */
void UGSGameplayAbility::MontageSetNextSectionNameForMesh(USkeletalMeshComponent* InMesh, FName FromSectionName, FName ToSectionName)
{
	check(CurrentActorInfo);

	UGSAbilitySystemComponent* const AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(GetAbilitySystemComponentFromActorInfo_Ensured());
	if (AbilitySystemComponent->IsAnimatingAbilityForAnyMesh(this))
	{
		AbilitySystemComponent->CurrentMontageSetNextSectionNameForMesh(InMesh, FromSectionName, ToSectionName);
	}
}

/**
 * 停止指定网格组件的蒙太奇播放
 * @param InMesh 要操作的骨架网格组件
 * @param OverrideBlendOutTime 覆盖的淡出时间
 */
void UGSGameplayAbility::MontageStopForMesh(USkeletalMeshComponent* InMesh, float OverrideBlendOutTime)
{
	check(CurrentActorInfo);

	UGSAbilitySystemComponent* const AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent.Get());
	if (AbilitySystemComponent != nullptr)
	{
		// 只有当我们是当前正在播放蒙太奇的能力时才停止
		if (AbilitySystemComponent->IsAnimatingAbilityForAnyMesh(this))
		{
			AbilitySystemComponent->CurrentMontageStopForMesh(InMesh, OverrideBlendOutTime);
		}
	}
}

/**
 * 停止所有网格组件的蒙太奇播放
 * @param OverrideBlendOutTime 覆盖的淡出时间
 */
void UGSGameplayAbility::MontageStopForAllMeshes(float OverrideBlendOutTime)
{
	check(CurrentActorInfo);

	UGSAbilitySystemComponent* const AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent.Get());
	if (AbilitySystemComponent != nullptr)
	{
		if (AbilitySystemComponent->IsAnimatingAbilityForAnyMesh(this))
		{
			AbilitySystemComponent->StopAllCurrentMontages(OverrideBlendOutTime);
		}
	}
}