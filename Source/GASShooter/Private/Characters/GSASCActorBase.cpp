// Copyright 2024 Dan Kestranek.

#include "Characters/GSASCActorBase.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"

// Sets default values
// 构造函数：初始化AGSASCActorBase类的默认属性
AGSASCActorBase::AGSASCActorBase()
{
	// 禁用Actor的Tick更新
	PrimaryActorTick.bCanEverTick = false;
	// 启用该Actor的网络复制功能
	bReplicates = true;

	// 创建能力系统组件，并将其设置为显式复制
	AbilitySystemComponent = CreateDefaultSubobject<UGSAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);

	// 设置复制模式为Minimal：意味着GameplayEffect不会复制给任何客户端
	// 只有GameplayTags和Attributes会复制给客户端，这样可以优化网络性能
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
}

// 获取能力系统组件的实现
// 返回值：指向该Actor能力系统组件的指针
UAbilitySystemComponent* AGSASCActorBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

// Called when the game starts or when spawned
// 当游戏开始或Actor被生成时调用
void AGSASCActorBase::BeginPlay()
{
	// 调用父类的BeginPlay方法
	Super::BeginPlay();
	
	// 初始化能力系统组件的Actor信息，设置所有者和Avatar为当前Actor
	// 这是GAS（Gameplay Ability System）中非常重要的一步，必须在使用能力系统前完成
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
}