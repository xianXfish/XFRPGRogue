#include "UI_CharacterInfo.h"


#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGCharacterBase.h"
#include "XFRPGCharacterArrtibuteSet.h"

#include "Components\TextBlock.h"

void UUI_CharacterInfo::NativeConstruct()
{
    Super::NativeConstruct();
}

void UUI_CharacterInfo::NativeDestruct()
{
   Super::NativeDestruct();
}

void UUI_CharacterInfo::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

	// 更新UI显示：从角色属性集中获取各项属性值并格式化显示
if (AXFRPGCharacterBase* InCharacter = UI_GetXFRPGCharacterBase())
{
	// 获取技能系统component
	if (UXFRPGAbilitySystemComponent* InASC = InCharacter->GetXFRPGAbilitySystemComponent())
	{
		// 获取CharacterArrtibuteSet属性
		if (const UXFRPGCharacterArrtibuteSet* InAttribute =Cast<UXFRPGCharacterArrtibuteSet>(InASC->GetAttributeSet(UXFRPGCharacterArrtibuteSet::StaticClass())))
		{
			// 更新生命值UI，显示格式为"当前生命值/最大生命值"
			if (Health)
			{
				//获取asc中当前生命值
				float  HealthNum = InAttribute->GetHealth();
				float  MaxHealthNum = InAttribute->GetMaxHealth();
				//去除小数点
				FString HealthString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(HealthNum));
				FString MaxHealthString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(MaxHealthNum));

				Health->SetText(FText::FromString(HealthString + "/" + MaxHealthString));
			}


			// 更新法力值UI，显示格式为"当前法力值/最大法力值"
			if (Mana)
			{
				//太奢侈了,产生很多匿名对象的拷贝
				float  ManaNum = InAttribute->GetMana();
				float  MaxManaNum = InAttribute->GetMaxMana();
				FString ManaString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(ManaNum));
				FString MaxManaString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(MaxManaNum));

				Mana->SetText(FText::FromString(ManaString + "/" + MaxManaString));
			}

			// 更新体力值UI，显示格式为"当前体力值/最大体力值"
			if (Stamina)
			{
				//太奢侈了,产生很多匿名对象的拷贝
				float  StaminaNum = InAttribute->GetStamina();
				float  MaxStaminaNum = InAttribute->GetMaxStamina();
				FString StaminaString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(StaminaNum));
				FString MaxStaminaString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(MaxStaminaNum));

				Stamina->SetText(FText::FromString(StaminaString + "/" + MaxStaminaString));
			}

			// 更新攻击力UI
			if (Attack)
			{
				//太奢侈了,产生很多匿名对象的拷贝
				float  AttackNum = InAttribute->GetAttack();

				FString AttackString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(AttackNum));

				Attack->SetText(FText::FromString(AttackString));
			}


			// 更新防御力UI
			if (Defense)
			{
				//太奢侈了,产生很多匿名对象的拷贝
				float  DefenseNum = InAttribute->GetDefense();

				FString DefenseString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(DefenseNum));

				Defense->SetText(FText::FromString(DefenseString));
			}

			// 更新经验值UI，显示格式为"当前经验值/升级所需经验值"
			if (Exp)
			{
				
				float  ExpNum = InAttribute->GetExp();
				float  MaxExpNum = InAttribute->GetMaxExp();
				//除去小数点
				/*FString  ExpString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(ExpNum));
				FString MaxExpString = FString::Printf(TEXT("%s"), *FString::SanitizeFloat(MaxExpNum));

				Exp->SetText(FText::FromString(ExpString + "/" + MaxExpString));*/
				Exp->SetText(FText::FromString(FString::SanitizeFloat(ExpNum) + TEXT("/") + FString::SanitizeFloat(MaxExpNum)));

			}





		}
	}
}


}
