// Copyright 2024 Dan Kestranek.


#include "Characters/Heroes/GSHeroCharacter.h"
#include "Animation/AnimInstance.h"
#include "AI/GSHeroAIController.h"
#include "Camera/CameraComponent.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Abilities/AttributeSets/GSAmmoAttributeSet.h"
#include "Characters/Abilities/AttributeSets/GSAttributeSetBase.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GASShooter/GASShooterGameModeBase.h"
#include "GSBlueprintFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Player/GSPlayerController.h"
#include "Player/GSPlayerState.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"
#include "UI/GSFloatingStatusBarWidget.h"
#include "Weapons/GSWeapon.h"

/**
 * 构造函数：初始化英雄角色的各种属性、组件和标签
 */
AGSHeroCharacter::AGSHeroCharacter(const class FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// 初始化旋转和视角相关属性
	BaseTurnRate = 45.0f;					// 基础转身速率
	BaseLookUpRate = 45.0f;				// 基础抬头速率
	bStartInFirstPersonPerspective = true;	// 默认从第一人称视角开始
	bIsFirstPersonPerspective = false;		// 当前视角状态（初始为第三人称）
	bWasInFirstPersonPerspectiveWhenKnockedDown = false;	// 记录被击倒前的视角
	bASCInputBound = false;				// 能力系统输入绑定状态
	bChangedWeaponLocally = false;		// 本地武器切换标志
	Default1PFOV = 90.0f;				// 默认第一人称视角FOV
	Default3PFOV = 80.0f;				// 默认第三人称视角FOV
	
	// 初始化游戏标签
	NoWeaponTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Equipped.None"));							// 无武器标签
	WeaponChangingDelayReplicationTag = FGameplayTag::RequestGameplayTag(FName("Ability.Weapon.IsChangingDelayReplication"));	// 武器切换延迟复制标签
	WeaponAmmoTypeNoneTag = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.None"));						// 无弹药类型标签
	WeaponAbilityTag = FGameplayTag::RequestGameplayTag(FName("Ability.Weapon"));							// 武器能力标签
	CurrentWeaponTag = NoWeaponTag;			// 当前武器标签（初始为无武器）
	Inventory = FGSHeroInventory();			// 初始化英雄物品栏
	ReviveDuration = 4.0f;					// 复活持续时间（秒）
	
	// 创建第三人称相机臂组件
	ThirdPersonCameraBoom = CreateDefaultSubobject<USpringArmComponent>(FName("CameraBoom"));
	ThirdPersonCameraBoom->SetupAttachment(RootComponent);
	ThirdPersonCameraBoom->bUsePawnControlRotation = true;	// 相机臂跟随控制旋转
	ThirdPersonCameraBoom->SetRelativeLocation(FVector(0, 50, 68.492264));

	// 创建第三人称相机组件
	ThirdPersonCamera = CreateDefaultSubobject<UCameraComponent>(FName("FollowCamera"));
	ThirdPersonCamera->SetupAttachment(ThirdPersonCameraBoom);
	ThirdPersonCamera->FieldOfView = Default3PFOV;

	// 创建第一人称相机组件
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(FName("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(RootComponent);
	FirstPersonCamera->bUsePawnControlRotation = true;

	// 创建第一人称网格组件
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(FName("FirstPersonMesh"));
	FirstPersonMesh->SetupAttachment(FirstPersonCamera);
	FirstPersonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	FirstPersonMesh->bReceivesDecals = false;
	FirstPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	FirstPersonMesh->CastShadow = false;
	FirstPersonMesh->SetVisibility(false, true);	// 初始隐藏

	// 配置第三人称网格组件
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(FName("NoCollision"));
	GetMesh()->SetCollisionResponseToChannel(COLLISION_INTERACTABLE, ECollisionResponse::ECR_Overlap);
	GetMesh()->bCastHiddenShadow = true;
	GetMesh()->bReceivesDecals = false;

	// 创建浮动状态栏组件
	UIFloatingStatusBarComponent = CreateDefaultSubobject<UWidgetComponent>(FName("UIFloatingStatusBarComponent"));
	UIFloatingStatusBarComponent->SetupAttachment(RootComponent);
	UIFloatingStatusBarComponent->SetRelativeLocation(FVector(0, 0, 120));
	UIFloatingStatusBarComponent->SetWidgetSpace(EWidgetSpace::Screen);
	UIFloatingStatusBarComponent->SetDrawSize(FVector2D(500, 500));

	// 加载浮动状态栏UI类
	UIFloatingStatusBarClass = StaticLoadClass(UObject::StaticClass(), nullptr, TEXT("/Game/GASShooter/UI/UI_FloatingStatusBar_Hero.UI_FloatingStatusBar_Hero_C"));
	if (!UIFloatingStatusBarClass)
	{
		UE_LOG(LogTemp, Error, TEXT("%s() Failed to find UIFloatingStatusBarClass. If it was moved, please update the reference location in C++."), *FString(__FUNCTION__));
	}

	// 设置AI控制相关
	AutoPossessAI = EAutoPossessAI::PlacedInWorld;
	AIControllerClass = AGSHeroAIController::StaticClass();

	// 缓存状态标签
	KnockedDownTag = FGameplayTag::RequestGameplayTag("State.KnockedDown");
	InteractingTag = FGameplayTag::RequestGameplayTag("State.Interacting");
}

/**
 * 设置网络复制属性
 */
void AGSHeroCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGSHeroCharacter, Inventory);
	// 仅向模拟客户端复制CurrentWeapon，手动同步所有者的CurrentWeapon以允许武器切换预测
	DOREPLIFETIME_CONDITION(AGSHeroCharacter, CurrentWeapon, COND_SimulatedOnly);
}

/**
 * 绑定输入功能
 */
void AGSHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 绑定移动输入轴
	PlayerInputComponent->BindAxis("MoveForward", this, &AGSHeroCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AGSHeroCharacter::MoveRight);

	// 绑定视角控制输入轴
	PlayerInputComponent->BindAxis("LookUp", this, &AGSHeroCharacter::LookUp);
	PlayerInputComponent->BindAxis("LookUpRate", this, &AGSHeroCharacter::LookUpRate);
	PlayerInputComponent->BindAxis("Turn", this, &AGSHeroCharacter::Turn);
	PlayerInputComponent->BindAxis("TurnRate", this, &AGSHeroCharacter::TurnRate);

	// 绑定视角切换操作
	PlayerInputComponent->BindAction("TogglePerspective", IE_Pressed, this, &AGSHeroCharacter::TogglePerspective);

	// 将玩家输入绑定到能力系统组件
	BindASCInput();
}

