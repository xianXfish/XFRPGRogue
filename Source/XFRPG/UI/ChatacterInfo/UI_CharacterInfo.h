#pragma once

#include "CoreMinimal.h"
#include "UI_Base.h"

#include "UI_CharacterInfo.generated.h"

class UTextBlock;


/**
 *
 */
UCLASS()
class XFRPG_API UUI_CharacterInfo : public UUI_Base
{
	GENERATED_BODY()

	//meta = (BindWidget)表示 UI初始化时自动将该属性绑定到UMG中同名的TextBlock控件
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Health;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Mana;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Stamina;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Attack;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Defense;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Exp;

protected:

	virtual void NativeConstruct() override;
	virtual void NativeDestruct()  override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;


};
