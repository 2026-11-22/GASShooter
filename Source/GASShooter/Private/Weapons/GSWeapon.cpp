// Copyright 2024 Dan Kestranek.

// 包含必要的头文件
#include "Weapons/GSWeapon.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "Characters/Abilities/GSGATA_LineTrace.h"
#include "Characters/Abilities/GSGATA_SphereTrace.h"
#include "Characters/Heroes/GSHeroCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GSBlueprintFunctionLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Player/GSPlayerController.h"

// 设置默认值
AGSWeapon::AGSWeapon()
{
	// 禁用Actor的Tick更新，优化性能
	PrimaryActorTick.bCanEverTick = false;

	// 启用网络复制功能
	bReplicates = true;
	// 使用所有者的相关性检查，优化网络带宽
	bNetUseOwnerRelevancy = true;
	// 设置网络更新频率为100Hz，确保武器状态的实时同步
	SetNetUpdateFrequency(100.0f); // 设置为适合您游戏的值
	// 控制生成时是否启用碰撞
	bSpawnWithCollision = true;
	// 初始化弹药相关属性
	PrimaryClipAmmo = 0;
	MaxPrimaryClipAmmo = 0;
	SecondaryClipAmmo = 0;
	MaxSecondaryClipAmmo = 0;
	bInfiniteAmmo = false;
	// 设置默认弹药类型标签
	PrimaryAmmoType = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.None"));
	SecondaryAmmoType = FGameplayTag::RequestGameplayTag(FName("Weapon.Ammo.None"));

	// 创建碰撞组件
	CollisionComp = CreateDefaultSubobject<UCapsuleComponent>(FName("CollisionComponent"));
	CollisionComp->InitCapsuleSize(40.0f, 50.0f);
	CollisionComp->SetCollisionObjectType(COLLISION_PICKUP);
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::NoCollision); // 在拾取模式下手动启用
	CollisionComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RootComponent = CollisionComp;

	// 创建第一人称武器网格组件
	WeaponMesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(FName("WeaponMesh1P"));
	WeaponMesh1P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh1P->CastShadow = false;
	WeaponMesh1P->SetVisibility(false, true);
	WeaponMesh1P->SetupAttachment(CollisionComp);
	// 即使不可见也始终更新动画姿势
	WeaponMesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;

	// 设置第三人称武器在拾取状态下的相对位置
	WeaponMesh3PickupRelativeLocation = FVector(0.0f, -25.0f, 0.0f);

	// 创建第三人称武器网格组件
	WeaponMesh3P = CreateDefaultSubobject<USkeletalMeshComponent>(FName("WeaponMesh3P"));
	WeaponMesh3P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh3P->SetupAttachment(CollisionComp);
	WeaponMesh3P->SetRelativeLocation(WeaponMesh3PickupRelativeLocation);
	WeaponMesh3P->CastShadow = true;
	WeaponMesh3P->SetVisibility(true, true);
	// 即使不可见也始终更新动画姿势
	WeaponMesh3P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;

	// 请求游戏标签，用于武器能力和状态标识
	WeaponPrimaryInstantAbilityTag = FGameplayTag::RequestGameplayTag("Ability.Weapon.Primary.Instant");
	WeaponSecondaryInstantAbilityTag = FGameplayTag::RequestGameplayTag("Ability.Weapon.Secondary.Instant");
	WeaponAlternateInstantAbilityTag = FGameplayTag::RequestGameplayTag("Ability.Weapon.Alternate.Instant");
	WeaponIsFiringTag = FGameplayTag::RequestGameplayTag("Weapon.IsFiring");

	// 初始化武器射击模式和状态文本
	FireMode = FGameplayTag::RequestGameplayTag("Weapon.FireMode.None");
	StatusText = DefaultStatusText;

	// 添加限制拾取的标签（死亡或击倒状态的角色无法拾取武器）
	RestrictedPickupTags.AddTag(FGameplayTag::RequestGameplayTag("State.Dead"));
	RestrictedPickupTags.AddTag(FGameplayTag::RequestGameplayTag("State.KnockedDown"));
}

// 获取武器的能力系统组件
UAbilitySystemComponent* AGSWeapon::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