/**
 * 控制器获取角色控制权时调用（仅服务器）
 */
void AGSHeroCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (PS)
	{
		// 在服务器上设置ASC（客户端在OnRep_PlayerState中执行）
		AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(PS->GetAbilitySystemComponent());

		// 初始化能力系统组件的Actor信息
		PS->GetAbilitySystemComponent()->InitAbilityActorInfo(PS, this);

		// 注册武器切换延迟复制标签事件
		WeaponChangingDelayReplicationTagChangedDelegateHandle = AbilitySystemComponent->RegisterGameplayTagEvent(WeaponChangingDelayReplicationTag)
			.AddUObject(this, &AGSHeroCharacter::WeaponChangingDelayReplicationTagChanged);

		// 设置属性集引用
		AttributeSetBase = PS->GetAttributeSetBase();
		AmmoAttributeSet = PS->GetAmmoAttributeSet();

		// 初始化属性（假设控制权获取 = 生成/重生）
		InitializeAttributes();

		// 添加初始效果和角色能力
		AddStartupEffects();
		AddCharacterAbilities();

		// 创建HUD（如果有玩家控制器）
		AGSPlayerController* PC = Cast<AGSPlayerController>(GetController());
		if (PC)
		{
			PC->CreateHUD();
		}

		// 如果角色处于死亡状态，设置属性为最大值（仅重生需要）
		if (AbilitySystemComponent->GetTagCount(DeadTag) > 0)
		{
			SetHealth(GetMaxHealth());
			SetMana(GetMaxMana());
			SetStamina(GetMaxStamina());
			SetShield(GetMaxShield());
		}

		// 移除死亡标签
		AbilitySystemComponent->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(DeadTag));

		// 初始化浮动状态栏
		InitializeFloatingStatusBar();

		// 如果玩家是监听服务器的主机，在玩家控制前已从BeginPlay创建浮动状态栏，这里需要隐藏它
		if (IsLocallyControlled() && IsPlayerControlled() && UIFloatingStatusBarComponent && UIFloatingStatusBar)
		{
			UIFloatingStatusBarComponent->SetVisibility(false, true);
		}
	}

	// 设置初始视角
	SetupStartupPerspective();
}

/**
 * 获取浮动状态栏组件
 */
UGSFloatingStatusBarWidget* AGSHeroCharacter::GetFloatingStatusBar()
{
	return UIFloatingStatusBar;
}

/**
 * 角色被击倒的处理（仅服务器）
 */
void AGSHeroCharacter::KnockDown()
{
	if (!HasAuthority())
	{
		return;
	}

	if (IsValid(AbilitySystemComponent))
	{
		// 取消所有能力
		AbilitySystemComponent->CancelAllAbilities();

		// 移除死亡时应移除的效果
		FGameplayTagContainer EffectTagsToRemove;
		EffectTagsToRemove.AddTag(EffectRemoveOnDeathTag);
		int32 NumEffectsRemoved = AbilitySystemComponent->RemoveActiveEffectsWithTags(EffectTagsToRemove);

		// 应用击倒效果
		AbilitySystemComponent->ApplyGameplayEffectToSelf(Cast<UGameplayEffect>(KnockDownEffect->GetDefaultObject()), 1.0f, AbilitySystemComponent->MakeEffectContext());
	}

	// 设置生命值为最大值，护盾为0
	SetHealth(GetMaxHealth());
	SetShield(0.0f);
}

/**
 * 播放击倒效果（客户端执行）
 */
void AGSHeroCharacter::PlayKnockDownEffects()
{
	// 存储被击倒前的视角，用于复活时恢复
	bWasInFirstPersonPerspectiveWhenKnockedDown = IsInFirstPersonPerspective();

	// 切换到第三人称视角
	SetPerspective(false);

	// 播放死亡动画蒙太奇
	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}

	// 执行击倒游戏提示
	if (AbilitySystemComponent)
	{
		FGameplayCueParameters GCParameters;
		GCParameters.Location = GetActorLocation();
		AbilitySystemComponent->ExecuteGameplayCueLocal(FGameplayTag::RequestGameplayTag("GameplayCue.Hero.KnockedDown"), GCParameters);
	}
}

/**
 * 播放复活效果（客户端执行）
 */
void AGSHeroCharacter::PlayReviveEffects()
{
	// 恢复被击倒前的视角
	SetPerspective(bWasInFirstPersonPerspectiveWhenKnockedDown);

	// 执行复活游戏提示
	if (AbilitySystemComponent)
	{
		FGameplayCueParameters GCParameters;
		GCParameters.Location = GetActorLocation();
		AbilitySystemComponent->ExecuteGameplayCueLocal(FGameplayTag::RequestGameplayTag("GameplayCue.Hero.Revived"), GCParameters);
	}
}

/**
 * 完成死亡过程（仅服务器）
 */
void AGSHeroCharacter::FinishDying()
{
	// AGSHeroCharacter不遵循AGSCharacterBase的Die->Anim->FinishDying模式，因为AGSHeroCharacter可以被击倒
	// 然后被复活、流血致死或被敌人终结。

	if (!HasAuthority())
	{
		return;
	}

	// 移除所有武器
	RemoveAllWeaponsFromInventory();

	// 注销武器切换延迟复制标签事件
	AbilitySystemComponent->RegisterGameplayTagEvent(WeaponChangingDelayReplicationTag).Remove(WeaponChangingDelayReplicationTagChangedDelegateHandle);

	// 通知游戏模式角色死亡
	AGASShooterGameModeBase* GM = Cast<AGASShooterGameModeBase>(GetWorld()->GetAuthGameMode());
	if (GM)
	{
		GM->HeroDied(GetController());
	}

	// 移除角色能力
	RemoveCharacterAbilities();

	if (IsValid(AbilitySystemComponent))
	{
		// 取消所有能力
		AbilitySystemComponent->CancelAllAbilities();

		// 移除死亡时应移除的效果
		FGameplayTagContainer EffectTagsToRemove;
		EffectTagsToRemove.AddTag(EffectRemoveOnDeathTag);
		int32 NumEffectsRemoved = AbilitySystemComponent->RemoveActiveEffectsWithTags(EffectTagsToRemove);

		// 应用死亡效果
		AbilitySystemComponent->ApplyGameplayEffectToSelf(Cast<UGameplayEffect>(DeathEffect->GetDefaultObject()), 1.0f, AbilitySystemComponent->MakeEffectContext());
	}

	// 广播角色死亡事件
	OnCharacterDied.Broadcast(this);

	// 调用父类完成死亡过程
	Super::FinishDying();
}

