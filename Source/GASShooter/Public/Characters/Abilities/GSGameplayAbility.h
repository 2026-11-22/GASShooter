// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Characters/Abilities/GSAbilityTypes.h"
#include "GASShooter/GASShooter.h"
#include "GSGameplayAbility.generated.h"

class USkeletalMeshComponent;

/**
 * 用于关联骨骼网格组件和动画蒙太奇的数据结构
 * 支持在同一个能力中对多个骨骼网格组件播放不同的动画蒙太奇
 */
USTRUCT()
struct GASSHOOTER_API FAbilityMeshMontage
{
	GENERATED_BODY()

public:
	/** 骨骼网格组件引用 */
	UPROPERTY()
	class USkeletalMeshComponent* Mesh;

	/** 动画蒙太奇引用 */
	UPROPERTY()
	class UAnimMontage* Montage;

	/** 默认构造函数，初始化为空指针 */
	FAbilityMeshMontage() : Mesh(nullptr), Montage(nullptr)
	{
	}

	/** 
	 * 带参数的构造函数，直接初始化骨骼网格组件和动画蒙太奇
	 * 
	 * @param InMesh 要关联的骨骼网格组件
	 * @param InMontage 要关联的动画蒙太奇
	 */
	FAbilityMeshMontage(class USkeletalMeshComponent* InMesh, class UAnimMontage* InMontage) 
		: Mesh(InMesh), Montage(InMontage)
	{
	}
};

/**
 * 自定义游戏能力基类，继承自UGameplayAbility
 * 提供了GASShooter项目中所有游戏能力的通用功能和扩展
 */
