// Copyright 2024 Dan Kestranek.

#include "Characters/GSCharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilitySystemGlobals.h"
#include "Characters/GSCharacterBase.h"
#include "GameplayTagContainer.h"

// 构造函数：初始化UGSCharacterMovementComponent的默认属性
UGSCharacterMovementComponent::UGSCharacterMovementComponent()
{
	// 设置冲刺速度倍率
	SprintSpeedMultiplier = 1.4f;
	// 设置瞄准状态下的速度倍率
	ADSSpeedMultiplier = 0.8f;
	// 设置被击倒状态下的速度倍率
	KnockedDownSpeedMultiplier = 0.4f;

	// 请求游戏标签，用于标识各种状态
	KnockedDownTag = FGameplayTag::RequestGameplayTag("State.KnockedDown");	// 被击倒状态标签
	InteractingTag = FGameplayTag::RequestGameplayTag("State.Interacting");	// 交互状态标签
	InteractingRemovalTag = FGameplayTag::RequestGameplayTag("State.InteractingRemoval");	// 交互移除标签
}

// 重写GetMaxSpeed方法，根据角色状态返回不同的最大移动速度
float UGSCharacterMovementComponent::GetMaxSpeed() const
{
	// 获取拥有该移动组件的角色（转换为AGSCharacterBase类型）
	AGSCharacterBase* Owner = Cast<AGSCharacterBase>(GetOwner());
	if (!Owner)
	{
		// 如果没有所有者，记录错误并调用父类方法
		UE_LOG(LogTemp, Error, TEXT("%s() No Owner"), *FString(__FUNCTION__));
		return Super::GetMaxSpeed();
	}

	// 如果角色不处于存活状态，返回0（无法移动）
	if (!Owner->IsAlive())
	{
		return 0.0f;
	}

	// 在交互或被交互（如被复活）时，不允许移动
	if (Owner->GetAbilitySystemComponent() && Owner->GetAbilitySystemComponent()->GetTagCount(InteractingTag)
		> Owner->GetAbilitySystemComponent()->GetTagCount(InteractingRemovalTag))
	{
		return 0.0f;
	}

	// 如果角色处于被击倒状态，应用被击倒状态的速度倍率
	if (Owner->GetAbilitySystemComponent() && Owner->GetAbilitySystemComponent()->HasMatchingGameplayTag(KnockedDownTag))
	{
		return Owner->GetMoveSpeed() * KnockedDownSpeedMultiplier;
	}

	// 如果请求冲刺，应用冲刺速度倍率
	if (RequestToStartSprinting)
	{
		return Owner->GetMoveSpeed() * SprintSpeedMultiplier;
	}

	// 如果请求瞄准，应用瞄准状态的速度倍率
	if (RequestToStartADS)
	{
		return Owner->GetMoveSpeed() * ADSSpeedMultiplier;
	}

	// 默认返回角色的基础移动速度
	return Owner->GetMoveSpeed();
}

// 从压缩标志更新移动组件状态（用于网络同步）
void UGSCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	// 调用父类方法
	Super::UpdateFromCompressedFlags(Flags);

	// Flags参数包含存储在保存移动中的压缩输入标志
	// UpdateFromCompressedFlags简单地将标志从保存的移动复制到移动组件中
	// 基本上它只是将移动组件重置为移动发生时的状态，以便从那里模拟
	RequestToStartSprinting = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;

	RequestToStartADS = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

// 获取客户端的网络预测数据（用于优化网络移动同步）
FNetworkPredictionData_Client* UGSCharacterMovementComponent::GetPredictionData_Client() const
{
	// 确保PawnOwner不为空
	check(PawnOwner != NULL);

	// 如果客户端预测数据不存在，则创建新的
	if (!ClientPredictionData)
	{
		UGSCharacterMovementComponent* MutableThis = const_cast<UGSCharacterMovementComponent*>(this);

		// 创建自定义的网络预测数据
		MutableThis->ClientPredictionData = new FGSNetworkPredictionData_Client(*this);
		// 设置最大平滑网络更新距离
		MutableThis->ClientPredictionData->MaxSmoothNetUpdateDist = 92.f;
		// 设置无平滑网络更新距离（超过此距离直接跳跃，不进行平滑过渡）
		MutableThis->ClientPredictionData->NoSmoothNetUpdateDist = 140.f;
	}

	return ClientPredictionData;
}