/**
 * 检查当前是否为第一人称视角
 */
bool AGSHeroCharacter::IsInFirstPersonPerspective() const
{
	return bIsFirstPersonPerspective;
}

/**
 * 获取第一人称网格组件
 */
USkeletalMeshComponent* AGSHeroCharacter::GetFirstPersonMesh() const
{
	return FirstPersonMesh;
}

/**
 * 获取第三人称网格组件
 */
USkeletalMeshComponent* AGSHeroCharacter::GetThirdPersonMesh() const
{
	return GetMesh();
}

/**
 * 获取当前装备的武器
 */
AGSWeapon* AGSHeroCharacter::GetCurrentWeapon() const
{
	return CurrentWeapon;
}

/**
 * 将武器添加到物品栏
 * @param NewWeapon 要添加的武器
 * @param bEquipWeapon 是否立即装备该武器
 * @return 是否成功添加到物品栏（如果武器已存在则返回false）
 */
bool AGSHeroCharacter::AddWeaponToInventory(AGSWeapon* NewWeapon, bool bEquipWeapon)
{
	// 检查武器是否已在物品栏中
	if (DoesWeaponExistInInventory(NewWeapon))
	{
		// 播放拾取音效
		USoundCue* PickupSound = NewWeapon->GetPickupSound();
		if (PickupSound && IsLocallyControlled())
		{
			UGameplayStatics::SpawnSoundAttached(PickupSound, GetRootComponent());
		}

		// 非服务器角色直接返回
		if (GetLocalRole() < ROLE_Authority)
		{
			return false;
		}

		// 创建动态即时游戏效果来给予主弹药和副弹药
		UGameplayEffect* GEAmmo = NewObject<UGameplayEffect>(GetTransientPackage(), FName(TEXT("Ammo")));
		GEAmmo->DurationPolicy = EGameplayEffectDurationType::Instant;

		// 添加主弹药效果
		if (NewWeapon->PrimaryAmmoType != WeaponAmmoTypeNoneTag)
		{
			int32 Idx = GEAmmo->Modifiers.Num();
			GEAmmo->Modifiers.SetNum(Idx + 1);

			FGameplayModifierInfo& InfoPrimaryAmmo = GEAmmo->Modifiers[Idx];
			InfoPrimaryAmmo.ModifierMagnitude = FScalableFloat(NewWeapon->GetPrimaryClipAmmo());
			InfoPrimaryAmmo.ModifierOp = EGameplayModOp::Additive;
			InfoPrimaryAmmo.Attribute = UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(NewWeapon->PrimaryAmmoType);
		}

		// 添加副弹药效果
		if (NewWeapon->SecondaryAmmoType != WeaponAmmoTypeNoneTag)
		{
			int32 Idx = GEAmmo->Modifiers.Num();
			GEAmmo->Modifiers.SetNum(Idx + 1);

			FGameplayModifierInfo& InfoSecondaryAmmo = GEAmmo->Modifiers[Idx];
			InfoSecondaryAmmo.ModifierMagnitude = FScalableFloat(NewWeapon->GetSecondaryClipAmmo());
			InfoSecondaryAmmo.ModifierOp = EGameplayModOp::Additive;
			InfoSecondaryAmmo.Attribute = UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(NewWeapon->SecondaryAmmoType);
		}

		// 应用弹药效果
		if (GEAmmo->Modifiers.Num() > 0)
		{
			AbilitySystemComponent->ApplyGameplayEffectToSelf(GEAmmo, 1.0f, AbilitySystemComponent->MakeEffectContext());
		}

		// 销毁重复武器
		NewWeapon->Destroy();

		return false;
	}

	// 非服务器角色直接返回
	if (GetLocalRole() < ROLE_Authority)
	{
		return false;
	}

	// 添加武器到物品栏并设置所有者
	Inventory.Weapons.Add(NewWeapon);
	NewWeapon->SetOwningCharacter(this);
	NewWeapon->AddAbilities();

	// 如果需要，立即装备该武器
	if (bEquipWeapon)
	{
		EquipWeapon(NewWeapon);
		ClientSyncCurrentWeapon(CurrentWeapon);
	}

	return true;
}

/**
 * 从物品栏中移除武器
 * @param WeaponToRemove 要移除的武器
 * @return 是否成功移除
 */
bool AGSHeroCharacter::RemoveWeaponFromInventory(AGSWeapon* WeaponToRemove)
{
	if (DoesWeaponExistInInventory(WeaponToRemove))
	{
		// 如果要移除的是当前装备的武器，先取消装备
		if (WeaponToRemove == CurrentWeapon)
		{
			UnEquipCurrentWeapon();
		}

		// 从物品栏移除并重置武器状态
		Inventory.Weapons.Remove(WeaponToRemove);
		WeaponToRemove->RemoveAbilities();
		WeaponToRemove->SetOwningCharacter(nullptr);
		WeaponToRemove->ResetWeapon();

		return true;
	}

	return false;
}

/**
 * 从物品栏中移除所有武器并将其设置为可拾取状态
 */
void AGSHeroCharacter::RemoveAllWeaponsFromInventory()
{
	if (GetLocalRole() < ROLE_Authority)
	{
		return;
	}

	// 先取消装备当前武器
	UnEquipCurrentWeapon();

	float radius = 50.0f;
	float NumWeapons = Inventory.Weapons.Num();

	// 从物品栏中移除所有武器并将其放置为可拾取状态（圆形分布）
	for (int32 i = Inventory.Weapons.Num() - 1; i >= 0; i--)
	{
		AGSWeapon* Weapon = Inventory.Weapons[i];
		RemoveWeaponFromInventory(Weapon);

		// 计算武器放置位置（圆形分布）
		float OffsetX = radius * FMath::Cos((i / NumWeapons) * 2.0f * PI);
		float OffsetY = radius * FMath::Sin((i / NumWeapons) * 2.0f * PI);
		Weapon->OnDropped(GetActorLocation() + FVector(OffsetX, OffsetY, 0.0f));
	}
}

/**
 * 装备武器
 * @param NewWeapon 要装备的武器
 */