UCLASS()
class GASSHOOTER_API UGSGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	/** 构造函数，初始化能力的默认设置 */
	UGSGameplayAbility();

	/** 设置后，当输入按下时能力会自动激活 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability")
	EGSAbilityInputID AbilityInputID = EGSAbilityInputID::None;

	/** 用于将能力与槽位关联，而无需绑定到自动激活的输入
	 * 被动能力不会绑定到输入，因此需要一种方法将能力与槽位关联 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability")
	EGSAbilityInputID AbilityID = EGSAbilityInputID::None;

	/** 标记能力在授予时是否立即激活
	 * 用于被动能力或强制施加给他人的能力 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Ability")
	bool bActivateAbilityOnGranted;

	/** 如果为true，当绑定的输入被按下时能力将激活
	 * 如果希望绑定能力到输入但不希望在按下时激活，请禁用 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Ability")
	bool bActivateOnInput;

	/** 如果为true，只有当授予此能力的武器是当前装备的武器时才能激活此能力 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Ability")
	bool bSourceObjectMustEqualCurrentWeaponToActivate;

	/** 如果为true，只有在不通过GA_Interact与某物交互时才能激活此能力 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Ability")
	bool bCannotActivateWhileInteracting;

	/** 游戏标签到游戏效果容器的映射 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GameplayEffects")
	TMap<FGameplayTag, FGSGameplayEffectContainer> EffectContainerMap;

	/**
	 * 如果能力被标记为'ActivateAbilityOnGranted'，则在此处立即激活
	 * Epic注释：项目可能希望在此处初始化被动能力或执行其他类似"BeginPlay"的逻辑
	 * 
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @param Spec 能力规格信息
	 */
	virtual void OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	/**
	 * 从Actor数组创建游戏能力目标数据句柄
	 * 
	 * @param TargetActors 目标Actor数组
	 * @return 创建的目标数据句柄
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	FGameplayAbilityTargetDataHandle MakeGameplayAbilityTargetDataHandleFromActorArray(const TArray<AActor*> TargetActors);

	/**
	 * 从命中结果数组创建游戏能力目标数据句柄
	 * 
	 * @param HitResults 命中结果数组
	 * @return 创建的目标数据句柄
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	FGameplayAbilityTargetDataHandle MakeGameplayAbilityTargetDataHandleFromHitResults(const TArray<FHitResult> HitResults);

	/**
	 * 使用传入的容器创建游戏效果容器规格，供以后应用
	 * 
	 * @param Container 游戏效果容器
	 * @param EventData 事件数据
	 * @param OverrideGameplayLevel 覆盖的游戏等级，-1表示使用默认等级
	 * @return 创建的游戏效果容器规格
	 */
	UFUNCTION(BlueprintCallable, Category = Ability, meta = (AutoCreateRefTerm = "EventData"))
	virtual FGSGameplayEffectContainerSpec MakeEffectContainerSpecFromContainer(const FGSGameplayEffectContainer& Container, const FGameplayEventData& EventData, int32 OverrideGameplayLevel = -1);

	/**
	 * 从EffectContainerMap中搜索并创建游戏效果容器规格，供以后应用
	 * 
	 * @param ContainerTag 用于在映射中查找容器的游戏标签
	 * @param EventData 事件数据
	 * @param OverrideGameplayLevel 覆盖的游戏等级，-1表示使用默认等级
	 * @return 创建的游戏效果容器规格
	 */
	UFUNCTION(BlueprintCallable, Category = Ability, meta = (AutoCreateRefTerm = "EventData"))
	virtual FGSGameplayEffectContainerSpec MakeEffectContainerSpec(FGameplayTag ContainerTag, const FGameplayEventData& EventData, int32 OverrideGameplayLevel = -1);

	/**
	 * 应用先前创建的游戏效果容器规格
	 * 
	 * @param ContainerSpec 游戏效果容器规格
	 * @return 应用的游戏效果句柄数组
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual TArray<FActiveGameplayEffectHandle> ApplyEffectContainerSpec(const FGSGameplayEffectContainerSpec& ContainerSpec);

	/**
	 * 将GetSourceObject暴露给蓝图
	 * 检索与此能力关联的SourceObject
	 * 可在非实例化能力上调用
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @return 关联的源对象
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Ability", meta = (DisplayName = "Get Source Object"))
	UObject* K2_GetSourceObject(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo) const;

	/**
	 * 尝试激活给定的能力句柄并将所有RPC批处理为一个
	 * 这将只批处理一帧内发生的所有RPC
	 * 最佳情况下，我们将ActivateAbility、SendTargetData和EndAbility批处理为一个RPC，而不是三个
	 * 
	 * @param InAbilityHandle 要激活的能力句柄
	 * @param EndAbilityImmediately 是否立即结束能力
	 * @return 是否成功批处理并激活能力
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual bool BatchRPCTryActivateAbility(FGameplayAbilitySpecHandle InAbilityHandle, bool EndAbilityImmediately);

	/**
	 * 与调用K2_EndAbility相同
	 * 用于批处理系统从外部结束能力
	 */
	virtual void ExternalEndAbility();
	
	/**
	 * 返回当前预测键及其是否对更多预测有效
	 * 用于调试能力预测窗口
	 * 
	 * @return 包含预测键状态的字符串
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual FString GetCurrentPredictionKeyStatus();

	/**
	 * 返回当前预测键是否对更多预测有效
	 * 
	 * @return 预测键是否有效
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Ability")
	virtual bool IsPredictionKeyValidForMorePrediction() const;

	/**
	 * 检查能力是否可以激活
	 * 重写以添加自定义激活条件，如武器装备检查和交互状态检查
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @param SourceTags 源标签容器，可选
	 * @param TargetTags 目标标签容器，可选
	 * @param OptionalRelevantTags 输出参数，返回与此检查相关的标签
	 * @return 能力是否可以激活
	 */
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	/**
	 * 检查能力是否有足够的资源消耗
	 * 重写以集成GSCheckCost自定义检查
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @param OptionalRelevantTags 输出参数，返回与此检查相关的标签
	 * @return 是否有足够的资源
	 */
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	/**
	 * 允许C++和蓝图能力覆盖如何检查消耗
	 * 用于不使用游戏效果的情况，如武器弹药
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @return 是否有足够的资源
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ability")
	bool GSCheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo) const;
	virtual bool GSCheckCost_Implementation(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo) const;

	/**
	 * 应用能力消耗
	 * 重写以集成GSApplyCost自定义应用
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @param ActivationInfo 能力激活信息
	 */
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

	/**
	 * 允许C++和蓝图能力覆盖如何应用消耗
	 * 用于不使用游戏效果的情况，如武器弹药
	 * 
	 * @param Handle 能力规格句柄
	 * @param ActorInfo 能力拥有者的Actor信息
	 * @param ActivationInfo 能力激活信息
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ability")
	void GSApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const;
	virtual void GSApplyCost_Implementation(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const {};

	/**
	 * 设置HUD准星
	 * 
	 * @param ReticleClass 要设置的准星类
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual void SetHUDReticle(TSubclassOf<class UGSHUDReticle> ReticleClass);

	/**
	 * 重置HUD准星到默认状态
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual void ResetHUDReticle();

	/**
	 * 从客户端向服务器发送TargetData并创建新的预测窗口
	 * 
	 * @param TargetData 要发送的目标数据
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual void SendTargetDataToServer(const FGameplayAbilityTargetDataHandle& TargetData);

	/**
	 * 玩家的输入当前是否按下？仅在能力绑定到输入时有效
	 * 
	 * @return 输入是否按下
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	virtual bool IsInputPressed() const;

	
	// ----------------------------------------------------------------------------------------------------------------
	//	对AvatarActor上多个USkeletalMeshComponent的动画支持
	// ----------------------------------------------------------------------------------------------------------------

	/**
	 * 返回此能力当前正在播放的蒙太奇（如果有）
	 * 
	 * @param InMesh 要查询的骨骼网格组件
	 * @return 当前播放的动画蒙太奇，如果没有则为nullptr
	 */
	UFUNCTION(BlueprintCallable, Category = Animation)
	UAnimMontage* GetCurrentMontageForMesh(USkeletalMeshComponent* InMesh);

	/**
	 * 从蒙太奇任务设置/获取当前蒙太奇
	 * 设置以允许将蒙太奇事件连接到能力事件
	 * 
	 * @param InMesh 骨骼网格组件
	 * @param InCurrentMontage 要设置的当前蒙太奇
	 */
	virtual void SetCurrentMontageForMesh(USkeletalMeshComponent* InMesh, class UAnimMontage* InCurrentMontage);