// 开始冲刺
void UGSCharacterMovementComponent::StartSprinting()
{
	RequestToStartSprinting = true;
}

// 停止冲刺
void UGSCharacterMovementComponent::StopSprinting()
{
	RequestToStartSprinting = false;
}

// 开始瞄准（ADS：Aim Down Sights）
void UGSCharacterMovementComponent::StartAimDownSights()
{
	RequestToStartADS = true;
}

// 停止瞄准
void UGSCharacterMovementComponent::StopAimDownSights()
{
	RequestToStartADS = false;
}

// FGSSavedMove嵌套类方法：清除保存的移动数据
void UGSCharacterMovementComponent::FGSSavedMove::Clear()
{
	Super::Clear();

	// 重置保存的冲刺和瞄准请求状态
	SavedRequestToStartSprinting = false;
	SavedRequestToStartADS = false;
}

// FGSSavedMove嵌套类方法：获取压缩标志，用于网络传输
uint8 UGSCharacterMovementComponent::FGSSavedMove::GetCompressedFlags() const
{
	uint8 Result = Super::GetCompressedFlags();

	// 如果保存的移动中有冲刺请求，则设置自定义标志0
	if (SavedRequestToStartSprinting)
	{
		Result |= FLAG_Custom_0;
	}

	// 如果保存的移动中有瞄准请求，则设置自定义标志1
	if (SavedRequestToStartADS)
	{
		Result |= FLAG_Custom_1;
	}

	return Result;
}

// FGSSavedMove嵌套类方法：确定当前移动是否可以与新移动组合
bool UGSCharacterMovementComponent::FGSSavedMove::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
	// 设置哪些移动可以组合在一起，这取决于使用的位标志
	// 如果冲刺状态不同，则不能组合
	if (SavedRequestToStartSprinting != ((FGSSavedMove*)NewMove.Get())->SavedRequestToStartSprinting)
	{
		return false;
	}

	// 如果瞄准状态不同，则不能组合
	if (SavedRequestToStartADS != ((FGSSavedMove*)NewMove.Get())->SavedRequestToStartADS)
	{
		return false;
	}

	// 调用父类方法检查其他条件
	return Super::CanCombineWith(NewMove, Character, MaxDelta);
}

// FGSSavedMove嵌套类方法：设置移动参数
void UGSCharacterMovementComponent::FGSSavedMove::SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);

	// 获取角色的移动组件并保存其冲刺和瞄准状态
	UGSCharacterMovementComponent* CharacterMovement = Cast<UGSCharacterMovementComponent>(Character->GetCharacterMovement());
	if (CharacterMovement)
	{
		SavedRequestToStartSprinting = CharacterMovement->RequestToStartSprinting;
		SavedRequestToStartADS = CharacterMovement->RequestToStartADS;
	}
}

// FGSSavedMove嵌套类方法：为回放准备移动数据
void UGSCharacterMovementComponent::FGSSavedMove::PrepMoveFor(ACharacter* Character)
{
	Super::PrepMoveFor(Character);

	UGSCharacterMovementComponent* CharacterMovement = Cast<UGSCharacterMovementComponent>(Character->GetCharacterMovement());
	if (CharacterMovement)
	{
		// 此处留空，可能在未来版本中用于准备移动数据
	}
}

// FGSNetworkPredictionData_Client嵌套类构造函数
UGSCharacterMovementComponent::FGSNetworkPredictionData_Client::FGSNetworkPredictionData_Client(const UCharacterMovementComponent& ClientMovement)
	: Super(ClientMovement)
{
}

// FGSNetworkPredictionData_Client嵌套类方法：分配新的保存移动对象
FSavedMovePtr UGSCharacterMovementComponent::FGSNetworkPredictionData_Client::AllocateNewMove()
{
	// 创建并返回新的自定义保存移动对象
	return FSavedMovePtr(new FGSSavedMove());
}