void AGSHeroCharacter::EquipWeapon(AGSWeapon* NewWeapon)
{
	if (GetLocalRole() < ROLE_Authority)
	{
		// 客户端向服务器请求装备武器，并在本地预测
		ServerEquipWeapon(NewWeapon);
		SetCurrentWeapon(NewWeapon, CurrentWeapon);
		bChangedWeaponLocally = true;
	}
	else
	{
		// 服务器直接设置当前武器
		SetCurrentWeapon(NewWeapon, CurrentWeapon);
	}
}

/**
 * 服务器端装备武器实现
 */
void AGSHeroCharacter::ServerEquipWeapon_Implementation(AGSWeapon* NewWeapon)
{
	EquipWeapon(NewWeapon);
}

/**
 * 装备武器验证
 */
bool AGSHeroCharacter::ServerEquipWeapon_Validate(AGSWeapon* NewWeapon)
{
	return true;
}

/**
 * 切换到下一个武器
 */
void AGSHeroCharacter::NextWeapon()
{
	if (Inventory.Weapons.Num() < 2)
	{
		return;
	}

	// 找到当前武器的索引
	int32 CurrentWeaponIndex = Inventory.Weapons.Find(CurrentWeapon);
	UnEquipCurrentWeapon();

	// 如果当前没有装备武器，装备第一个武器；否则装备下一个武器
	if (CurrentWeaponIndex == INDEX_NONE)
	{
		EquipWeapon(Inventory.Weapons[0]);
	}
	else
	{
		EquipWeapon(Inventory.Weapons[(CurrentWeaponIndex + 1) % Inventory.Weapons.Num()]);
	}
}

/**
 * 切换到上一个武器
 */
void AGSHeroCharacter::PreviousWeapon()
{
	if (Inventory.Weapons.Num() < 2)
	{
		return;
	}

	// 找到当前武器的索引
	int32 CurrentWeaponIndex = Inventory.Weapons.Find(CurrentWeapon);

	UnEquipCurrentWeapon();

	// 如果当前没有装备武器，装备第一个武器；否则装备上一个武器
	if (CurrentWeaponIndex == INDEX_NONE)
	{
		EquipWeapon(Inventory.Weapons[0]);
	}
	else
	{
		// 计算上一个武器的索引（处理循环情况）
		int32 IndexOfPrevWeapon = FMath::Abs(CurrentWeaponIndex - 1 + Inventory.Weapons.Num()) % Inventory.Weapons.Num();
		EquipWeapon(Inventory.Weapons[IndexOfPrevWeapon]);
	}
}

/**
 * 获取武器挂载点名称
 */
FName AGSHeroCharacter::GetWeaponAttachPoint()
{
	return WeaponAttachPoint;
}

/**
 * 获取当前武器主弹药夹中的弹药数量
 */
int32 AGSHeroCharacter::GetPrimaryClipAmmo() const
{
	if (CurrentWeapon)
	{
		return CurrentWeapon->GetPrimaryClipAmmo();
	}

	return 0;
}

/**
 * 获取当前武器主弹药夹的最大容量
 */
int32 AGSHeroCharacter::GetMaxPrimaryClipAmmo() const
{
	if (CurrentWeapon)
	{
		return CurrentWeapon->GetMaxPrimaryClipAmmo();
	}

	return 0;
}

/**
 * 获取当前武器主弹药的储备数量
 */
int32 AGSHeroCharacter::GetPrimaryReserveAmmo() const
{
	if (CurrentWeapon && AmmoAttributeSet)
	{
		// 从属性集中获取对应类型的弹药储备
		FGameplayAttribute Attribute = AmmoAttributeSet->GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType);
		if (Attribute.IsValid())
		{
			return AbilitySystemComponent->GetNumericAttribute(Attribute);
		}
	}

	return 0;
}

/**
 * 获取当前武器副弹药夹中的弹药数量
 */
int32 AGSHeroCharacter::GetSecondaryClipAmmo() const
{
	if (CurrentWeapon)
	{
		return CurrentWeapon->GetSecondaryClipAmmo();
	}

	return 0;
}

/**
 * 获取当前武器副弹药夹的最大容量
 */
int32 AGSHeroCharacter::GetMaxSecondaryClipAmmo() const
{
	if (CurrentWeapon)
	{
		return CurrentWeapon->GetMaxSecondaryClipAmmo();
	}

	return 0;
}

/**
 * 获取当前武器副弹药的储备数量
 */
int32 AGSHeroCharacter::GetSecondaryReserveAmmo() const
{
	if (CurrentWeapon)
	{
		// 从属性集中获取对应类型的弹药储备
		FGameplayAttribute Attribute = AmmoAttributeSet->GetReserveAmmoAttributeFromTag(CurrentWeapon->SecondaryAmmoType);
		if (Attribute.IsValid())
		{
			return AbilitySystemComponent->GetNumericAttribute(Attribute);
		}
	}

	return 0;
}

/**
 * 获取物品栏中武器的数量
 */
int32 AGSHeroCharacter::GetNumWeapons() const
{
	return Inventory.Weapons.Num();
}

/**
 * 检查角色是否可交互（实现IGSInteractable接口）
 * @param InteractionComponent 交互组件
 * @return 如果角色被击倒且未在被复活中，则返回true
 */
bool AGSHeroCharacter::IsAvailableForInteraction_Implementation(UPrimitiveComponent* InteractionComponent) const
{
	// 如果角色被击倒且未在被复活中，则可被复活
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag)
		&& !AbilitySystemComponent->HasMatchingGameplayTag(InteractingTag))
	{
		return true;
	}
	
	return IGSInteractable::IsAvailableForInteraction_Implementation(InteractionComponent);
}

/**
 * 获取交互所需的持续时间（实现IGSInteractable接口）
 * @param InteractionComponent 交互组件
 * @return 复活所需的时间
 */
float AGSHeroCharacter::GetInteractionDuration_Implementation(UPrimitiveComponent* InteractionComponent) const
{
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag))
	{
		return ReviveDuration;
	}

	return IGSInteractable::GetInteractionDuration_Implementation(InteractionComponent);
}

/**
 * 交互开始前的处理（实现IGSInteractable接口）
 * @param InteractingActor 交互的发起者
 * @param InteractionComponent 交互组件
 */
void AGSHeroCharacter::PreInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent)
{
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag) && HasAuthority())
	{
		// 尝试激活复活能力
		AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(FGameplayTag::RequestGameplayTag("Ability.Revive")));
	}
}

