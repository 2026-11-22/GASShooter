// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GSAbilitySystemComponent.generated.h"

class USkeletalMeshComponent;

/**
 * 用于存储本地播放的动画蒙太奇数据的结构体
 * 在服务器上包含所有蒙太奇，在客户端上仅包含预测性蒙太奇
 * 此数据结构从不直接复制
 */
USTRUCT()
struct GASSHOOTER_API FGameplayAbilityLocalAnimMontageForMesh
{
	GENERATED_BODY();

public:
    // 关联的骨骼网格组件
    UPROPERTY()
    USkeletalMeshComponent* Mesh;

    // 蒙太奇播放的本地信息
    UPROPERTY()
    FGameplayAbilityLocalAnimMontage LocalMontageInfo;

    // 默认构造函数
    FGameplayAbilityLocalAnimMontageForMesh() : Mesh(nullptr), LocalMontageInfo()
    {
    }

    // 使用骨骼网格组件初始化的构造函数
    FGameplayAbilityLocalAnimMontageForMesh(USkeletalMeshComponent* InMesh)
        : Mesh(InMesh), LocalMontageInfo()
    {
    }

    // 使用骨骼网格组件和蒙太奇信息初始化的构造函数
    FGameplayAbilityLocalAnimMontageForMesh(USkeletalMeshComponent* InMesh, FGameplayAbilityLocalAnimMontage& InLocalMontageInfo)
        : Mesh(InMesh), LocalMontageInfo(InLocalMontageInfo)
    {
    }
};

/**
 * 用于复制到模拟客户端的蒙太奇数据的结构体
 * 存储需要在网络上同步的动画蒙太奇信息
 */
USTRUCT()
struct GASSHOOTER_API FGameplayAbilityRepAnimMontageForMesh
{
	GENERATED_BODY();

public:
    // 关联的骨骼网格组件
    UPROPERTY()
    USkeletalMeshComponent* Mesh;

    // 需要复制的蒙太奇信息
    UPROPERTY()
    FGameplayAbilityRepAnimMontage RepMontageInfo;

    // 默认构造函数
    FGameplayAbilityRepAnimMontageForMesh() : Mesh(nullptr), RepMontageInfo()
    {
    }

    // 使用骨骼网格组件初始化的构造函数
    FGameplayAbilityRepAnimMontageForMesh(USkeletalMeshComponent* InMesh)
        : Mesh(InMesh), RepMontageInfo()
    {
    }
};

/**
 * 自定义能力系统组件，扩展了UE4的AbilitySystemComponent
 * 提供了对多骨骼网格组件的支持、RPC批处理、预测系统增强等功能
 */
UCLASS()
class GASSHOOTER_API UGSAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()
    