protected:
	/** 交互标签，用于标记角色正在交互的状态 */
	FGameplayTag InteractingTag;
	/** 交互移除标签，用于移除交互状态 */
	FGameplayTag InteractingRemovalTag;


	// ----------------------------------------------------------------------------------------------------------------
	//	对AvatarActor上多个USkeletalMeshComponent的动画支持
	// ----------------------------------------------------------------------------------------------------------------

	/** 此能力正在播放的活动蒙太奇 */
	UPROPERTY()
	TArray<FAbilityMeshMontage> CurrentAbilityMeshMontages;

	/**
	 * 查找与指定骨骼网格组件关联的能力蒙太奇
	 * 
	 * @param InMesh 要查找的骨骼网格组件
	 * @param InAbilityMontage 输出参数，找到的能力蒙太奇
	 * @return 是否找到蒙太奇
	 */
	bool FindAbillityMeshMontage(USkeletalMeshComponent* InMesh, FAbilityMeshMontage& InAbilityMontage);

	/**
	 * 立即跳转到活动蒙太奇的指定部分
	 * 
	 * @param InMesh 骨骼网格组件
	 * @param SectionName 要跳转到的部分名称
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Animation")
	void MontageJumpToSectionForMesh(USkeletalMeshComponent* InMesh, FName SectionName);

	/**
	 * 设置活动蒙太奇的下一个部分名称
	 * 
	 * @param InMesh 骨骼网格组件
	 * @param FromSectionName 从哪个部分开始
	 * @param ToSectionName 要跳转到的目标部分
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Animation")
	void MontageSetNextSectionNameForMesh(USkeletalMeshComponent* InMesh, FName FromSectionName, FName ToSectionName);

	/**
	 * 停止当前动画蒙太奇
	 * 
	 * @param InMesh 骨骼网格组件
	 * @param OverrideBlendOutTime 如果>=0，将覆盖AnimMontage实例上的BlendOutTime参数
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Animation", Meta = (AdvancedDisplay = "OverrideBlendOutTime"))
	void MontageStopForMesh(USkeletalMeshComponent* InMesh, float OverrideBlendOutTime = -1.0f);

	/**
	 * 停止所有当前正在动画的蒙太奇
	 * 
	 * @param OverrideBlendOutTime 如果>=0，将覆盖AnimMontage实例上的BlendOutTime参数
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Animation", Meta = (AdvancedDisplay = "OverrideBlendOutTime"))
	void MontageStopForAllMeshes(float OverrideBlendOutTime = -1.0f);
};