/**
 * 交互完成后的处理（实现IGSInteractable接口）
 * @param InteractingActor 交互的发起者
 * @param InteractionComponent 交互组件
 */
void AGSHeroCharacter::PostInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent)
{
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag) && HasAuthority())
	{
		// 应用复活效果
		AbilitySystemComponent->ApplyGameplayEffectToSelf(Cast<UGameplayEffect>(ReviveEffect->GetDefaultObject()), 1.0f, AbilitySystemComponent->MakeEffectContext());
	}
}

/**
 * 获取交互前的同步类型（实现IGSInteractable接口）
 * @param bShouldSync 是否需要同步
 * @param Type 同步类型
 * @param InteractionComponent 交互组件
 */
void AGSHeroCharacter::GetPreInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const
{
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag))
	{
		bShouldSync = true;
		Type = EAbilityTaskNetSyncType::OnlyClientWait;
		return;
	}

	IGSInteractable::GetPreInteractSyncType_Implementation(bShouldSync, Type, InteractionComponent);
}

/**
 * 取消交互（实现IGSInteractable接口）
 * @param InteractionComponent 交互组件
 */
void AGSHeroCharacter::CancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent)
{
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag) && HasAuthority())
	{
		// 取消复活能力
		FGameplayTagContainer CancelTags(FGameplayTag::RequestGameplayTag("Ability.Revive"));
		AbilitySystemComponent->CancelAbilities(&CancelTags);
	}
}

/**
 * 获取交互取消委托（实现IGSInteractable接口）
 * @param InteractionComponent 交互组件
 * @return 交互取消委托的指针
 */
FSimpleMulticastDelegate* AGSHeroCharacter::GetTargetCancelInteractionDelegate(UPrimitiveComponent* InteractionComponent)
{
	return &InteractionCanceledDelegate;
}

/**
 * 角色开始播放时调用
 */
void AGSHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	StartingFirstPersonMeshLocation = FirstPersonMesh->GetRelativeLocation();

	// 仅在世界中放置的英雄和玩家是服务器时需要。在重生时，它们在PossessedBy中设置。
	// 当玩家是客户端时，浮动状态栏都在OnRep_PlayerState中设置。
	InitializeFloatingStatusBar();

	// CurrentWeapon仅向模拟客户端复制，因此手动同步当前武器
	if (GetLocalRole() == ROLE_AutonomousProxy)
	{
		ServerSyncCurrentWeapon();
	}
}

/**
 * 角色结束播放时调用
 */
void AGSHeroCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 如果被杀死，取消正在进行的复活
	Execute_InteractableCancelInteraction(this, GetThirdPersonMesh());

	// 清除ASC上的CurrentWeaponTag。这在UnEquipCurrentWeapon()中自然发生，
	// 但它只在服务器上从英雄死亡时调用（OnRep_CurrentWeapon()会在客户端处理它，但由于英雄被标记为待销毁，它永远不会被调用）。
	// 这确保客户端也清除它。
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(CurrentWeaponTag);
		CurrentWeaponTag = NoWeaponTag;
		AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
	}

	Super::EndPlay(EndPlayReason);
}

/**
 * 组件初始化后调用
 */
void AGSHeroCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// 保存初始状态值
	StartingThirdPersonCameraBoomArmLength = ThirdPersonCameraBoom->TargetArmLength;
	StartingThirdPersonCameraBoomLocation = ThirdPersonCameraBoom->GetRelativeLocation();
	StartingThirdPersonMeshLocation = GetMesh()->GetRelativeLocation();

	// 在下一帧生成默认物品栏
	GetWorldTimerManager().SetTimerForNextTick(this, &AGSHeroCharacter::SpawnDefaultInventory);
}

/**
 * 垂直视角控制（直接输入值）
 */
void AGSHeroCharacter::LookUp(float Value)
{
	if (IsAlive())
	{
		AddControllerPitchInput(Value);
	}
}

/**
 * 垂直视角控制（按速率）
 */
void AGSHeroCharacter::LookUpRate(float Value)
{
	if (IsAlive())
	{
		AddControllerPitchInput(Value * BaseLookUpRate * GetWorld()->DeltaTimeSeconds);
	}
}

/**
 * 水平视角控制（直接输入值）
 */
void AGSHeroCharacter::Turn(float Value)
{
	if (IsAlive())
	{
		AddControllerYawInput(Value);
	}
}

/**
 * 水平视角控制（按速率）
 */
void AGSHeroCharacter::TurnRate(float Value)
{
	if (IsAlive())
	{
		AddControllerYawInput(Value * BaseTurnRate * GetWorld()->DeltaTimeSeconds);
	}
}

/**
 * 向前移动
 */
void AGSHeroCharacter::MoveForward(float Value)
{
	if (IsAlive())
	{
		AddMovementInput(UKismetMathLibrary::GetForwardVector(FRotator(0, GetControlRotation().Yaw, 0)), Value);
	}
}

/**
 * 向右移动
 */
void AGSHeroCharacter::MoveRight(float Value)
{
	if (IsAlive())
	{
		AddMovementInput(UKismetMathLibrary::GetRightVector(FRotator(0, GetControlRotation().Yaw, 0)), Value);
	}
}

/**
 * 切换第一人称/第三人称视角
 */
void AGSHeroCharacter::TogglePerspective()
{
	// 如果被击倒，始终使用第三人称
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag))
	{
		return;
	}

	// 切换视角状态
	bIsFirstPersonPerspective = !bIsFirstPersonPerspective;
	SetPerspective(bIsFirstPersonPerspective);
}

/**
 * 设置角色视角
 * @param InIsFirstPersonPerspective 是否为第一人称视角
 */
void AGSHeroCharacter::SetPerspective(bool InIsFirstPersonPerspective)
{
	// 如果被击倒，始终使用第三人称
	if (IsValid(AbilitySystemComponent) && AbilitySystemComponent->HasMatchingGameplayTag(KnockedDownTag) && InIsFirstPersonPerspective)
	{
		return;
	}

	// 仅为本地控制的玩家更改视角。模拟代理应该保持第三人称。
	// 要切换相机，停用当前相机（默认为ThirdPersonCamera），激活所需的相机，然后在自身上调用PlayerController->SetViewTarget()
	AGSPlayerController* PC = GetController<AGSPlayerController>();
	if (PC && PC->IsLocalPlayerController())
	{
		if (InIsFirstPersonPerspective)
		{
			// 切换到第一人称视角
			ThirdPersonCamera->Deactivate();
			FirstPersonCamera->Activate();
			PC->SetViewTarget(this);

			GetMesh()->SetVisibility(false, true);
			FirstPersonMesh->SetVisibility(true, true);

			// 移动第三人称网格以避免阴影看起来断开
			GetMesh()->SetRelativeLocation(StartingThirdPersonMeshLocation + FVector(-120.0f, 0.0f, 0.0f));
		}
		else
		{
			// 切换到第三人称视角
			FirstPersonCamera->Deactivate();
			ThirdPersonCamera->Activate();
			PC->SetViewTarget(this);

			FirstPersonMesh->SetVisibility(false, true);
			GetMesh()->SetVisibility(true, true);

			// 重置第三人称网格位置
			GetMesh()->SetRelativeLocation(StartingThirdPersonMeshLocation);
		}
	}
}