public:
    // 构造函数
    UGSAbilitySystemComponent();
    
    // 标记角色能力是否已赋予
    bool bCharacterAbilitiesGiven = false;
    // 标记初始效果是否已应用
    bool bStartupEffectsApplied = false;

    // 重写以指定需要复制的属性
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // 重写以控制组件是否应该被 tick
    virtual bool GetShouldTick() const override;

    // 组件的 tick 函数，用于处理能力系统相关的更新
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // 初始化能力系统与Actor的关联
    virtual void InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor) override;

    // 当能力结束时被调用
    virtual void NotifyAbilityEnded(FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, bool bWasCancelled) override;

    // AbilitySystemGlobals中函数的特定版本，返回正确的类型
	static UGSAbilitySystemComponent* GetAbilitySystemComponentFromActor(const AActor* Actor, bool LookForComponent = false);

    // 当绑定到能力的输入被按下时调用
	virtual void AbilityLocalInputPressed(int32 InputID) override;

    // 向蓝图公开GetTagCount函数
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Abilities", Meta = (DisplayName = "GetTagCount", ScriptName = "GetTagCount"))
	int32 K2_GetTagCount(FGameplayTag TagToCheck) const;

    // 通过能力类查找能力句柄
    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Abilities")
    FGameplayAbilitySpecHandle FindAbilitySpecHandleForClass(TSubclassOf<UGameplayAbility> AbilityClass, UObject* OptionalSourceObject=nullptr);

    // 开启ASC中的RPC批处理，默认关闭
	virtual bool ShouldDoServerAbilityRPCBatch() const override { return true; }

    // 向蓝图公开AddLooseGameplayTag函数，注意此标签不会被复制
	UFUNCTION(BlueprintCallable, Category = "Abilities", Meta = (DisplayName = "AddLooseGameplayTag"))
	void K2_AddLooseGameplayTag(const FGameplayTag& GameplayTag, int32 Count = 1);

    // 向蓝图公开AddLooseGameplayTags函数，注意这些标签不会被复制
	UFUNCTION(BlueprintCallable, Category = "Abilities", Meta = (DisplayName = "AddLooseGameplayTags"))
	void K2_AddLooseGameplayTags(const FGameplayTagContainer& GameplayTags, int32 Count = 1);

    // 向蓝图公开RemoveLooseGameplayTag函数，注意此标签不会被复制
	UFUNCTION(BlueprintCallable, Category = "Abilities", Meta = (DisplayName = "RemoveLooseGameplayTag"))
	void K2_RemoveLooseGameplayTag(const FGameplayTag& GameplayTag, int32 Count = 1);

    // 向蓝图公开RemoveLooseGameplayTags函数，注意这些标签不会被复制
	UFUNCTION(BlueprintCallable, Category = "Abilities", Meta = (DisplayName = "RemoveLooseGameplayTags"))
	void K2_RemoveLooseGameplayTags(const FGameplayTagContainer& GameplayTags, int32 Count = 1);

    // 尝试激活给定的能力句柄并将所有RPC批处理为一个调用
    // 这只会批处理一帧内发生的所有RPC
    // 最好的情况是我们将ActivateAbility、SendTargetData和EndAbility批处理为一个RPC，而不是三个
    // 最坏的情况是我们将ActivateAbility和SendTargetData批处理为一个RPC，然后在单独的RPC中调用EndAbility
    // 如果由于潜在能力任务等原因无法在同一帧中批处理SendTargetData或EndAbility，那么批处理就没有帮助，我们应该正常激活
    // 单发射击（半自动射击）将ActivateAbility、SendTargetData和EndAbility组合成一个RPC而不是三个
    // 全自动射击将第一发子弹的ActivateAbility和SendTargetData组合成一个RPC而不是两个，后续每发子弹都是一个SendTargetData的RPC
    // 最后当我们完成射击时发送一个EndAbility的RPC
	UFUNCTION(BlueprintCallable, Category = "Abilities")
	virtual bool BatchRPCTryActivateAbility(FGameplayAbilitySpecHandle InAbilityHandle, bool EndAbilityImmediately);

    // 本地执行游戏提示效果
    UFUNCTION(BlueprintCallable, Category = "GameplayCue", Meta = (AutoCreateRefTerm = "GameplayCueParameters", GameplayTagFilter = "GameplayCue"))
    void ExecuteGameplayCueLocal(const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters);

    // 本地添加游戏提示效果
    UFUNCTION(BlueprintCallable, Category = "GameplayCue", Meta = (AutoCreateRefTerm = "GameplayCueParameters", GameplayTagFilter = "GameplayCue"))
    void AddGameplayCueLocal(const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters);

    // 本地移除游戏提示效果
    UFUNCTION(BlueprintCallable, Category = "GameplayCue", Meta = (AutoCreateRefTerm = "GameplayCueParameters", GameplayTagFilter = "GameplayCue"))
    void RemoveGameplayCueLocal(const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters);

    // 获取当前预测键的状态
    UFUNCTION(BlueprintCallable, Category = "Ability")
    virtual FString GetCurrentPredictionKeyStatus();

    /**
    * 如果此ASC有有效的预测键，尝试预测性地应用此游戏效果
    * 用于Interacter的ASC上的Pre/PostInteract()
    * 如果键无效，将不进行预测而直接应用游戏效果
    */
    UFUNCTION(BlueprintCallable, Category = "GameplayEffects", Meta = (DisplayName = "ApplyGameplayEffectToSelfWithPrediction"))
    FActiveGameplayEffectHandle BP_ApplyGameplayEffectToSelfWithPrediction(TSubclassOf<UGameplayEffect> GameplayEffectClass, float Level, FGameplayEffectContextHandle EffectContext);

    /**
    * 如果此ASC有有效的预测键，尝试预测性地将此游戏效果应用于目标
    * 用于Interacter的ASC上的Pre/PostInteract()
    * 如果键无效，将不进行预测而直接应用游戏效果到目标
    */
    UFUNCTION(BlueprintCallable, Category = "GameplayEffects", Meta = (DisplayName = "ApplyGameplayEffectToTargetWithPrediction"))
    FActiveGameplayEffectHandle BP_ApplyGameplayEffectToTargetWithPrediction(TSubclassOf<UGameplayEffect> GameplayEffectClass, UAbilitySystemComponent* Target, float Level, FGameplayEffectContextHandle Context);


    // ----------------------------------------------------------------------------------------------------------------
    // 对AvatarActor上多个USkeletalMeshComponent的动画蒙太奇支持
    // 但同一时间只能有一个能力在进行动画播放？
    // ----------------------------------------------------------------------------------------------------------------    

    // 播放蒙太奇并根据传入的能力/激活信息处理复制和预测
	virtual float PlayMontageForMesh(UGameplayAbility* AnimatingAbility, class USkeletalMeshComponent* InMesh, FGameplayAbilityActivationInfo ActivationInfo, UAnimMontage* Montage, float InPlayRate, FName StartSectionName = NAME_None, bool bReplicateMontage = true);

    // 播放蒙太奇但不更新复制/预测结构
    // 当复制告诉模拟代理播放蒙太奇时使用
    virtual float PlayMontageSimulatedForMesh(USkeletalMeshComponent* InMesh, UAnimMontage* Montage, float InPlayRate, FName StartSectionName = NAME_None);

    // 停止当前正在播放的任何蒙太奇
    // 期望调用者只有在是当前动画能力的情况下才停止它（或有充分理由不检查）
    virtual void CurrentMontageStopForMesh(USkeletalMeshComponent* InMesh, float OverrideBlendOutTime = -1.0f);

    // 停止所有当前正在播放的蒙太奇
	virtual void StopAllCurrentMontages(float OverrideBlendOutTime = -1.0f);

    // 如果当前蒙太奇是给定的蒙太奇参数，则停止它
	virtual void StopMontageIfCurrentForMesh(USkeletalMeshComponent* InMesh, const UAnimMontage& Montage, float OverrideBlendOutTime = -1.0f);

    // 清除传入的动画能力（如果它仍在当前动画中）
	virtual void ClearAnimatingAbilityForAllMeshes(UGameplayAbility* Ability);

    // 跳转到当前蒙太奇的给定部分
    // 期望调用者只有在是当前动画能力的情况下才执行它（或有充分理由不检查）
    virtual void CurrentMontageJumpToSectionForMesh(USkeletalMeshComponent* InMesh, FName SectionName);

    // 设置当前蒙太奇的下一部分名称
    // 期望调用者只有在是当前动画能力的情况下才执行它（或有充分理由不检查）
    virtual void CurrentMontageSetNextSectionNameForMesh(USkeletalMeshComponent* InMesh, FName FromSectionName, FName ToSectionName);

    // 设置当前蒙太奇的播放速率
	virtual void CurrentMontageSetPlayRateForMesh(USkeletalMeshComponent* InMesh, float InPlayRate);

    // 如果传入的能力是当前动画能力，则返回true
	bool IsAnimatingAbilityForAnyMesh(UGameplayAbility* Ability) const;

    // 返回当前的动画能力
	UGameplayAbility* GetAnimatingAbilityFromAnyMesh();

    // 返回当前正在播放的所有蒙太奇
	TArray<UAnimMontage*> GetCurrentMontages() const;

    // 返回为指定网格播放的蒙太奇
	UAnimMontage* GetCurrentMontageForMesh(USkeletalMeshComponent* InMesh);

    // 获取当前播放的动画蒙太奇的SectionID
	int32 GetCurrentMontageSectionIDForMesh(USkeletalMeshComponent* InMesh);

    // 获取当前播放的动画蒙太奇的SectionName
	FName GetCurrentMontageSectionNameForMesh(USkeletalMeshComponent* InMesh);

    // 获取当前部分的时间长度
	float GetCurrentMontageSectionLengthForMesh(USkeletalMeshComponent* InMesh);

    // 返回当前部分剩余的时间量
	float GetCurrentMontageSectionTimeLeftForMesh(USkeletalMeshComponent* InMesh);

