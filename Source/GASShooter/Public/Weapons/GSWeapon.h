// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpec.h"
#include "GameplayTagContainer.h"
#include "GASShooter/GASShooter.h"
#include "GSWeapon.generated.h"

/**
 * 弹药数量变更委托 - 当武器的弹药数量发生变化时触发
 * @param OldValue 变更前的弹药数量
 * @param NewValue 变更后的弹药数量
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponAmmoChangedDelegate, int32, OldValue, int32, NewValue);

// 前置声明
class AGSGATA_LineTrace;
class AGSGATA_SphereTrace;
class AGSHeroCharacter;
class UAnimMontage;
class UGSAbilitySystemComponent;
class UGSGameplayAbility;
class UPaperSprite;
class USkeletalMeshComponent;

/**
 * 武器基类 - 实现游戏中所有武器的基础功能
 * 继承自AActor并实现IAbilitySystemInterface接口，支持GAS（Gameplay Ability System）
 * 可在蓝图中创建和使用（Blueprintable, BlueprintType）
 */
UCLASS(Blueprintable, BlueprintType)
class GASSHOOTER_API AGSWeapon : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public: 	
	// 设置该Actor属性的默认值
	AGSWeapon();

	/** 
	 * 是否以碰撞启用状态生成武器（拾取模式）
	 * - 当直接生成到玩家物品栏时设为false
	 * - 当生成到世界中可拾取时设为true
	 */
	UPROPERTY(BlueprintReadWrite)
	bool bSpawnWithCollision;

	/** 
	 * 武器标签 - 主要用于第一人称动画蓝图决定播放哪些动画
	 * 例如区分步枪和火箭发射器的不同动画
	 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FGameplayTag WeaponTag;

	/** 
	 * 限制拾取标签容器 - 控制哪些角色可以拾取此武器
	 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FGameplayTagContainer RestrictedPickupTags;
	
	/** 
	 * UI HUD主图标 - 装备时显示的主武器图标
	 * 使用Sprite是为了兼容ShooterGame的纹理图集
	 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|UI")
	UPaperSprite* PrimaryIcon;

	/** UI HUD副图标 - 装备时显示的副武器图标 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|UI")
	UPaperSprite* SecondaryIcon;

	/** UI HUD主弹夹图标 - 装备时显示的主弹夹图标 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|UI")
	UPaperSprite* PrimaryClipIcon;

	/** UI HUD副弹夹图标 - 装备时显示的副弹夹图标 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|UI")
	UPaperSprite* SecondaryClipIcon;

	/** 
	 * 射击模式标签 - 控制武器当前的射击模式
	 * 可在实例中查看和修改
	 */
	UPROPERTY(BlueprintReadWrite, VisibleInstanceOnly, Category = "GASShooter|GSWeapon")
	FGameplayTag FireMode;

	/** 主弹药类型标签 - 定义武器使用的主弹药类型 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FGameplayTag PrimaryAmmoType;

	/** 副弹药类型标签 - 定义武器使用的副弹药类型 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FGameplayTag SecondaryAmmoType;

	/** 
	 * 状态文本 - 显示武器当前状态信息
	 * 例如步枪的射击模式
	 */
	UPROPERTY(BlueprintReadWrite, VisibleInstanceOnly, Category = "GASShooter|GSWeapon")
	FText StatusText;

	/** 主弹夹弹药数量变更时触发的委托 */
	UPROPERTY(BlueprintAssignable, Category = "GASShooter|GSWeapon")
	FWeaponAmmoChangedDelegate OnPrimaryClipAmmoChanged;

	/** 主弹夹最大弹药数量变更时触发的委托 */
	UPROPERTY(BlueprintAssignable, Category = "GASShooter|GSWeapon")
	FWeaponAmmoChangedDelegate OnMaxPrimaryClipAmmoChanged;

	/** 副弹夹弹药数量变更时触发的委托 */
	UPROPERTY(BlueprintAssignable, Category = "GASShooter|GSWeapon")
	FWeaponAmmoChangedDelegate OnSecondaryClipAmmoChanged;

	/** 副弹夹最大弹药数量变更时触发的委托 */
	UPROPERTY(BlueprintAssignable, Category = "GASShooter|GSWeapon")
	FWeaponAmmoChangedDelegate OnMaxSecondaryClipAmmoChanged;

	// 实现IAbilitySystemInterface接口
	virtual class UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** 获取第一人称武器网格组件 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "GASShooter|GSWeapon")
	virtual USkeletalMeshComponent* GetWeaponMesh1P() const;

	/** 获取第三人称武器网格组件 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "GASShooter|GSWeapon")
	virtual USkeletalMeshComponent* GetWeaponMesh3P() const;

	// 网络复制相关
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;

	/** 设置拥有该武器的角色 */
	void SetOwningCharacter(AGSHeroCharacter* InOwningCharacter);

	// 当其他Actor开始重叠时调用（用于武器拾取）
	virtual void NotifyActorBeginOverlap(class AActor* Other) override;

	/** 当玩家装备此武器时调用 */
	virtual void Equip();

	/** 当玩家卸下此武器时调用 */
	virtual void UnEquip();

	/** 添加武器能力 */
	virtual void AddAbilities();

	/** 移除武器能力 */
	virtual void RemoveAbilities();

	/** 获取指定能力的等级 */
	virtual int32 GetAbilityLevel(EGSAbilityInputID AbilityID);

	/** 重置武器状态（如射击模式等）到默认值 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual void ResetWeapon();

	/** 
	 * 当武器被丢弃时调用
	 * @param NewLocation 武器被丢弃后的新位置
	 */
	UFUNCTION(NetMulticast, Reliable)
	void OnDropped(FVector NewLocation);
	virtual void OnDropped_Implementation(FVector NewLocation);
	virtual bool OnDropped_Validate(FVector NewLocation);

	/** 获取当前主弹夹中的弹药数量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual int32 GetPrimaryClipAmmo() const;

	/** 获取主弹夹的最大弹药容量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual int32 GetMaxPrimaryClipAmmo() const;

	/** 获取当前副弹夹中的弹药数量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual int32 GetSecondaryClipAmmo() const;

	/** 获取副弹夹的最大弹药容量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual int32 GetMaxSecondaryClipAmmo() const;

	/** 设置主弹夹中的弹药数量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual void SetPrimaryClipAmmo(int32 NewPrimaryClipAmmo);

	/** 设置主弹夹的最大弹药容量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual void SetMaxPrimaryClipAmmo(int32 NewMaxPrimaryClipAmmo);

	/** 设置副弹夹中的弹药数量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual void SetSecondaryClipAmmo(int32 NewSecondaryClipAmmo);

	/** 设置副弹夹的最大弹药容量 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual void SetMaxSecondaryClipAmmo(int32 NewMaxSecondaryClipAmmo);

	/** 获取主武器HUD准星类 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	TSubclassOf<class UGSHUDReticle> GetPrimaryHUDReticleClass() const;

	/** 检查武器是否有无限弹药 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	virtual bool HasInfiniteAmmo() const;

	/** 获取第一人称装备动画蒙太奇 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Animation")
	UAnimMontage* GetEquip1PMontage() const;

	/** 获取第三人称装备动画蒙太奇 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Animation")
	UAnimMontage* GetEquip3PMontage() const;
	
	/** 获取武器拾取音效 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Audio")
	class USoundCue* GetPickupSound() const;

	/** 获取武器默认状态文本 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSWeapon")
	FText GetDefaultStatusText() const;

	/** 
	 * 获取线性追踪目标Actor
	 * 如果不存在则自动生成
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Targeting")
	AGSGATA_LineTrace* GetLineTraceTargetActor();

	/** 
	 * 获取球形追踪目标Actor
	 * 如果不存在则自动生成
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Targeting")
	AGSGATA_SphereTrace* GetSphereTraceTargetActor();

protected:
	/** 能力系统组件引用 - 用于处理武器相关的能力 */
	UPROPERTY()
	UGSAbilitySystemComponent* AbilitySystemComponent;

	/** 
	 * 主弹夹当前弹药数 - 武器初始时弹夹中的弹药量
	 * 网络复制并在复制时触发OnRep_PrimaryClipAmmo函数
	 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_PrimaryClipAmmo, Category = "GASShooter|GSWeapon|Ammo")
	int32 PrimaryClipAmmo;

	/** 
	 * 主弹夹最大弹药数
	 * 网络复制并在复制时触发OnRep_MaxPrimaryClipAmmo函数
	 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_MaxPrimaryClipAmmo, Category = "GASShooter|GSWeapon|Ammo")
	int32 MaxPrimaryClipAmmo;

	/** 
	 * 副弹夹当前弹药数 - 武器初始时副弹夹中的弹药量
	 * 用于如步枪榴弹等特殊弹药
	 * 网络复制并在复制时触发OnRep_SecondaryClipAmmo函数
	 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_SecondaryClipAmmo, Category = "GASShooter|GSWeapon|Ammo")
	int32 SecondaryClipAmmo;

	/** 
	 * 副弹夹最大弹药数
	 * 网络复制并在复制时触发OnRep_MaxSecondaryClipAmmo函数
	 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_MaxSecondaryClipAmmo, Category = "GASShooter|GSWeapon|Ammo")
	int32 MaxSecondaryClipAmmo;

	/** 是否拥有无限弹药 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|GSWeapon|Ammo")
	bool bInfiniteAmmo;

	/** 主武器HUD准星类 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|UI")
	TSubclassOf<class UGSHUDReticle> PrimaryHUDReticleClass;

	/** 线性追踪目标Actor引用 */
	UPROPERTY()
	AGSGATA_LineTrace* LineTraceTargetActor;

	/** 球形追踪目标Actor引用 */
	UPROPERTY()
	AGSGATA_SphereTrace* SphereTraceTargetActor;

	/** 碰撞胶囊体组件 - 用于武器在拾取模式下的碰撞检测 */
	UPROPERTY(VisibleAnywhere)
	class UCapsuleComponent* CollisionComp;

	/** 第一人称武器网格组件 */
	UPROPERTY(VisibleAnywhere, Category = "GASShooter|GSWeapon")
	USkeletalMeshComponent* WeaponMesh1P;

	/** 第三人称武器网格组件 */
	UPROPERTY(VisibleAnywhere, Category = "GASShooter|GSWeapon")
	USkeletalMeshComponent* WeaponMesh3P;

	/** 武器在拾取模式下的第三人称网格相对位置 */
	UPROPERTY(EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FVector WeaponMesh3PickupRelativeLocation;

	/** 武器在装备状态下的第一人称网格相对位置 */
	UPROPERTY(EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FVector WeaponMesh1PEquippedRelativeLocation;

	/** 武器在装备状态下的第三人称网格相对位置 */
	UPROPERTY(EditDefaultsOnly, Category = "GASShooter|GSWeapon")
	FVector WeaponMesh3PEquippedRelativeLocation;

	/** 
	 * 拥有此武器的角色引用
	 * 网络复制
	 */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "GASShooter|GSWeapon")
	AGSHeroCharacter* OwningCharacter;

	/** 武器拥有的能力列表 */
	UPROPERTY(EditAnywhere, Category = "GASShooter|GSWeapon")
	TArray<TSubclassOf<UGSGameplayAbility>> Abilities;

	/** 已添加的能力句柄列表 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|GSWeapon")
	TArray<FGameplayAbilitySpecHandle> AbilitySpecHandles;

	/** 默认射击模式标签 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GASShooter|GSWeapon")
	FGameplayTag DefaultFireMode;

	/** 默认状态文本 - 如步枪的默认射击模式 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|GSWeapon")
	FText DefaultStatusText;

	/** 第一人称装备动画蒙太奇 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Animation")
	UAnimMontage* Equip1PMontage;

	/** 第三人称装备动画蒙太奇 */
	UPROPERTY(BlueprintReadonly, EditAnywhere, Category = "GASShooter|Animation")
	UAnimMontage* Equip3PMontage;

	/** 武器被拾取时播放的音效 */
	UPROPERTY(EditDefaultsOnly, Category = "GASShooter|Audio")
	class USoundCue* PickupSound;

	// 缓存标签 - 优化性能
	FGameplayTag WeaponPrimaryInstantAbilityTag;
	FGameplayTag WeaponSecondaryInstantAbilityTag;
	FGameplayTag WeaponAlternateInstantAbilityTag;
	FGameplayTag WeaponIsFiringTag;

	// 生命周期函数
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** 当玩家触摸拾取武器时调用 */
	virtual void PickUpOnTouch(AGSHeroCharacter* InCharacter);

	/** 主弹夹弹药数量网络复制回调 */
	UFUNCTION()
	virtual void OnRep_PrimaryClipAmmo(int32 OldPrimaryClipAmmo);

	/** 主弹夹最大弹药数量网络复制回调 */
	UFUNCTION()
	virtual void OnRep_MaxPrimaryClipAmmo(int32 OldMaxPrimaryClipAmmo);

	/** 副弹夹弹药数量网络复制回调 */
	UFUNCTION()
	virtual void OnRep_SecondaryClipAmmo(int32 OldSecondaryClipAmmo);

	/** 副弹夹最大弹药数量网络复制回调 */
	UFUNCTION()
	virtual void OnRep_MaxSecondaryClipAmmo(int32 OldMaxSecondaryClipAmmo);
};