/**
 * 初始化浮动状态栏
 */
void AGSHeroCharacter::InitializeFloatingStatusBar()
{
	// 仅创建一次
	if (UIFloatingStatusBar || !IsValid(AbilitySystemComponent))
	{
		return;
	}

	// 不为本地控制的玩家创建。我们可以稍后添加一个游戏设置来切换这个功能。
	if (IsPlayerControlled() && IsLocallyControlled())
	{
		return;
	}

	// 需要有效的PlayerState
	if (!GetPlayerState())
	{
		return;
	}

	// 只为本地拥有的玩家设置UI，不为AI或PlayerControllers的服务器副本设置
	AGSPlayerController* PC = Cast<AGSPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
	if (PC && PC->IsLocalPlayerController())
	{
		if (UIFloatingStatusBarClass)
		{
			UIFloatingStatusBar = CreateWidget<UGSFloatingStatusBarWidget>(PC, UIFloatingStatusBarClass);
			if (UIFloatingStatusBar && UIFloatingStatusBarComponent)
			{
				// 必须在 SetWidget 触发控件 Construct 之前设置拥有者，
				// 否则浮动状态栏在 Construct 里读不到 OwningCharacter，
				// 属性变化监听不会注册，血条/护盾条就不会随受伤刷新。
				UIFloatingStatusBar->OwningCharacter = this;

				UIFloatingStatusBarComponent->SetWidget(UIFloatingStatusBar);

				// 设置浮动状态栏的初始值
				UIFloatingStatusBar->SetHealthPercentage(GetHealth() / GetMaxHealth());
				UIFloatingStatusBar->SetManaPercentage(GetMana() / GetMaxMana());
				UIFloatingStatusBar->SetShieldPercentage(GetShield() / GetMaxShield());
				UIFloatingStatusBar->SetCharacterName(CharacterName);
			}
		}
	}
}

/**
 * 当PlayerState复制到客户端时调用
 */
void AGSHeroCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	AGSPlayerState* PS = GetPlayerState<AGSPlayerState>();
	if (PS)
	{
		// 为客户端设置ASC。服务器在PossessedBy中执行此操作。
		AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(PS->GetAbilitySystemComponent());

		// 为客户端初始化ASC Actor信息。当服务器拥有新Actor时，它会初始化其ASC。
		AbilitySystemComponent->InitAbilityActorInfo(PS, this);

		// 将玩家输入绑定到能力系统组件
		BindASCInput();

		// 添加能力激活失败回调
		AbilitySystemComponent->AbilityFailedCallbacks.AddUObject(this, &AGSHeroCharacter::OnAbilityActivationFailed);

		// 设置属性集引用
		AttributeSetBase = PS->GetAttributeSetBase();
		AmmoAttributeSet = PS->GetAmmoAttributeSet();

		// 初始化属性
		InitializeAttributes();

		// 创建HUD
		AGSPlayerController* PC = Cast<AGSPlayerController>(GetController());
		if (PC)
		{
			PC->CreateHUD();
		}
		
		// 如果当前武器在PlayerState之前复制，在ASC上设置标签
		if (CurrentWeapon)
		{
			AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
			// 更新拥有角色和ASC，以防它在PlayerState之前复制
			CurrentWeapon->SetOwningCharacter(this);

			// 设置弹药变化委托
			if (!PrimaryReserveAmmoChangedDelegateHandle.IsValid())
			{
				PrimaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType)).AddUObject(this, &AGSHeroCharacter::CurrentWeaponPrimaryReserveAmmoChanged);
			}
			if (!SecondaryReserveAmmoChangedDelegateHandle.IsValid())
			{
				SecondaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(CurrentWeapon->SecondaryAmmoType)).AddUObject(this, &AGSHeroCharacter::CurrentWeaponSecondaryReserveAmmoChanged);
			}
		}

		// 如果角色处于死亡状态，设置属性为最大值（仅重生需要）
		if (AbilitySystemComponent->GetTagCount(DeadTag) > 0)
		{
			SetHealth(GetMaxHealth());
			SetMana(GetMaxMana());
			SetStamina(GetMaxStamina());
			SetShield(GetMaxShield());
		}

		// 代理上的模拟在调用BeginPlay时尚未拥有其PlayerStates，因此我们再次在此处调用它
		InitializeFloatingStatusBar();
	}
}

/**
 * 当控制器复制到客户端时调用
 */
void AGSHeroCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();

	// 设置初始视角
	SetupStartupPerspective();
}

/**
 * 将输入绑定到能力系统组件
 */
void AGSHeroCharacter::BindASCInput()
{
	if (!bASCInputBound && IsValid(AbilitySystemComponent) && IsValid(InputComponent))
	{
		FTopLevelAssetPath AbilityEnumAssetPath = FTopLevelAssetPath(FName("/Script/GASShooter"), FName("EGSAbilityInputID"));
		AbilitySystemComponent->BindAbilityActivationToInputComponent(InputComponent, FGameplayAbilityInputBinds(FString("ConfirmTarget"),
			FString("CancelTarget"), AbilityEnumAssetPath, static_cast<int32>(EGSAbilityInputID::Confirm), static_cast<int32>(EGSAbilityInputID::Cancel)));

		bASCInputBound = true;
	}
}

/**
 * 生成默认物品栏武器
 */
