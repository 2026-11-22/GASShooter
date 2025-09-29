// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Characters/GSCharacterBase.h"
#include "Characters/Abilities/GSInteractable.h"
#include "GameplayEffectTypes.h"
#include "GSHeroCharacter.generated.h"

class AGSWeapon;
class UGameplayEffect;

/**
 * 英雄角色的武器状态枚举
 */
UENUM(BlueprintType)
enum class EGSHeroWeaponState : uint8
{
	// 0
	Rifle				UMETA(DisplayName = "步枪"),
	// 1
	RifleAiming			UMETA(DisplayName = "步枪瞄准"),
	// 2
	RocketLauncher		UMETA(DisplayName = "火箭发射器"),
	// 3
	RocketLauncherAiming	UMETA(DisplayName = "火箭发射器瞄准")
};

/**
 * 英雄角色的库存结构体，存储角色拥有的所有物品
 */
USTRUCT()
struct GASSHOOTER_API FGSHeroInventory
{
	GENERATED_USTRUCT_BODY()

	/** 武器数组，存储角色拥有的所有武器 */
	UPROPERTY()
	TArray<AGSWeapon*> Weapons;

	// 消耗品

	// 被动物品如护甲

	// 门钥匙

	// 其他物品
};

/**
 * 玩家或AI控制的英雄角色类，继承自角色基类并实现交互接口
 */
