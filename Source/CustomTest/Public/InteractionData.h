#pragma once
#include "CoreMinimal.h"

#include "UObject/NoExportTypes.h"
#include "InteractionData.generated.h"

/**
 * 配置数据
 */
USTRUCT(BlueprintType)
struct CUSTOMTEST_API FCustomEditObject
{
	GENERATED_BODY()

public:

	// 自定义参数
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite)
	TSoftClassPtr<UObject> EditClassType;

	UPROPERTY(SaveGame, BlueprintReadWrite, EditAnywhere)
	TMap<FString, FString> CustomData;
};

USTRUCT(BlueprintType, Blueprintable)
struct CUSTOMTEST_API FInteractionData : public FTableRowBase
{
	GENERATED_USTRUCT_BODY()
public:
	// 交互脚本
	UPROPERTY(SaveGame, BlueprintReadWrite, EditAnywhere, meta = (FilterClass = "/Script/CustomTest.InteractionBase"))
	FCustomEditObject Interaction;
};