void AGSHeroCharacter::SpawnDefaultInventory()
{
	if (GetLocalRole() < ROLE_Authority)
	{
		return;
	}

	int32 NumWeaponClasses = DefaultInventoryWeaponClasses.Num();
	for (int32 i = 0; i < NumWeaponClasses; i++)
	{
		if (!DefaultInventoryWeaponClasses[i])
		{
			// 在蓝图的数组中添加了空项
			continue;
		}

		// 延迟生成武器以设置属性
		AGSWeapon* NewWeapon = GetWorld()->SpawnActorDeferred<AGSWeapon>(DefaultInventoryWeaponClasses[i],
			FTransform::Identity, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		NewWeapon->bSpawnWithCollision = false;
		NewWeapon->FinishSpawning(FTransform::Identity);

		// 自动装备第一个武器
		bool bEquipFirstWeapon = i == 0;
		AddWeaponToInventory(NewWeapon, bEquipFirstWeapon);
	}
}

/**
 * 设置初始视角
 */
void AGSHeroCharacter::SetupStartupPerspective()
{
	APlayerController* PC = Cast<APlayerController>(GetController());

	if (PC && PC->IsLocalController())
	{
		bIsFirstPersonPerspective = bStartInFirstPersonPerspective;
		SetPerspective(bIsFirstPersonPerspective);
	}
}

/**
 * 检查武器是否已在物品栏中
 * @param InWeapon 要检查的武器
 * @return 武器是否已存在于物品栏中
 */
bool AGSHeroCharacter::DoesWeaponExistInInventory(AGSWeapon* InWeapon)
{
	for (AGSWeapon* Weapon : Inventory.Weapons)
	{
		if (Weapon && InWeapon && Weapon->GetClass() == InWeapon->GetClass())
		{
			return true;
		}
	}

	return false;
}

/**
 * 设置当前装备的武器
 * @param NewWeapon 新武器
 * @param LastWeapon 上一个武器
 */
void AGSHeroCharacter::SetCurrentWeapon(AGSWeapon* NewWeapon, AGSWeapon* LastWeapon)
{
	if (NewWeapon == LastWeapon)
	{
		return;
	}

	// 取消活动的武器能力
	if (AbilitySystemComponent)
	{
		FGameplayTagContainer AbilityTagsToCancel = FGameplayTagContainer(WeaponAbilityTag);
		AbilitySystemComponent->CancelAbilities(&AbilityTagsToCancel);
	}

	// 取消装备上一个武器
	UnEquipWeapon(LastWeapon);

	if (NewWeapon)
	{
		if (AbilitySystemComponent)
		{
			// 清除可能的NoWeaponTag
			AbilitySystemComponent->RemoveLooseGameplayTag(CurrentWeaponTag);
		}

		// 从OnRep_CurrentWeapon来的武器不会设置所有者
		CurrentWeapon = NewWeapon;
		CurrentWeapon->SetOwningCharacter(this);
		CurrentWeapon->Equip();
		CurrentWeaponTag = CurrentWeapon->WeaponTag;

		if (AbilitySystemComponent)
		{
			// 添加当前武器标签
			AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
		}

		// 更新HUD显示
		AGSPlayerController* PC = GetController<AGSPlayerController>();
		if (PC && PC->IsLocalController())
		{
			PC->SetEquippedWeaponPrimaryIconFromSprite(CurrentWeapon->PrimaryIcon);
			PC->SetEquippedWeaponStatusText(CurrentWeapon->StatusText);
			PC->SetPrimaryClipAmmo(CurrentWeapon->GetPrimaryClipAmmo());
			PC->SetPrimaryReserveAmmo(GetPrimaryReserveAmmo());
			PC->SetHUDReticle(CurrentWeapon->GetPrimaryHUDReticleClass());
		}

		// 添加弹药变化委托
		NewWeapon->OnPrimaryClipAmmoChanged.AddDynamic(this, &AGSHeroCharacter::CurrentWeaponPrimaryClipAmmoChanged);
		NewWeapon->OnSecondaryClipAmmoChanged.AddDynamic(this, &AGSHeroCharacter::CurrentWeaponSecondaryClipAmmoChanged);
		
		if (AbilitySystemComponent)
		{
			PrimaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(CurrentWeapon->PrimaryAmmoType)).AddUObject(this, &AGSHeroCharacter::CurrentWeaponPrimaryReserveAmmoChanged);
			SecondaryReserveAmmoChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(CurrentWeapon->SecondaryAmmoType)).AddUObject(this, &AGSHeroCharacter::CurrentWeaponSecondaryReserveAmmoChanged);
		}

		// 播放装备动画
		UAnimMontage* Equip1PMontage = CurrentWeapon->GetEquip1PMontage();
		if (Equip1PMontage && GetFirstPersonMesh())
		{
			GetFirstPersonMesh()->GetAnimInstance()->Montage_Play(Equip1PMontage);
		}

		UAnimMontage* Equip3PMontage = CurrentWeapon->GetEquip3PMontage();
		if (Equip3PMontage && GetThirdPersonMesh())
		{
			GetThirdPersonMesh()->GetAnimInstance()->Montage_Play(Equip3PMontage);
		}
	}
	else
	{
		// 这将清除HUD、标签等
		UnEquipCurrentWeapon();
	}
}

/**
 * 取消装备特定武器
 * @param WeaponToUnEquip 要取消装备的武器
 */
void AGSHeroCharacter::UnEquipWeapon(AGSWeapon* WeaponToUnEquip)
{
	if (WeaponToUnEquip)
	{
		// 移除弹药变化委托
		WeaponToUnEquip->OnPrimaryClipAmmoChanged.RemoveDynamic(this, &AGSHeroCharacter::CurrentWeaponPrimaryClipAmmoChanged);
		WeaponToUnEquip->OnSecondaryClipAmmoChanged.RemoveDynamic(this, &AGSHeroCharacter::CurrentWeaponSecondaryClipAmmoChanged);

		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(WeaponToUnEquip->PrimaryAmmoType)).Remove(PrimaryReserveAmmoChangedDelegateHandle);
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UGSAmmoAttributeSet::GetReserveAmmoAttributeFromTag(WeaponToUnEquip->SecondaryAmmoType)).Remove(SecondaryReserveAmmoChangedDelegateHandle);
		}
		
		// 调用武器的取消装备方法
		WeaponToUnEquip->UnEquip();
	}
}

/**
 * 取消装备当前武器
 */
