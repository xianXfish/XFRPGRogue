// Fill out your copyright notice in the Description page of Project Settings.

#include "UI_ICONDragDrog.h"
#include "Components/Image.h"

void UUI_ICONDragDrog::DrawICON(UTexture2D* InICON)
{
	//将输入的纹理资源InICON设置为ICON对象的画刷纹理。
	ICON->SetBrushFromTexture(InICON);
}

