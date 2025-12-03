// Copyright Epic Games, Inc. All Rights Reserved.

#include "CustomTestEditor.h"
#include "GamePlayBaseCustomization.h"

#define LOCTEXT_NAMESPACE "FCustomTestEditorModule"

void FCustomTestEditorModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	FPropertyEditorModule& PropertyMoudle = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

	// 注册自定义结构体编辑器 将结构体名称和对应的定制类关联起来
	PropertyMoudle.RegisterCustomPropertyTypeLayout("CustomEditObject", FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FCustomEditObjectCustomization::MakeInstance));
	PropertyMoudle.NotifyCustomizationModuleChanged(); // zfd 代码中只在 shutdown 中调用了一次这个函数，这里为什么还要调用一次？
}

void FCustomTestEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
	FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.UnregisterCustomPropertyTypeLayout("CustomEditObject");
	PropertyModule.NotifyCustomizationModuleChanged();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCustomTestEditorModule, CustomTestEditor)