void AGSHeroCharacter::UnEquipCurrentWeapon()
{
	if (AbilitySystemComponent)
	{
		// 移除当前武器标签，添加无武器标签
		AbilitySystemComponent->RemoveLooseGameplayTag(CurrentWeaponTag);
		CurrentWeaponTag = NoWeaponTag;
		AbilitySystemComponent->AddLooseGameplayTag(CurrentWeaponTag);
	}

	// 取消装备当前武器并设为空
	UnEquipWeapon(CurrentWeapon);
	CurrentWeapon = nullptr;

	// 清除HUD显示
	AGSPlayerController* PC = GetController<AGSPlayerController>();
	if (PC && PC->IsLocalController())
	{
		PC->SetEquippedWeaponPrimaryIconFromSprite(nullptr);
		PC->SetEquippedWeaponStatusText(FText());
		PC->SetPrimaryClipAmmo(0);
		PC->SetPrimaryReserveAmmo(0);
		PC->SetHUDReticle(nullptr);
	}
}

/**
 * 当前武器主弹药夹弹药数量变化时的处理
 * @param OldPrimaryClipAmmo 旧的主弹药夹弹药数量
 * @param NewPrimaryClipAmmo 新的主弹药夹弹药数量
 */
void AGSHeroCharacter::CurrentWeaponPrimaryClipAmmoChanged(int32 OldPrimaryClipAmmo, int32 NewPrimaryClipAmmo)
{
	// 更新HUD显示
	AGSPlayerController* PC = GetController<AGSPlayerController>();
	if (PC && PC->IsLocalController())
	{
		PC->SetPrimaryClipAmmo(NewPrimaryClipAmmo);
	}
}

/**
 * 当前武器副弹药夹弹药数量变化时的处理
 * @param OldSecondaryClipAmmo 旧的副弹药夹弹药数量
 * @param NewSecondaryClipAmmo 新的副弹药夹弹药数量
 */
void AGSHeroCharacter::CurrentWeaponSecondaryClipAmmoChanged(int32 OldSecondaryClipAmmo, int32 NewSecondaryClipAmmo)
{
	// 更新HUD显示
	AGSPlayerController* PC = GetController<AGSPlayerController>();
	if (PC && PC->IsLocalController())
	{
		PC->SetSecondaryClipAmmo(NewSecondaryClipAmmo);
	}
}

/**
 * 当前武器主弹药储备数量变化时的处理
 * @param Data 属性变化数据
 */
void AGSHeroCharacter::CurrentWeaponPrimaryReserveAmmoChanged(const FOnAttributeChangeData& Data)
{
	// 更新HUD显示
	AGSPlayerController* PC = GetController<AGSPlayerController>();
	if (PC && PC->IsLocalController())
	{
		PC->SetPrimaryReserveAmmo(Data.NewValue);
	}
}

/**
 * 当前武器副弹药储备数量变化时的处理
 * @param Data 属性变化数据
 */
void AGSHeroCharacter::CurrentWeaponSecondaryReserveAmmoChanged(const FOnAttributeChangeData& Data)
{
	// 更新HUD显示
	AGSPlayerController* PC = GetController<AGSPlayerController>();
	if (PC && PC->IsLocalController())
	{
		PC->SetSecondaryReserveAmmo(Data.NewValue);
	}
}

/**
 * 武器切换延迟复制标签变化时的处理
 * @param CallbackTag 变化的标签
 * @param NewCount 新的标签计数
 */
void AGSHeroCharacter::WeaponChangingDelayReplicationTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	if (CallbackTag == WeaponChangingDelayReplicationTag)
	{
		if (NewCount < 1)
		{
			// 我们只向模拟客户端复制当前武器，因此在武器切换延迟复制标签移除时手动同步它。
			// 我们在装备蒙太奇后保持武器切换标签约1秒，以允许在服务器尝试覆盖下一个本地预测的武器之前再次激活武器切换。
			ClientSyncCurrentWeapon(CurrentWeapon);
		}
	}
}

/**
 * 当CurrentWeapon复制到客户端时调用
 * @param LastWeapon 上一个武器
 */
void AGSHeroCharacter::OnRep_CurrentWeapon(AGSWeapon* LastWeapon)
{
	bChangedWeaponLocally = false;
	SetCurrentWeapon(CurrentWeapon, LastWeapon);
}

/**
 * 当Inventory复制到客户端时调用
 */
void AGSHeroCharacter::OnRep_Inventory()
{
	if (GetLocalRole() == ROLE_AutonomousProxy && Inventory.Weapons.Num() > 0 && !CurrentWeapon)
	{
		// 由于我们不向拥有客户端复制CurrentWeapon，这是一种请求服务器在通过复制从服务器生成后同步CurrentWeapon的方法。
		// 武器生成是复制的，但CurrentWeapon变量在拥有客户端上不是。
		ServerSyncCurrentWeapon();
	}
}

/**
 * 能力激活失败时的处理
 * @param FailedAbility 失败的能力
 * @param FailTags 失败标签
 */
void AGSHeroCharacter::OnAbilityActivationFailed(const UGameplayAbility* FailedAbility, const FGameplayTagContainer& FailTags)
{
	if (FailedAbility && FailedAbility->GetAssetTags().HasTagExact(FGameplayTag::RequestGameplayTag(FName("Ability.Weapon.IsChanging"))))
	{
		if (bChangedWeaponLocally)
		{
			// 请求服务器重新同步我们预测性更改的CurrentWeapon
			UE_LOG(LogTemp, Warning, TEXT("%s Weapon Changing ability activation failed. Syncing CurrentWeapon. %s. %s"), *FString(__FUNCTION__),
				*UGSBlueprintFunctionLibrary::GetPlayerEditorWindowRole(GetWorld()), *FailTags.ToString());

			ServerSyncCurrentWeapon();
		}
	}
}

/**
 * 服务器同步当前武器到客户端的实现
 */
void AGSHeroCharacter::ServerSyncCurrentWeapon_Implementation()
{
	ClientSyncCurrentWeapon(CurrentWeapon);
}

/**
 * 服务器同步当前武器的验证
 */
bool AGSHeroCharacter::ServerSyncCurrentWeapon_Validate()
{
	return true;
}

/**
 * 客户端同步当前武器的实现
 * @param InWeapon 要同步的武器
 */
void AGSHeroCharacter::ClientSyncCurrentWeapon_Implementation(AGSWeapon* InWeapon)
{
	AGSWeapon* LastWeapon = CurrentWeapon;
	CurrentWeapon = InWeapon;
	OnRep_CurrentWeapon(LastWeapon);
}

/**
 * 客户端同步当前武器的验证
 * @param InWeapon 要同步的武器
 */
bool AGSHeroCharacter::ClientSyncCurrentWeapon_Validate(AGSWeapon* InWeapon)
{
	return true;
}