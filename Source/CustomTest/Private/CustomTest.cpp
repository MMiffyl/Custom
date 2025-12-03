// Copyright Epic Games, Inc. All Rights Reserved.

#include "CustomTest.h"

#define LOCTEXT_NAMESPACE "FCustomTestModule"

void FCustomTestModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	// 模块启动时的初始化代码
	UE_LOG(LogTemp, Log, TEXT("CustomTest module started"));
}

void FCustomTestModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
	// 模块关闭时的清理代码
	UE_LOG(LogTemp, Log, TEXT("CustomTest module shutdown"));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FCustomTestModule, CustomTest)