UCLASS()
class GASSHOOTER_API AGSHeroCharacter : public AGSCharacterBase, public IGSInteractable
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数
	 * @param ObjectInitializer 对象初始化器
	 */
	AGSHeroCharacter(const class FObjectInitializer& ObjectInitializer);

	/** 是否从第一人称视角开始游戏 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GASShooter|GSHeroCharacter")
	bool bStartInFirstPersonPerspective;

	/** 当前武器标签 */
	FGameplayTag CurrentWeaponTag;

	/** 设置需要复制的属性 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 用于绑定输入功能 */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** 仅在服务器上调用，在服务器的AcknowledgePossession之前调用 */
	virtual void PossessedBy(AController* NewController) override;

	/** 获取浮动状态栏组件 */
	class UGSFloatingStatusBarWidget* GetFloatingStatusBar();

	/** 服务器处理击倒 - 取消能力、移除效果、激活击倒能力 */
	virtual void KnockDown();

	/** 为所有客户端播放击倒效果 */
	virtual void PlayKnockDownEffects();

	/** 为所有客户端播放复活效果 */
	virtual void PlayReviveEffects();

	/** 完成死亡过程 */
	virtual void FinishDying() override;

	/**
	 * 检查当前是否为第一人称视角
	 * @return 如果是第一人称视角则返回true
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|GSHeroCharacter")
	virtual bool IsInFirstPersonPerspective() const;

	/**
	 * 获取第一人称网格体组件
	 * @return 第一人称网格体组件指针
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "GASShooter|GSHeroCharacter")
	USkeletalMeshComponent* GetFirstPersonMesh() const;

	/**
	 * 获取第三人称网格体组件
	 * @return 第三人称网格体组件指针
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "GASShooter|GSHeroCharacter")
	USkeletalMeshComponent* GetThirdPersonMesh() const;

	/**
	 * 获取当前装备的武器
	 * @return 当前武器指针
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	AGSWeapon* GetCurrentWeapon() const;

	/**
	 * 添加新武器到库存
	 * @param NewWeapon 要添加的新武器
	 * @param bEquipWeapon 是否立即装备该武器
	 * @return 如果武器已存在则返回false，如果是新武器则返回true
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	bool AddWeaponToInventory(AGSWeapon* NewWeapon, bool bEquipWeapon = false);

	/**
	 * 从库存中移除武器
	 * @param WeaponToRemove 要移除的武器
	 * @return 如果武器存在并被移除则返回true，如果武器不存在则返回false
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	bool RemoveWeaponFromInventory(AGSWeapon* WeaponToRemove);

	/** 从库存中移除所有武器 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	void RemoveAllWeaponsFromInventory();

	/**
	 * 装备武器
	 * @param NewWeapon 要装备的新武器
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	void EquipWeapon(AGSWeapon* NewWeapon);

	/**
	 * 服务器端装备武器的RPC方法
	 * @param NewWeapon 要装备的新武器
	 */
	UFUNCTION(Server, Reliable)
	void ServerEquipWeapon(AGSWeapon* NewWeapon);
	void ServerEquipWeapon_Implementation(AGSWeapon* NewWeapon);
	bool ServerEquipWeapon_Validate(AGSWeapon* NewWeapon);

	/** 切换到下一把武器 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	virtual void NextWeapon();

	/** 切换到上一把武器 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	virtual void PreviousWeapon();

	/** 获取武器附加点名称 */
	FName GetWeaponAttachPoint();

	/**
	 * 获取主武器弹夹中的弹药数量
	 * @return 主武器弹夹弹药数
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetPrimaryClipAmmo() const;

	/**
	 * 获取主武器弹夹的最大容量
	 * @return 主武器弹夹最大容量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetMaxPrimaryClipAmmo() const;

	/**
	 * 获取主武器备用弹药数量
	 * @return 主武器备用弹药数
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetPrimaryReserveAmmo() const;

	/**
	 * 获取副武器弹夹中的弹药数量
	 * @return 副武器弹夹弹药数
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetSecondaryClipAmmo() const;

	/**
	 * 获取副武器弹夹的最大容量
	 * @return 副武器弹夹最大容量
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetMaxSecondaryClipAmmo() const;

	/**
	 * 获取副武器备用弹药数量
	 * @return 副武器备用弹药数
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetSecondaryReserveAmmo() const;

	/**
	 * 获取武器数量
	 * @return 库存中的武器总数
	 */
	UFUNCTION(BlueprintCallable, Category = "GASShooter|Inventory")
	int32 GetNumWeapons() const;


	/**
	* 交互接口实现
	*/

	/**
	* 我们可以在以下情况下与其他英雄交互：
	* 被击倒 - 复活他们
	* @param InteractionComponent 交互组件
	* @return 如果可交互则返回true
	*/
	virtual bool IsAvailableForInteraction_Implementation(UPrimitiveComponent* InteractionComponent) const override;

	/**
	* 与这个玩家交互需要多长时间：
	* 被击倒 - 复活他们
	* @param InteractionComponent 交互组件
	* @return 交互所需时间（秒）
	*/
	virtual float GetInteractionDuration_Implementation(UPrimitiveComponent* InteractionComponent) const override;

	/**
	* 交互前处理：
	* 被击倒 - 激活复活GA（播放动画）
	* @param InteractingActor 进行交互的Actor
	* @param InteractionComponent 交互组件
	*/
	virtual void PreInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent) override;

	/**
	* 交互后处理：
	* 被击倒 - 应用复活GE
	* @param InteractingActor 进行交互的Actor
	* @param InteractionComponent 交互组件
	*/
	virtual void PostInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent) override;

	/**
	* 我们是否应该等待同步以及谁应该在调用PreInteract()之前等待同步：
	* 被击倒 - 是，客户端。这将使本地玩家的交互持续时间计时器与被击倒玩家的
	* 复活动画同步。如果我们有一个扶起玩家的动画，我们可以在PreInteract()中为本地玩家播放它。
	* @param bShouldSync [输出]是否应该同步
	* @param Type [输出]同步类型
	* @param InteractionComponent 交互组件
	*/
	virtual void GetPreInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const override;

	/**
	* 取消交互：
	* 被击倒 - 取消复活能力
	* @param InteractionComponent 交互组件
	*/
	virtual void CancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent) override;

	/**
	* 获取此Actor取消交互的委托：
	* 被击倒 - 如果被杀死则取消复活
	* @param InteractionComponent 交互组件
	* @return 取消交互委托指针
	*/
	FSimpleMulticastDelegate* GetTargetCancelInteractionDelegate(UPrimitiveComponent* InteractionComponent) override;

