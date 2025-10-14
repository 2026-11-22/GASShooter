// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "GSPickup.generated.h"

class AGSCharacterBase;

/**
 * 游戏中可拾取物品的基类
 * 提供物品拾取、重生、网络同步及能力/效果授予的基础功能
 */
UCLASS()
class GASSHOOTER_API AGSPickup : public AActor
{
	GENERATED_BODY()
    
public:    
    /**
     * 构造函数
     * 初始化拾取物的基本属性和组件
     */
    AGSPickup();

    /**
     * 设置需要在网络上同步的属性
     * @param OutLifetimeProps 输出参数，用于添加需要同步的属性
     */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /**
     * 当其他Actor进入拾取物碰撞范围时调用
     * 用于实现触摸拾取功能
     * @param Other 进入碰撞范围的其他Actor
     */
    // Pickup on touch
    virtual void NotifyActorBeginOverlap(class AActor* Other) override;

    /**
     * 检查角色是否可以拾取此物品
     * @param TestCharacter 测试是否可以拾取的角色
     * @return 是否可以被拾取
     */
    // Check if pawn can use this pickup
    virtual bool CanBePickedUp(AGSCharacterBase* TestCharacter) const;

    /**
     * 蓝图可重写的版本，检查角色是否可以拾取此物品
     * @param TestCharacter 测试是否可以拾取的角色
     * @return 是否可以被拾取
     */
    UFUNCTION(BlueprintNativeEvent, Meta = (DisplayName = "CanBePickedUp"))
    bool K2_CanBePickedUp(AGSCharacterBase* TestCharacter) const;
    virtual bool K2_CanBePickedUp_Implementation(AGSCharacterBase* TestCharacter) const;

protected:
    /**
     * 碰撞组件，用于检测玩家接触
     */
    UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "GSPickup")
    class UCapsuleComponent* CollisionComp;

    /**
     * 物品是否处于激活状态（可被拾取）
     * 通过OnRep_IsActive进行网络同步
     */
    UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_IsActive, Category = "GSPickup")
    bool bIsActive;

    /**
     * 物品是否可以在被拾取后重生
     */
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GSPickup")
    bool bCanRespawn;

    /**
     * 物品重生所需的时间（秒）
     */
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GSPickup")
    float RespawnTime;

    /**
     * 限制拾取的标签容器
     * 用于控制特定类型的角色才能拾取该物品
     */
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GSPickup")
    FGameplayTagContainer RestrictedPickupTags;

    /**
     * 玩家拾取时播放的声音
     */
    // Sound played when player picks it up
    UPROPERTY(EditDefaultsOnly, Category = "GSPickup")
    class USoundCue* PickupSound;

    /**
     * 拾取后授予的游戏能力类列表
     */
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GSPickup")
    TArray<TSubclassOf<class UGSGameplayAbility>> AbilityClasses;

    /**
     * 拾取后应用的游戏效果类列表
     */
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GSPickup")
    TArray<TSubclassOf<class UGameplayEffect>> EffectClasses;

    /**
     * 拾取此物品的角色引用
     * 网络同步
     */
    // The character who has picked up this pickup
    UPROPERTY(BlueprintReadOnly, Replicated)
    AGSCharacterBase* PickedUpBy;

    /**
     * 用于控制物品重生的定时器句柄
     */
    FTimerHandle TimerHandle_RespawnPickup;

    /**
     * 处理角色触摸拾取的内部方法
     * @param Pawn 执行拾取的角色
     */
    void PickupOnTouch(AGSCharacterBase* Pawn);

    /**
     * 将拾取物授予角色
     * 处理能力和效果的授予逻辑
     * @param Pawn 接收拾取物的角色
     */
    virtual void GivePickupTo(AGSCharacterBase* Pawn);

    /**
     * 物品被拾取后执行的逻辑
     * 显示效果并处理物品状态
     */
    // Show effects when pickup disappears
    virtual void OnPickedUp();

    /**
     * 蓝图可实现的物品被拾取事件
     * 用于在蓝图中添加自定义视觉/听觉效果
     */
    // Blueprint implementable effects
    UFUNCTION(BlueprintImplementableEvent, Meta = (DisplayName = "OnPickedUp"))
    void K2_OnPickedUp();

    /**
     * 物品重生的逻辑
     * 重置物品状态并使其可再次被拾取
     */
    virtual void RespawnPickup();

    /**
     * 物品重生后执行的逻辑
     * 显示重生效果
     */
    // Show effects when pickup appears
    virtual void OnRespawned();

    /**
     * 蓝图可实现的物品重生事件
     * 用于在蓝图中添加自定义重生效果
     */
    // Blueprint implementable effects
    UFUNCTION(BlueprintImplementableEvent, Meta = (DisplayName = "OnRespawned"))
    void K2_OnRespawned();

    /**
     * 当物品激活状态在网络上更新时调用
     * 处理客户端视觉表现
     */
    UFUNCTION()
    virtual void OnRep_IsActive();
};