// 获取第一人称武器网格组件
USkeletalMeshComponent* AGSWeapon::GetWeaponMesh1P() const
{
	return WeaponMesh1P;
}

// 获取第三人称武器网格组件
USkeletalMeshComponent* AGSWeapon::GetWeaponMesh3P() const
{
	return WeaponMesh3P;
}

// 设置网络复制属性
void AGSWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 设置只在所有者端复制的属性
	DOREPLIFETIME_CONDITION(AGSWeapon, OwningCharacter, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AGSWeapon, PrimaryClipAmmo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AGSWeapon, MaxPrimaryClipAmmo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AGSWeapon, SecondaryClipAmmo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AGSWeapon, MaxSecondaryClipAmmo, COND_OwnerOnly);
}

// 在复制前进行处理，用于优化网络同步
void AGSWeapon::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);

	// 仅当武器不在射击状态时才复制弹药数量，优化网络同步
	DOREPLIFETIME_ACTIVE_OVERRIDE(AGSWeapon, PrimaryClipAmmo, (IsValid(AbilitySystemComponent) && !AbilitySystemComponent->HasMatchingGameplayTag(WeaponIsFiringTag)));
	DOREPLIFETIME_ACTIVE_OVERRIDE(AGSWeapon, SecondaryClipAmmo, (IsValid(AbilitySystemComponent) && !AbilitySystemComponent->HasMatchingGameplayTag(WeaponIsFiringTag)));
}

// 设置武器的所有者角色
void AGSWeapon::SetOwningCharacter(AGSHeroCharacter* InOwningCharacter)
{
	OwningCharacter = InOwningCharacter;
	if (OwningCharacter)
	{
		// 当被添加到物品栏时调用
		AbilitySystemComponent = Cast<UGSAbilitySystemComponent>(OwningCharacter->GetAbilitySystemComponent());
		SetOwner(InOwningCharacter);
		// 附加到所有者的根组件
		AttachToComponent(OwningCharacter->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		// 禁用碰撞
		CollisionComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// 如果不是当前装备的武器，则隐藏第三人称网格
		if (OwningCharacter->GetCurrentWeapon() != this)
		{
			WeaponMesh3P->CastShadow = false;
			WeaponMesh3P->SetVisibility(true, true);
			WeaponMesh3P->SetVisibility(false, true);
		}
	}
	else
	{
		// 没有所有者时重置相关属性
		AbilitySystemComponent = nullptr;
		SetOwner(nullptr);
		// 从当前附加的Actor分离
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}
}

// 处理与其他Actor的重叠事件
void AGSWeapon::NotifyActorBeginOverlap(AActor* Other)
{
	Super::NotifyActorBeginOverlap(Other);

	// 如果武器有效且没有所有者，则尝试让角色拾取
	if (IsValid(this) && !OwningCharacter)
	{
		PickUpOnTouch(Cast<AGSHeroCharacter>(Other));
	}
}

// 装备武器
void AGSWeapon::Equip()
{
	if (!OwningCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("%s %s OwningCharacter is nullptr"), *FString(__FUNCTION__), *GetName());
		return;
	}

	// 获取武器附加点
	FName AttachPoint = OwningCharacter->GetWeaponAttachPoint();

	// 设置第一人称武器网格
	if (WeaponMesh1P)
	{
		WeaponMesh1P->AttachToComponent(OwningCharacter->GetFirstPersonMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, AttachPoint);
		WeaponMesh1P->SetRelativeLocation(WeaponMesh1PEquippedRelativeLocation);
		WeaponMesh1P->SetRelativeRotation(FRotator(0, 0, -90.0f));

		// 根据视角设置可见性
		if (OwningCharacter->IsInFirstPersonPerspective())
		{
			WeaponMesh1P->SetVisibility(true, true);
		}
		else
		{
			WeaponMesh1P->SetVisibility(false, true);
		}
	}

	// 设置第三人称武器网格
	if (WeaponMesh3P)
	{
		WeaponMesh3P->AttachToComponent(OwningCharacter->GetThirdPersonMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, AttachPoint);
		WeaponMesh3P->SetRelativeLocation(WeaponMesh3PEquippedRelativeLocation);
		WeaponMesh3P->SetRelativeRotation(FRotator(0, 0, -90.0f));
		WeaponMesh3P->CastShadow = true;
		WeaponMesh3P->bCastHiddenShadow = true;

		// 根据视角设置可见性（注意第一人称时的特殊处理，确保阴影正确显示）
		if (OwningCharacter->IsInFirstPersonPerspective())
		{
			WeaponMesh3P->SetVisibility(true, true); // 没有这一行，武器的第三人称阴影不会显示
			WeaponMesh3P->SetVisibility(false, true);
		}
		else
		{
			WeaponMesh3P->SetVisibility(true, true);
		}
	}
}

