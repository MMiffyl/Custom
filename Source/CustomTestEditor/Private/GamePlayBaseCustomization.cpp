#include "GamePlayBaseCustomization.h"
#include "DetailWidgetRow.h"
#include "PropertyCustomizationHelpers.h"
#include "InteractionData.h"
#include "IDetailChildrenBuilder.h"

#define LOCTEXT_NAMESPACE "GamePlayBaseCustomization"

FCustomEditObjectCustomization::~FCustomEditObjectCustomization()
{
}

void FCustomEditObjectCustomization::OnEditObjectChanged()
{
	if (PropertyHandle.IsValid())
	{
		if (SelectedClass.IsValid())
		{
			ClassEditObject = NewObject<UObject>(GetTransientPackage(), SelectedClass.Get());
			DetailsView->SetObject(ClassEditObject.Get(), true);
		}
		else
		{
			DetailsView->SetObject(nullptr, true);
		}

		// 清空属性
		auto CustomDataHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FCustomEditObject, CustomData));
		CustomDataHandle->AsMap()->Empty();
	}
}

void FCustomEditObjectCustomization::OnEditObjectPorpertyChanged(const FPropertyChangedEvent& PropertyChangedEvent)
{
	auto CustomDataHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FCustomEditObject, CustomData));

	auto CDO = ClassEditObject->GetClass()->GetDefaultObject();

	// 获取Map的地址
	void* CustomDataAddress = nullptr;
	FPropertyAccess::Result Result = CustomDataHandle->GetValueData(CustomDataAddress);
	FMapProperty* CustomDataProperty = CastField<FMapProperty>(CustomDataHandle->GetProperty());
	if (CustomDataProperty && Result == FPropertyAccess::Success)
	{
		// 获取默认值
		void* DefaultValue = PropertyChangedEvent.MemberProperty->ContainerPtrToValuePtr<void>(CDO);

		// 获取当前属性的值
		void* PropertyAddress = PropertyChangedEvent.MemberProperty->ContainerPtrToValuePtr<void>(ClassEditObject.Get());
		FString StringValue;
		PropertyChangedEvent.MemberProperty->ExportTextItem_Direct(StringValue, PropertyAddress, DefaultValue, nullptr, PPF_None);

		// 获取Map中Key映射的Value的地址
		FString PropertyName = PropertyChangedEvent.MemberProperty->GetName();
		FScriptMapHelper MapHelper(CustomDataProperty, CustomDataAddress);
		void* FoundValuePtr = MapHelper.FindOrAdd(&PropertyName);
		if (FoundValuePtr)
		{
			// 给已找到的赋值
			MapHelper.ValueProp->ImportText_Direct(*StringValue, FoundValuePtr, ClassEditObject.Get(), PPF_None);
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("OnEditObjectPorpertyChanged %s"), *PropertyChangedEvent.MemberProperty->GetName());
}

FAssetData GetAssetDataFromClass(const UClass* Class)
{
	if (IsValid(Class))
	{
		auto AssetData = FAssetData(Class, true);
		if (auto Object = AssetData.GetAsset())
		{
			UE_LOG(LogTemp, Log, TEXT("Object Name %s"), *Object->GetName());
		}

		return AssetData;
	}

	return FAssetData();
}