protected:
	/** 第三人称网格体的初始位置 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|GSHeroCharacter")
	FVector StartingThirdPersonMeshLocation;

	/** 第一人称网格体的初始位置 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|GSHeroCharacter")
	FVector StartingFirstPersonMeshLocation;

	/** 复活所需的持续时间 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|Abilities")
	float ReviveDuration;

	/** 基础转身速率 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GASShooter|Camera")
	float BaseTurnRate;

	/** 基础向上看的速率 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GASShooter|Camera")
	float BaseLookUpRate;

	/** 第三人称相机吊杆的初始长度 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|Camera")
	float StartingThirdPersonCameraBoomArmLength;

	/** 第三人称相机吊杆的初始位置 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|Camera")
	FVector StartingThirdPersonCameraBoomLocation;

	/** 当前是否为第一人称视角 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|Camera")
	bool bIsFirstPersonPerspective;

	/** 被击倒时是否处于第一人称视角 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|GSHeroCharacter")
	bool bWasInFirstPersonPerspectiveWhenKnockedDown;

	/** 能力系统组件输入是否已绑定 */
	bool bASCInputBound;

	/**
	* 当我们预测性地更改武器时设置为true，当服务器复制确认时翻转回false
	* 如果服务器拒绝武器更改能力的激活，我们使用此标志请求服务器将客户端与正确的CurrentWeapon重新同步
	*/
	bool bChangedWeaponLocally;

	/** 默认第一人称视场角 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|Camera")
	float Default1PFOV;

	/** 默认第三人称视场角 */
	UPROPERTY(BlueprintReadOnly, Category = "GASShooter|Camera")
	float Default3PFOV;

	/** 武器附加点名称 */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|GSHeroCharacter")
	FName WeaponAttachPoint;

	/** 第三人称相机吊杆组件 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "GASShooter|Camera")
	class USpringArmComponent* ThirdPersonCameraBoom;

	/** 第三人称相机组件 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "GASShooter|Camera")
	class UCameraComponent* ThirdPersonCamera;

	/** 第一人称相机组件 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "GASShooter|Camera")
	class UCameraComponent* FirstPersonCamera;

	/** 第一人称网格体组件 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)
	USkeletalMeshComponent* FirstPersonMesh;

	/** 浮动状态栏UI类 */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GASShooter|UI")
	TSubclassOf<class UGSFloatingStatusBarWidget> UIFloatingStatusBarClass;

	/** 浮动状态栏UI实例 */
	UPROPERTY()
	class UGSFloatingStatusBarWidget* UIFloatingStatusBar;

	/** 浮动状态栏组件 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "GASShooter|UI")
	class UWidgetComponent* UIFloatingStatusBarComponent;

	/** 角色的库存，带复制支持 */
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	FGSHeroInventory Inventory;

	/** 默认库存武器类列表 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|Inventory")
	TArray<TSubclassOf<AGSWeapon>> DefaultInventoryWeaponClasses;

	/** 当前装备的武器，带复制支持 */
	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeapon)
	AGSWeapon* CurrentWeapon;

	/** 弹药属性集 */
	UPROPERTY()
	class UGSAmmoAttributeSet* AmmoAttributeSet;

	/** 击倒效果类 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSHeroCharacter")
	TSubclassOf<UGameplayEffect> KnockDownEffect;

	/** 复活效果类 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSHeroCharacter")
	TSubclassOf<UGameplayEffect> ReviveEffect;

	/** 死亡效果类 */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GASShooter|GSHeroCharacter")
	TSubclassOf<UGameplayEffect> DeathEffect;

	/** 交互取消委托 */
	FSimpleMulticastDelegate InteractionCanceledDelegate;

	/** 缓存的游戏标签 */
	FGameplayTag NoWeaponTag;
	FGameplayTag WeaponChangingDelayReplicationTag;
	FGameplayTag WeaponAmmoTypeNoneTag;
	FGameplayTag WeaponAbilityTag;
	FGameplayTag KnockedDownTag;
	FGameplayTag InteractingTag;

	/** 属性变化委托句柄 */
	FDelegateHandle PrimaryReserveAmmoChangedDelegateHandle;
	FDelegateHandle SecondaryReserveAmmoChangedDelegateHandle;

	/** 标签变化委托句柄 */
	FDelegateHandle WeaponChangingDelayReplicationTagChangedDelegateHandle;

	/** 游戏开始或角色生成时调用 */
	virtual void BeginPlay() override;

	/** 角色结束游戏时调用 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 组件初始化后调用 */
	virtual void PostInitializeComponents() override;

	/** 鼠标向上/向下看 */
	void LookUp(float Value);

	/** 游戏手柄向上/向下看 */
	void LookUpRate(float Value);

	/** 鼠标向左/向右转 */
	void Turn(float Value);

	/** 游戏手柄向左/向右转 */
	void TurnRate(float Value);

	/** 鼠标+游戏手柄向前移动 */
	void MoveForward(float Value);

	/** 鼠标+游戏手柄向右移动 */
	void MoveRight(float Value);

	/** 切换视角（第一人称/第三人称） */
	void TogglePerspective();

	/**
	 * 设置视角
	 * @param Is1PPerspective 是否为第一人称视角
	 */
	void SetPerspective(bool Is1PPerspective);

	/**
	 * 创建并初始化英雄的浮动状态栏
	 * 可以安全地多次调用，因为它会检查确保只执行一次
	 */
	UFUNCTION()
	void InitializeFloatingStatusBar();

	/** 仅客户端调用 */
	virtual void OnRep_PlayerState() override;
	virtual void OnRep_Controller() override;

	/**
	 * 绑定能力系统组件的输入
	 * 从SetupPlayerInputComponent和OnRep_PlayerState调用，因为存在潜在的竞争条件：PlayerController可能会
	 * 在PlayerState复制到客户端之前调用ClientRestart，这会导致SetupPlayerInputComponent中的PlayerState为null。
	 * 相反，PlayerState可能在PlayerController调用ClientRestart之前就已复制，导致OnRep_PlayerState中的Actor的InputComponent为null。
	 */
	void BindASCInput();

	/** 服务器生成默认库存 */
	void SpawnDefaultInventory();

	/** 设置启动时的视角 */
	void SetupStartupPerspective();

	/**
	 * 检查武器是否存在于库存中
	 * @param InWeapon 要检查的武器
	 * @return 如果武器存在则返回true
	 */
	bool DoesWeaponExistInInventory(AGSWeapon* InWeapon);

	/**
	 * 设置当前武器
	 * @param NewWeapon 新武器
	 * @param LastWeapon 上一把武器
	 */
	void SetCurrentWeapon(AGSWeapon* NewWeapon, AGSWeapon* LastWeapon);

	/**
	 * 解除装备指定武器，用于OnRep_CurrentWeapon触发时
	 * @param WeaponToUnEquip 要解除装备的武器
	 */
	void UnEquipWeapon(AGSWeapon* WeaponToUnEquip);

	/** 解除装备当前武器，例如当我们丢弃当前武器时使用 */
	void UnEquipCurrentWeapon();

	/**
	 * 当前武器主弹夹弹药变化的回调
	 * @param OldPrimaryClipAmmo 旧的主弹夹弹药数
	 * @param NewPrimaryClipAmmo 新的主弹夹弹药数
	 */
	UFUNCTION()
	virtual void CurrentWeaponPrimaryClipAmmoChanged(int32 OldPrimaryClipAmmo, int32 NewPrimaryClipAmmo);

	/**
	 * 当前武器副弹夹弹药变化的回调
	 * @param OldSecondaryClipAmmo 旧的副弹夹弹药数
	 * @param NewSecondaryClipAmmo 新的副弹夹弹药数
	 */
	UFUNCTION()
	virtual void CurrentWeaponSecondaryClipAmmoChanged(int32 OldSecondaryClipAmmo, int32 NewSecondaryClipAmmo);

	/** 属性变化回调 */
	virtual void CurrentWeaponPrimaryReserveAmmoChanged(const FOnAttributeChangeData& Data);
	virtual void CurrentWeaponSecondaryReserveAmmoChanged(const FOnAttributeChangeData& Data);

	/** 标签变化回调 */
	virtual void WeaponChangingDelayReplicationTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	/**
	 * 当前武器复制后的回调
	 * @param LastWeapon 上一把武器
	 */
	UFUNCTION()
	void OnRep_CurrentWeapon(AGSWeapon* LastWeapon);

	/** 库存复制后的回调 */
	UFUNCTION()
	void OnRep_Inventory();

	/**
	 * 能力激活失败的回调
	 * @param FailedAbility 失败的能力
	 * @param FailTags 失败标签
	 */
	void OnAbilityActivationFailed(const UGameplayAbility* FailedAbility, const FGameplayTagContainer& FailTags);
	
	/**
	 * 服务器同步当前武器的RPC方法
	 * CurrentWeapon仅自动复制给模拟客户端
	 * 自主客户端可以使用此方法从服务器请求正确的CurrentWeapon，当它知道可能由于客户端预测性更改而与其不同步时
	 */
	UFUNCTION(Server, Reliable)
	void ServerSyncCurrentWeapon();
	void ServerSyncCurrentWeapon_Implementation();
	bool ServerSyncCurrentWeapon_Validate();
	
	/**
	 * 客户端同步当前武器的RPC方法
	 * CurrentWeapon仅自动复制给模拟客户端
	 * 当我们准备好时，使用此函数手动同步自主客户端的CurrentWeapon
	 * 这允许我们预测武器变化（连续快速更改武器，以便服务器不会复制并覆盖我们的CurrentWeapon）
	 * @param InWeapon 要同步的武器
	 */
	UFUNCTION(Client, Reliable)
	void ClientSyncCurrentWeapon(AGSWeapon* InWeapon);
	void ClientSyncCurrentWeapon_Implementation(AGSWeapon* InWeapon);
	bool ClientSyncCurrentWeapon_Validate(AGSWeapon* InWeapon);
};