// 卸载武器
void AGSWeapon::UnEquip()
{
	if (OwningCharacter == nullptr)
	{
		return;
	}

	// 必须分离组件，以防止切换视角时所有附加的网格都变得可见

	// 处理第一人称网格
	WeaponMesh1P->DetachFromComponent(FDetachmentTransformRules::KeepRelativeTransform);
	WeaponMesh1P->SetVisibility(false, true);

	// 处理第三人称网格
	WeaponMesh3P->DetachFromComponent(FDetachmentTransformRules::KeepRelativeTransform);
	WeaponMesh3P->CastShadow = false;
	WeaponMesh3P->bCastHiddenShadow = false;
	WeaponMesh3P->SetVisibility(true, true); // 没有这一行，已卸载武器的第三人称阴影会残留
	WeaponMesh3P->SetVisibility(false, true);
}

// 向武器所有者添加武器能力
void AGSWeapon::AddAbilities()
{
	// 检查所有者和能力系统组件是否有效
	if (!IsValid(OwningCharacter) || !OwningCharacter->GetAbilitySystemComponent())
	{
		return;
	}

	UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(OwningCharacter->GetAbilitySystemComponent());

	if (!ASC)
	{
		UE_LOG(LogTemp, Error, TEXT("%s %s Role: %s ASC is null"), *FString(__FUNCTION__), *GetName(), GET_ACTOR_ROLE_FSTRING(OwningCharacter));
		return;
	}

	// 只在服务器端授予能力
	if (GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	// 为所有者添加武器的所有能力
	for (TSubclassOf<UGSGameplayAbility>& Ability : Abilities)
	{
		AbilitySpecHandles.Add(ASC->GiveAbility(
			FGameplayAbilitySpec(Ability, GetAbilityLevel(Ability.GetDefaultObject()->AbilityID), static_cast<int32>(Ability.GetDefaultObject()->AbilityInputID), this)));
	}
}

// 从武器所有者移除武器能力
void AGSWeapon::RemoveAbilities()
{
	// 检查所有者和能力系统组件是否有效
	if (!IsValid(OwningCharacter) || !OwningCharacter->GetAbilitySystemComponent())
	{
		return;
	}

	UGSAbilitySystemComponent* ASC = Cast<UGSAbilitySystemComponent>(OwningCharacter->GetAbilitySystemComponent());

	if (!ASC)
	{
		return;
	}

	// 只在服务器端移除能力
	if (GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	// 移除所有添加的能力
	for (FGameplayAbilitySpecHandle& SpecHandle : AbilitySpecHandles)
	{
		ASC->ClearAbility(SpecHandle);
	}
}

// 获取武器能力等级
int32 AGSWeapon::GetAbilityLevel(EGSAbilityInputID AbilityID)
{
	// 目前所有能力都是等级1
	return 1;
}

// 重置武器状态到默认值
void AGSWeapon::ResetWeapon()
{
	FireMode = DefaultFireMode;
	StatusText = DefaultStatusText;
}

// 武器被丢弃的实现（在服务器端执行）
void AGSWeapon::OnDropped_Implementation(FVector NewLocation)
{
	// 清除所有者
	SetOwningCharacter(nullptr);
	// 重置武器状态
	ResetWeapon();

	// 设置新位置并启用碰撞
	SetActorLocation(NewLocation);
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	// 重新附加和设置第一人称网格
	if (WeaponMesh1P)
	{
		WeaponMesh1P->AttachToComponent(CollisionComp, FAttachmentTransformRules::SnapToTargetIncludingScale);
		WeaponMesh1P->SetVisibility(false, true);
	}

	// 重新附加和设置第三人称网格为拾取状态
	if (WeaponMesh3P)
	{
		WeaponMesh3P->AttachToComponent(CollisionComp, FAttachmentTransformRules::SnapToTargetIncludingScale);
		WeaponMesh3P->SetRelativeLocation(WeaponMesh3PickupRelativeLocation);
		WeaponMesh3P->CastShadow = true;
		WeaponMesh3P->SetVisibility(true, true);
	}
}

// 验证武器丢弃的参数（始终返回true）
bool AGSWeapon::OnDropped_Validate(FVector NewLocation)
{
	return true;
}

// 获取主弹药夹当前弹药数量
int32 AGSWeapon::GetPrimaryClipAmmo() const
{
	return PrimaryClipAmmo;
}

// 获取主弹药夹最大弹药数量
int32 AGSWeapon::GetMaxPrimaryClipAmmo() const
{
	return MaxPrimaryClipAmmo;
}

// 获取副弹药夹当前弹药数量
int32 AGSWeapon::GetSecondaryClipAmmo() const
{
	return SecondaryClipAmmo;
}

// 获取副弹药夹最大弹药数量
int32 AGSWeapon::GetMaxSecondaryClipAmmo() const
{
	return MaxSecondaryClipAmmo;
}

// 设置主弹药夹弹药数量并广播变化
void AGSWeapon::SetPrimaryClipAmmo(int32 NewPrimaryClipAmmo)
{
	int32 OldPrimaryClipAmmo = PrimaryClipAmmo;
	PrimaryClipAmmo = NewPrimaryClipAmmo;
	OnPrimaryClipAmmoChanged.Broadcast(OldPrimaryClipAmmo, PrimaryClipAmmo);
}

// 设置主弹药夹最大弹药数量并广播变化
void AGSWeapon::SetMaxPrimaryClipAmmo(int32 NewMaxPrimaryClipAmmo)
{
	int32 OldMaxPrimaryClipAmmo = MaxPrimaryClipAmmo;
	MaxPrimaryClipAmmo = NewMaxPrimaryClipAmmo;
	OnMaxPrimaryClipAmmoChanged.Broadcast(OldMaxPrimaryClipAmmo, MaxPrimaryClipAmmo);
}

// 设置副弹药夹弹药数量并广播变化
void AGSWeapon::SetSecondaryClipAmmo(int32 NewSecondaryClipAmmo)
{
	int32 OldSecondaryClipAmmo = SecondaryClipAmmo;
	SecondaryClipAmmo = NewSecondaryClipAmmo;
	OnSecondaryClipAmmoChanged.Broadcast(OldSecondaryClipAmmo, SecondaryClipAmmo);
}

// 设置副弹药夹最大弹药数量并广播变化
void AGSWeapon::SetMaxSecondaryClipAmmo(int32 NewMaxSecondaryClipAmmo)
{
	int32 OldMaxSecondaryClipAmmo = MaxSecondaryClipAmmo;
	MaxSecondaryClipAmmo = NewMaxSecondaryClipAmmo;
	OnMaxSecondaryClipAmmoChanged.Broadcast(OldMaxSecondaryClipAmmo, MaxSecondaryClipAmmo);
}

// 获取主武器HUD准星类
TSubclassOf<UGSHUDReticle> AGSWeapon::GetPrimaryHUDReticleClass() const
{
	return PrimaryHUDReticleClass;
}

// 检查武器是否有无限弹药
bool AGSWeapon::HasInfiniteAmmo() const
{
	return bInfiniteAmmo;
}

// 获取第一人称装备动画蒙太奇
UAnimMontage* AGSWeapon::GetEquip1PMontage() const
{
	return Equip1PMontage;
}

// 获取第三人称装备动画蒙太奇
UAnimMontage* AGSWeapon::GetEquip3PMontage() const
{
	return Equip3PMontage;
}

// 获取拾取音效
USoundCue* AGSWeapon::GetPickupSound() const
{
	return PickupSound;
}

// 获取默认状态文本
FText AGSWeapon::GetDefaultStatusText() const
{
	return DefaultStatusText;
}

// 获取或创建线追踪目标Actor
AGSGATA_LineTrace* AGSWeapon::GetLineTraceTargetActor()
{
	if (LineTraceTargetActor)
	{
		return LineTraceTargetActor;
	}

	// 如果不存在则创建一个新的线追踪Actor
	LineTraceTargetActor = GetWorld()->SpawnActor<AGSGATA_LineTrace>();
	LineTraceTargetActor->SetOwner(this);
	return LineTraceTargetActor;
}

// 获取或创建球形追踪目标Actor
AGSGATA_SphereTrace* AGSWeapon::GetSphereTraceTargetActor()
{
	if (SphereTraceTargetActor)
	{
		return SphereTraceTargetActor;
	}

	// 如果不存在则创建一个新的球形追踪Actor
	SphereTraceTargetActor = GetWorld()->SpawnActor<AGSGATA_SphereTrace>();
	SphereTraceTargetActor->SetOwner(this);
	return SphereTraceTargetActor;
}

// 武器开始播放时的初始化
void AGSWeapon::BeginPlay()
{
	// 重置武器到默认状态
	ResetWeapon();

	// 如果没有所有者且设置了生成时启用碰撞，则启用碰撞（处于拾取模式）
	if (!OwningCharacter && bSpawnWithCollision)
	{
		// 生成到世界中但没有所有者，启用碰撞因为我们处于拾取模式
		CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	Super::BeginPlay();
}

// 武器结束播放时的清理
void AGSWeapon::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	// 销毁线追踪Actor
	if (LineTraceTargetActor)
	{
		LineTraceTargetActor->Destroy();
	}

	// 销毁球形追踪Actor
	if (SphereTraceTargetActor)
	{
		SphereTraceTargetActor->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}

// 处理角色触碰拾取武器的逻辑
void AGSWeapon::PickUpOnTouch(AGSHeroCharacter* InCharacter)
{
	// 检查角色是否有效、是否存活、是否有能力系统组件，以及是否有禁止拾取的标签
	if (!InCharacter || !InCharacter->IsAlive() || !InCharacter->GetAbilitySystemComponent() || InCharacter->GetAbilitySystemComponent()->HasAnyMatchingGameplayTags(RestrictedPickupTags))
	{
		return;
	}

	// 尝试将武器添加到角色的物品栏，如果成功且角色在第一人称视角，则调整武器显示
	if (InCharacter->AddWeaponToInventory(this, true) && OwningCharacter->IsInFirstPersonPerspective())
	{
		WeaponMesh3P->CastShadow = false;
		WeaponMesh3P->SetVisibility(true, true);
		WeaponMesh3P->SetVisibility(false, true);
	}
}

// 主弹药数量复制到客户端后的回调
void AGSWeapon::OnRep_PrimaryClipAmmo(int32 OldPrimaryClipAmmo)
{
	OnPrimaryClipAmmoChanged.Broadcast(OldPrimaryClipAmmo, PrimaryClipAmmo);
}

// 主弹药夹最大容量复制到客户端后的回调
void AGSWeapon::OnRep_MaxPrimaryClipAmmo(int32 OldMaxPrimaryClipAmmo)
{
	OnMaxPrimaryClipAmmoChanged.Broadcast(OldMaxPrimaryClipAmmo, MaxPrimaryClipAmmo);
}

// 副弹药数量复制到客户端后的回调
void AGSWeapon::OnRep_SecondaryClipAmmo(int32 OldSecondaryClipAmmo)
{
	OnSecondaryClipAmmoChanged.Broadcast(OldSecondaryClipAmmo, SecondaryClipAmmo);
}

// 副弹药夹最大容量复制到客户端后的回调
void AGSWeapon::OnRep_MaxSecondaryClipAmmo(int32 OldMaxSecondaryClipAmmo)
{
	OnMaxSecondaryClipAmmoChanged.Broadcast(OldMaxSecondaryClipAmmo, MaxSecondaryClipAmmo);
}