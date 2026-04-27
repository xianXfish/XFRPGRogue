#pragma once


#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"

#include "XFRPGNumberPopComponent.generated.h"


class UObject;
struct FFrame;


/**
 * @brief 结构体用于定义数字弹出显示的请求信息
 * 
 * 该结构体包含了在世界中某个位置显示数字所需的所有信息，
 * 包括位置、样式标签、要显示的数值以及是否为暴击等属性。
 */
USTRUCT(BlueprintType)
struct FXFRPGNumberPopRequest
{
	GENERATED_BODY()

	// The world location to create the number pop at
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lyra|Number Pops")
	FVector WorldLocation;

	// Tags related to the source/cause of the number pop (for determining a style)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lyra|Number Pops")
	FGameplayTagContainer SourceTags;

	// Tags related to the target of the number pop (for determining a style)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lyra|Number Pops")
	FGameplayTagContainer TargetTags;

	// The number to display
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lyra|Number Pops")
	int32 NumberToDisplay = 0;

	// Whether the number is 'critical' or not (@TODO: move to a tag)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lyra|Number Pops")
	bool bIsCriticalDamage = false;

	/**
	 * @brief 构造函数，初始化世界位置为零向量
	 */
	FXFRPGNumberPopRequest()
		: WorldLocation(ForceInitToZero)
	{
	}

	// The numberColor to display
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lyra|Number Pops")
	FColor ColorToDisplay = FColor::Red;

};


/**
 * @brief 数字弹出显示组件的抽象基类
 * 
 * 该组件负责处理和显示游戏中的数字弹出效果，如伤害数值、治疗数值等。
 * 提供了添加数字弹出请求的接口方法。
 */
UCLASS(Abstract)
class UXFRPGNumberPopComponent : public UActorComponent
{
	GENERATED_BODY()


public:

	/**
	 * @brief 构造函数
	 * 
	 * @param ObjectInitializer 对象初始化器，用于组件的初始化配置
	 */
	UXFRPGNumberPopComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/**
	 * @brief 添加一个数字弹出请求到显示队列中
	 * 
	 * @param NewRequest 包含数字弹出显示信息的请求结构体
	 */
	UFUNCTION(BlueprintCallable, Category = Foo)
	virtual void AddNumberPop(const FXFRPGNumberPopRequest& NewRequest) {}


};

