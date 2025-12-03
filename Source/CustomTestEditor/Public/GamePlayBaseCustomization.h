// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "IPropertyTypeCustomization.h"

class CUSTOMTESTEDITOR_API FCustomEditObjectCustomization : public IPropertyTypeCustomization
{
public:
	/** Makes a new instance of this detail layout class for a specific detail view requesting it */
	// 静态函数，创建该类的实例
	// 一定要有这一步吗
	static TSharedRef<IPropertyTypeCustomization> MakeInstance()
	{
		return MakeShareable(new FCustomEditObjectCustomization());
	}

	// 析构函数
	~FCustomEditObjectCustomization();

	void OnEditObjectChanged();
	void OnEditObjectPorpertyChanged(const FPropertyChangedEvent& PropertyChangedEvent);
	void BulidObjectProperty();

	void SetSelectedClass(UClass* InClass);

	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructPropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& CustomizationUtils);
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructPropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& CustomizationUtils);

protected:
	bool bisContainer = false;
	bool bOnlyShowClass = false;

	// 过滤的Class
	TWeakObjectPtr<UClass> FilterClass;
	// 选择的Class
	TWeakObjectPtr<UClass> SelectedClass;
	// 编辑的Class的Object
	TWeakObjectPtr<UObject> ClassEditObject;

	TSharedPtr<IPropertyHandle> PropertyHandle;
	TSharedPtr<IPropertyHandle> EditObjectHandle;

	// 编辑面板
	TSharedPtr<class IDetailsView> DetailsView;

	// Class 选择面板
	TSharedPtr<class SClassPropertyEntryBox> ClassPropertyEntryBox;
};