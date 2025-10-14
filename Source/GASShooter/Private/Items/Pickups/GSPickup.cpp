// Copyright 2024 Dan Kestranek.


#include "Items/Pickups/GSPickup.h"
#include "AbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "Characters/GSCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "GASShooter/GASShooter.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"

// Sets default values
// 构造函数：初始化AGSPickup类的默认属性
AGSPickup::AGSPickup()
{
	// 禁用Actor的Tick更新
	PrimaryActorTick.bCanEverTick = false;
	// 启用网络复制
	bReplicates = true;
	// 初始状态为激活（可拾取）
	bIsActive = true;
	// 设置为可重生
	bCanRespawn = true;
	// 设置重生时间为5秒
	RespawnTime = 5.0f;

	// 创建碰撞组件
	CollisionComp = CreateDefaultSubobject<UCapsuleComponent>(FName("CollisionComp"));
	// 初始化胶囊碰撞体的大小
	CollisionComp->InitCapsuleSize(40.0f, 50.0f);
	// 设置碰撞对象类型为拾取物
	CollisionComp->SetCollisionObjectType(COLLISION_PICKUP);
	// 设置碰撞为查询模式（仅用于检测，不进行物理模拟）
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// 默认忽略所有碰撞通道
	CollisionComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	// 但对Pawn（角色）通道设置为重叠响应
	CollisionComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	// 将碰撞组件设置为根组件
	RootComponent = CollisionComp;

	// 添加限制拾取的游戏状态标签
	// 死亡状态的角色无法拾取
	RestrictedPickupTags.AddTag(FGameplayTag::RequestGameplayTag("State.Dead"));
	// 被击倒状态的角色无法拾取
	RestrictedPickupTags.AddTag(FGameplayTag::RequestGameplayTag("State.KnockedDown"));
}

// 设置需要网络复制的属性
void AGSPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 复制bIsActive属性（控制物品是否可拾取）
	DOREPLIFETIME(AGSPickup, bIsActive);
	// 复制PickedUpBy属性（记录谁拾取了物品）
	DOREPLIFETIME(AGSPickup, PickedUpBy);
}

// 当Actor开始与其他Actor重叠时调用
void AGSPickup::NotifyActorBeginOverlap(AActor* Other)
{
	// 仅在服务器端处理重叠逻辑，防止客户端预测导致的问题
	if (GetLocalRole() == ROLE_Authority && Other && Other != this)
	{
		// 尝试将重叠的Actor转换为AGSCharacterBase类型，并调用拾取函数
		PickupOnTouch(Cast<AGSCharacterBase>(Other));
	}
}

// 检查物品是否可以被角色拾取
bool AGSPickup::CanBePickedUp(AGSCharacterBase* TestCharacter) const
{
	// 条件：物品处于激活状态，角色有效，角色存活，物品自身有效，
	// 角色没有限制拾取的标签，并且蓝图中的K2_CanBePickedUp也返回true
	return bIsActive && TestCharacter && TestCharacter->IsAlive() && IsValid(this) 
		&& !TestCharacter->GetAbilitySystemComponent()->HasAnyMatchingGameplayTags(RestrictedPickupTags) 
		&& K2_CanBePickedUp(TestCharacter);
}

// 蓝图可重写的CanBePickedUp函数的默认实现
bool AGSPickup::K2_CanBePickedUp_Implementation(AGSCharacterBase* TestCharacter) const
{
	// 默认返回true，可在蓝图中重写以添加自定义拾取条件
	return true;
}

// 处理角色触碰物品时的拾取逻辑
void AGSPickup::PickupOnTouch(AGSCharacterBase* Pawn)
{
	// 首先检查是否可以被拾取
	if (CanBePickedUp(Pawn))
	{
		// 将拾取物品的效果应用给角色
		GivePickupTo(Pawn);
		// 记录拾取者
		PickedUpBy = Pawn;
		// 将物品设置为非激活状态
		bIsActive = false;
		// 调用拾取后的回调函数
		OnPickedUp();

		// 如果物品可以重生且重生时间大于0
		if (bCanRespawn && RespawnTime > 0.0f)
		{
			// 设置定时器，在指定时间后重生物品
			GetWorldTimerManager().SetTimer(TimerHandle_RespawnPickup, this, &AGSPickup::RespawnPickup, RespawnTime, false);
		}
		else
		{
			// 否则直接销毁物品
			Destroy();
		}
	}
}

// 将拾取物品的能力和效果应用给角色
void AGSPickup::GivePickupTo(AGSCharacterBase* Pawn)
{
	// 获取角色的能力系统组件
	UAbilitySystemComponent* ASC = Pawn->GetAbilitySystemComponent();

	if (!ASC)
	{
		// 如果能力系统组件为空，记录错误并返回
		UE_LOG(LogTemp, Error, TEXT("%s Pawn's ASC is null."), *FString(__FUNCTION__));
		return;
	}

	// 遍历所有要授予的能力
	for (TSubclassOf<UGSGameplayAbility> AbilityClass : AbilityClasses)
	{
		if (!AbilityClass)
		{
			continue;
		}
		
		// 创建能力规格并立即激活一次
		FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(AbilityClass, 1, 
			static_cast<int32>(AbilityClass.GetDefaultObject()->AbilityInputID), this);
		ASC->GiveAbilityAndActivateOnce(AbilitySpec);
	}

	// 创建游戏效果上下文，并添加源对象（即此拾取物）
	FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	// 遍历所有要应用的游戏效果
	for (TSubclassOf<UGameplayEffect> EffectClass : EffectClasses)
	{
		if (!EffectClass)
		{
			continue;
		}

		// 创建游戏效果规格，并设置等级为角色当前等级
		FGameplayEffectSpecHandle NewHandle = ASC->MakeOutgoingSpec(EffectClass, 
			Pawn->GetCharacterLevel(), EffectContext);

		if (NewHandle.IsValid())
		{
			// 如果规格有效，则应用到角色自身
			ASC->ApplyGameplayEffectSpecToSelf(*NewHandle.Data.Get());
		}
	}
}

// 物品被拾取后的处理
void AGSPickup::OnPickedUp()
{
	// 调用蓝图可重写的K2_OnPickedUp函数
	K2_OnPickedUp();

	// 如果设置了拾取音效且拾取者有效
	if (PickupSound && PickedUpBy)
	{
		// 在拾取者的根组件上播放音效
		UGameplayStatics::SpawnSoundAttached(PickupSound, PickedUpBy->GetRootComponent());
	}
}

// 物品重生逻辑
void AGSPickup::RespawnPickup()
{
	// 重新激活物品
	bIsActive = true;
	// 清除拾取者记录
	PickedUpBy = NULL;
	// 调用重生后的回调函数
	OnRespawned();

	// 检查重生后是否有角色正好站在物品位置
	TSet<AActor*> OverlappingPawns;
	GetOverlappingActors(OverlappingPawns, AGSCharacterBase::StaticClass());

	// 对所有重叠的角色尝试进行拾取
	for (AActor* OverlappingPawn : OverlappingPawns)
	{
		PickupOnTouch(CastChecked<AGSCharacterBase>(OverlappingPawn));
	}
}

// 物品重生后的处理
void AGSPickup::OnRespawned()
{
	// 调用蓝图可重写的K2_OnRespawned函数
	K2_OnRespawned();
}

// bIsActive属性网络复制后的回调
void AGSPickup::OnRep_IsActive()
{
	// 根据bIsActive的值调用相应的回调函数
	if (bIsActive)
	{
		OnRespawned();
	}
	else
	{
		OnPickedUp();
	}
}