void FCustomEditObjectCustomization::BulidObjectProperty()
{
	if (!ClassEditObject.IsValid())
	{
		return;
	}

	// 在 FObjectData 结构中查找 CustomData 相关信息（CustomData是一个TMap）
	auto CustomDataHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FCustomEditObject, CustomData));
	if (SelectedClass.IsValid() && CustomDataHandle.IsValid())
	{
		// 遍历带有反射信息的成员变量
		for (TFieldIterator<FProperty> It(SelectedClass.Get()); It; ++It)
		{
			const FString* Category = It->FindMetaData(TEXT("Category"));
			if (Category && Category->Equals("Config"))
			{
				FString PropertyName = It->GetName();

				// 当前的属性Map地址
				void* CustomDataAddress = nullptr;
				auto Result = CustomDataHandle->GetValueData(CustomDataAddress);
				FMapProperty* CustomDataProperty = CastField<FMapProperty>(CustomDataHandle->GetProperty());
				if (CustomDataProperty && Result == FPropertyAccess::Success)
				{
					// 获取Map中Key映射的Value的地址
					FScriptMapHelper MapHelper(CustomDataProperty, CustomDataAddress);
					FString* FoundValuePtr = (FString*)MapHelper.FindValueFromHash(&PropertyName);
					if (FoundValuePtr)
					{
						// 导入数据
						void* PropertyAddress = It->ContainerPtrToValuePtr<void>(ClassEditObject.Get());
						It->ImportText_Direct(**FoundValuePtr, PropertyAddress, ClassEditObject.Get(), PPF_None);
					}
				}
			}
		}
	}
}
void FCustomEditObjectCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> StructPropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
	PropertyHandle = StructPropertyHandle;

	const bool bDisplayResetToDefault = false;
	const FText DisplayNameOverride = FText::GetEmpty();
	const FText DisplayToolTipOverride = FText::GetEmpty();

	FString FilterClassPath;

	// 先看看上一级的Property是不是容器
	TSharedPtr<IPropertyHandle> ParentPropertyHandle = PropertyHandle->GetParentHandle();
	if (auto Property = ParentPropertyHandle->GetProperty())
	{
		bisContainer = Property->IsA(FArrayProperty::StaticClass()) || Property->IsA(FMapProperty::StaticClass()) || Property->IsA(FSetProperty::StaticClass());
		bOnlyShowClass = Property->HasMetaData(TEXT("OnlyShowClass"));
		FilterClassPath = Property->GetMetaData(TEXT("FilterClass"));
	}

	if (!bisContainer)
	{
		bOnlyShowClass = PropertyHandle->GetProperty()->HasMetaData(TEXT("OnlyShowClass"));
		FilterClassPath = PropertyHandle->GetProperty()->GetMetaData(TEXT("FilterClass"));
	}

	FilterClass = LoadClass<UObject>(nullptr, *FilterClassPath);

	HeaderRow
		.NameContent()
		[
			PropertyHandle->CreatePropertyNameWidget(DisplayNameOverride, DisplayToolTipOverride, bDisplayResetToDefault)
		];

	EditObjectHandle = PropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FCustomEditObject, EditClassType));

	FString ClassPath;
	// 从属性中读取存储的类路径
	if (EditObjectHandle->GetPerObjectValue(0, ClassPath) == FPropertyAccess::Result::Success)
	{
		SelectedClass = LoadClass<UObject>(nullptr, *ClassPath);
	}

	SAssignNew(ClassPropertyEntryBox, SClassPropertyEntryBox)
		.MetaClass(FilterClass.IsValid() ? FilterClass.Get() : UObject::StaticClass())
		.SelectedClass_Lambda([this]()
			{
				return SelectedClass.Get();
			})
		.OnSetClass_Lambda([this](const UClass* InSelectedClass)
			{
				SelectedClass = const_cast<UClass*>(InSelectedClass);
				EditObjectHandle->SetValue(InSelectedClass);
			});

	// 只显示 Class
	if (bOnlyShowClass)
	{
		HeaderRow
			.ValueContent()
			.HAlign(HAlign_Fill)
			[
				SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					[
						ClassPropertyEntryBox.ToSharedRef()
					]
					+ SHorizontalBox::Slot()
					[
						PropertyCustomizationHelpers::MakeBrowseButton(FSimpleDelegate::CreateLambda([this]()
							{
								GEditor->SyncBrowserToObject(GetAssetDataFromClass(this->SelectedClass.Get()));
							}))
					]
			];
	}


}

void FCustomEditObjectCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> StructPropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils)
{
	if (bOnlyShowClass)
	{
		return;
	}

	// 编辑回调
	EditObjectHandle->SetOnPropertyValueChanged(FSimpleDelegate::CreateRaw(this, &FCustomEditObjectCustomization::OnEditObjectChanged));

	ChildBuilder.AddCustomRow(FText::GetEmpty())
		.NameContent()
		[
			SNew(STextBlock)
				.Text(FText::FromString(TEXT("EditClassType")))
				.TextStyle(FAppStyle::Get(), "SmallText")
		]
		.ValueContent()
		.HAlign(HAlign_Fill)
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				[
					ClassPropertyEntryBox.ToSharedRef()
				]
				+ SHorizontalBox::Slot()
				.HAlign(HAlign_Left)
				[
					PropertyCustomizationHelpers::MakeBrowseButton(FSimpleDelegate::CreateLambda([this]()
						{
							GEditor->SyncBrowserToObject(GetAssetDataFromClass(this->SelectedClass.Get()));
						}))
				]
		];


	// 创建属性编辑器
	FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

	FDetailsViewArgs DetailsViewArgs;
	DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	DetailsViewArgs.bAllowSearch = false;
	DetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);

	// 设置属性可见性，分组在 Config 的才可以编辑
	DetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([this](const FPropertyAndParent& PropertyAndParent)
		{
			const auto& Property = PropertyAndParent.Property;
			auto Object = PropertyAndParent.Objects.Num() ? PropertyAndParent.Objects[0].Get() : nullptr;
			if (Object == ClassEditObject.Get() && PropertyAndParent.ParentProperties.Num() == 0)
			{
				return Property.GetMetaData(TEXT("Category")) == TEXT("Config");
			}

			return true;
		}));

	// 绑定属性改变回调
	DetailsView->OnFinishedChangingProperties().AddRaw(this, &FCustomEditObjectCustomization::OnEditObjectPorpertyChanged);

	ChildBuilder.AddCustomRow(LOCTEXT("EditClassType", "EditClassType"))
		.NameContent()
		[
			SNew(STextBlock)
				.Text(FText::FromString("Edit Object Config Value"))
				.TextStyle(FAppStyle::Get(), "SmallText")
		]
		.ValueContent()
		.MinDesiredWidth(2000.f)
		[
			DetailsView.ToSharedRef()
		];

	if (SelectedClass.IsValid())
	{
		ClassEditObject = NewObject<UObject>(GetTransientPackage(), SelectedClass.Get());

		// 重建属性
		BulidObjectProperty();
		// 设置编辑对象
		DetailsView->SetObject(ClassEditObject.Get(), true);
	}

	// 自定义数据仅查看
	TSharedPtr<IPropertyHandle> CustomDataHandle = StructPropertyHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FCustomEditObject, CustomData));
	ChildBuilder.AddProperty(CustomDataHandle.ToSharedRef()).IsEnabled(false);
}