protected:
    // ----------------------------------------------------------------------------------------------------------------
    // 对AvatarActor上多个USkeletalMeshComponent的动画蒙太奇支持
    // 但同一时间只能有一个能力在进行动画播放？
    // ----------------------------------------------------------------------------------------------------------------    

    // 如果在我们还没有关联的动画实例时发生蒙太奇复制，则设置此标志
	UPROPERTY()
	bool bPendingMontageRepForMesh;

    // 用于本地发起的蒙太奇的数据结构（服务器是所有，客户端是预测性的，模拟代理是复制的）
    // AvatarActor上每个骨骼网格最多有一个元素
	UPROPERTY()
	TArray<FGameplayAbilityLocalAnimMontageForMesh> LocalAnimMontageInfoForMeshes;

    // 用于向模拟客户端复制蒙太奇信息的数据结构
    // AvatarActor上每个骨骼网格最多有一个元素
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedAnimMontageForMesh)
	TArray<FGameplayAbilityRepAnimMontageForMesh> RepAnimMontageInfoForMeshes;

    // 查找指定网格的现有FGameplayAbilityLocalAnimMontageForMesh，如果不存在则创建一个
	FGameplayAbilityLocalAnimMontageForMesh& GetLocalAnimMontageInfoForMesh(USkeletalMeshComponent* InMesh);
    // 查找指定网格的现有FGameplayAbilityRepAnimMontageForMesh，如果不存在则创建一个
	FGameplayAbilityRepAnimMontageForMesh& GetGameplayAbilityRepAnimMontageForMesh(USkeletalMeshComponent* InMesh);

    // 当播放蒙太奇的预测键被拒绝时调用
	void OnPredictiveMontageRejectedForMesh(USkeletalMeshComponent* InMesh, UAnimMontage* PredictiveMontage);

    // 将LocalAnimMontageInfo复制到RepAnimMontageInfo
	void AnimMontage_UpdateReplicatedDataForMesh(USkeletalMeshComponent* InMesh);
	void AnimMontage_UpdateReplicatedDataForMesh(FGameplayAbilityRepAnimMontageForMesh& OutRepAnimMontageInfo);

    // 为复制的动画数据复制播放标志
	void AnimMontage_UpdateForcedPlayFlagsForMesh(FGameplayAbilityRepAnimMontageForMesh& OutRepAnimMontageInfo);	

    // 当RepAnimMontageInfoForMeshes被复制时调用
    UFUNCTION()
    virtual void OnRep_ReplicatedAnimMontageForMesh();

    // 如果我们准备好处理复制的蒙太奇信息，则返回true
	virtual bool IsReadyForReplicatedMontageForMesh();

    // 从CurrentMontageSetNextSectionName调用的RPC函数，复制到其他客户端
	UFUNCTION(Reliable, Server, WithValidation)
	void ServerCurrentMontageSetNextSectionNameForMesh(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, float ClientPosition, FName SectionName, FName NextSectionName);
	void ServerCurrentMontageSetNextSectionNameForMesh_Implementation(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, float ClientPosition, FName SectionName, FName NextSectionName);
	bool ServerCurrentMontageSetNextSectionNameForMesh_Validate(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, float ClientPosition, FName SectionName, FName NextSectionName);

    // 从CurrentMontageJumpToSection调用的RPC函数，复制到其他客户端
	UFUNCTION(Reliable, Server, WithValidation)
	void ServerCurrentMontageJumpToSectionNameForMesh(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, FName SectionName);
	void ServerCurrentMontageJumpToSectionNameForMesh_Implementation(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, FName SectionName);
	bool ServerCurrentMontageJumpToSectionNameForMesh_Validate(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, FName SectionName);

    // 从CurrentMontageSetPlayRate调用的RPC函数，复制到其他客户端
	UFUNCTION(Reliable, Server, WithValidation)
	void ServerCurrentMontageSetPlayRateForMesh(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, float InPlayRate);
	void ServerCurrentMontageSetPlayRateForMesh_Implementation(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, float InPlayRate);
	bool ServerCurrentMontageSetPlayRateForMesh_Validate(USkeletalMeshComponent* InMesh, UAnimMontage* ClientAnimMontage, float InPlayRate);
};
