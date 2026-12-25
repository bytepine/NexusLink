// Copyright byteyang. All Rights Reserved.

#include "Capabilities/Asset/UMG/NexusManageAssetUserWidgetCapability.h"
#include "NexusCapabilityRegistry.h"
#include "NexusMcpSchemaBuilder.h"
#include "Utils/NexusAssetUtils.h"
#include "Utils/NexusAssetEditorUtils.h"
#include "Utils/NexusArgs.h"
#include "Utils/NexusVersionCompat.h"
#include "Utils/NexusWidgetLayoutUtils.h"
#include "Utils/NexusWidgetTreeCompat.h"
#include "Utils/NexusWidgetAdvancedOps.h"
#include "Utils/NexusWidgetAnimationUtils.h"
#include "Utils/NexusPropertyUtils.h"
#include "Utils/NexusAssetEditUtils.h"
#include "Utils/NexusAssetStructureUtils.h"
#if WITH_EDITOR
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Animation/WidgetAnimation.h"
#include "Kismet2/BlueprintEditorUtils.h"
#if NX_UE_HAS_WIDGET_BLUEPRINT_OPERATIONS
#if NX_UE_HAS_WIDGET_BLUEPRINT_EDITOR_SUBSYSTEM
#include "WidgetBlueprintEditorSubsystem.h"
using FNexusWidgetBlueprintOperations = UWidgetBlueprintEditorSubsystem;
#else
#include "WidgetBlueprintOperationUtils.h"
using FNexusWidgetBlueprintOperations = FWidgetBlueprintOperationUtils;
#endif
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/UserWidget.h"
#include "Components/NamedSlotInterface.h"
#endif
#endif
#include "Components/Widget.h"
#include "Components/PanelWidget.h"
#include "Components/PanelSlot.h"
#include "NexusMcpTool.h"

void FNexusManageAssetUserWidgetCapability::BuildDefinition(FNexusCapabilityDefinition& Out) const
{
	Out.Name = TEXT("ManageAssetUserWidget");
	Out.bInjectCompile = true;
	Out.SearchAssetTypes = {TEXT("Widget")};
	Out.Description = TEXT("Batch edit WBP: widget tree/slots/props and animation tracks; EventGraph via ManageAssetBlueprint.");
	Out.InputSchema = [this]() -> TSharedPtr<FJsonObject>
	{
		TSharedPtr<FJsonObject> ItemSchema = FNexusSchema::Object()
		.Prop(TEXT("Action"),       FNexusSchema::Enum(TEXT("Widget operation"),
			{ TEXT("Add"), TEXT("Remove"), TEXT("SetSlot"), TEXT("SetProperty"),
			  TEXT("AddAnimation"), TEXT("RemoveAnimation"), TEXT("AddTrack"), TEXT("AddKey"),
			  TEXT("RemoveTrack"), TEXT("RemoveKey")
			  , TEXT("Move"), TEXT("Wrap"), TEXT("ReplaceWithTemplate"), TEXT("ReplaceWithChild"), TEXT("SetNamedSlotContent"), TEXT("Rename"), TEXT("SetVariable"), TEXT("BindEvent"), TEXT("AddUIComponent"), TEXT("RemoveUIComponent"), TEXT("MoveUIComponent")
			  }))
		.Prop(TEXT("WidgetClass"),  FNexusSchema::Str(TEXT("Widget class short name or generated class path (Add/Wrap/ReplaceWithTemplate/SetNamedSlotContent)")))
		.Prop(TEXT("WidgetName"),   FNexusSchema::Str(TEXT("Widget name. Add may generate one. AddTrack only needs it for a widget-bound track.")))
		.Prop(TEXT("ParentWidget"), FNexusSchema::Str(TEXT("Parent panel (Add/Move), or named-slot host (SetNamedSlotContent; omit for inherited blueprint slots)")))
		.Prop(TEXT("ChildIndex"), FNexusSchema::Int(TEXT("Destination child index for Move; -1 appends"), -1, -1))
		.Prop(TEXT("SlotName"), FNexusSchema::Str(TEXT("Empty named slot receiving a new WidgetName/WidgetClass (SetNamedSlotContent)")))
        .Prop(TEXT("NewWidgetName"),FNexusSchema::Str(TEXT("Unique widget member name for Rename")))
        .Prop(TEXT("bIsVariable"),FNexusSchema::Bool(TEXT("Expose widget as Blueprint variable")))
        .Prop(TEXT("EventName"),FNexusSchema::Str(TEXT("Assignable multicast event on widget")))
        .Prop(TEXT("ComponentClass"),FNexusSchema::Str(TEXT("UIComponent class path (UE5.6+)")))
        .Prop(TEXT("RelativeComponentClass"),FNexusSchema::Str(TEXT("Existing relative UIComponent class")))
        .Prop(TEXT("bMoveAfter"),FNexusSchema::Bool(TEXT("Place component after relative component"),true,true))
		.Prop(TEXT("AnimationName"), FNexusSchema::Str(TEXT("Animation name (add/RemoveAnimation/track/key)")))
		.Prop(TEXT("TrackName"),    FNexusSchema::Str(TEXT("Float track display name (add/RemoveTrack/key)")))
		.Prop(TEXT("PropertyPath"), FNexusSchema::Str(TEXT("Property path (SetProperty; e.g. RenderOpacity for AddTrack)")))
		.Prop(TEXT("Time"),         FNexusSchema::Num(TEXT("Keyframe time seconds (AddKey/RemoveKey)")))
		.Prop(TEXT("KeyValue"),     FNexusSchema::Num(TEXT("Float keyframe value (AddKey)")))
		.Prop(TEXT("Value"),        FNexusSchema::Str(TEXT("Property value (SetProperty)")))
		.Prop(TEXT("ExpectedValue"), FNexusSchema::Str(TEXT("Expected previous scalar value (SetProperty only)")))
		.Prop(TEXT("AnchorMinX"),   FNexusSchema::Num(TEXT("Canvas anchor MinX (SetSlot)")))
		.Prop(TEXT("AnchorMinY"),   FNexusSchema::Num(TEXT("Canvas anchor MinY (SetSlot)")))
		.Prop(TEXT("AnchorMaxX"),   FNexusSchema::Num(TEXT("Canvas anchor MaxX (SetSlot)")))
		.Prop(TEXT("AnchorMaxY"),   FNexusSchema::Num(TEXT("Canvas anchor MaxY (SetSlot)")))
		.Prop(TEXT("AlignmentX"),   FNexusSchema::Num(TEXT("Alignment X (SetSlot)")))
		.Prop(TEXT("AlignmentY"),   FNexusSchema::Num(TEXT("Alignment Y (SetSlot)")))
		.Prop(TEXT("OffsetLeft"),   FNexusSchema::Num(TEXT("offset Left (SetSlot)")))
		.Prop(TEXT("OffsetTop"),    FNexusSchema::Num(TEXT("offset Top (SetSlot)")))
		.Prop(TEXT("OffsetRight"),  FNexusSchema::Num(TEXT("offset Right (SetSlot)")))
		.Prop(TEXT("OffsetBottom"), FNexusSchema::Num(TEXT("offset Bottom (SetSlot)")))
		.Required({ TEXT("Action") })
		.Build();

		return FNexusSchema::Object()
		.Prop(TEXT("AssetPath"),  FNexusSchema::Str(TEXT("WidgetBlueprint asset path (shared)")))
		.Prop(TEXT("ExpectedStructureHash"), FNexusSchema::Str(TEXT("Precondition hash from GetAssetEditPreview")))
		.Prop(TEXT("bVerifyStructure"), FNexusSchema::Bool(TEXT("Verify Add/Remove/Move against an isolated widget-tree plan"), true, false))
		.Prop(TEXT("bVerify"), FNexusSchema::Bool(TEXT("Verify scalar SetProperty after compilation before saving; rejects other actions"), true, false))
		.Prop(TEXT("Operations"), FNexusSchema::ArrayOf(TEXT("Batch widget ops"), ItemSchema.ToSharedRef()))
		.Required({ TEXT("AssetPath"), TEXT("Operations") })
		.Build();
	}();
	Out.ActionFields = {
		{TEXT("Add"), {{TEXT("WidgetClass")}, {TEXT("WidgetName"), TEXT("ParentWidget")},
			TEXT("ParentWidget is required when the root is occupied. Structural verification also requires a unique WidgetName.")}},
		{TEXT("Remove"), {{TEXT("WidgetName")}, {}, {}}},
		{TEXT("SetSlot"), {{TEXT("WidgetName")},
			{TEXT("AnchorMinX"), TEXT("AnchorMinY"), TEXT("AnchorMaxX"), TEXT("AnchorMaxY"),
			 TEXT("AlignmentX"), TEXT("AlignmentY"), TEXT("OffsetLeft"), TEXT("OffsetTop"), TEXT("OffsetRight"), TEXT("OffsetBottom")},
			TEXT("Canvas children only. Supply all four anchors together, both alignments together, or individual offsets.")}},
		{TEXT("SetProperty"), {{TEXT("WidgetName"), TEXT("PropertyPath"), TEXT("Value")}, {TEXT("ExpectedValue")}, {}}},
		{TEXT("AddAnimation"), {{TEXT("AnimationName")}, {}, {}}},
		{TEXT("RemoveAnimation"), {{TEXT("AnimationName")}, {}, {}}},
		{TEXT("AddTrack"), {{TEXT("AnimationName")}, {TEXT("TrackName"), TEXT("WidgetName"), TEXT("PropertyPath")},
			TEXT("Pass WidgetName to bind the track. PropertyPath applies only to a bound track.")}},
		{TEXT("AddKey"), {{TEXT("AnimationName"), TEXT("Time"), TEXT("KeyValue")}, {TEXT("TrackName")},
			TEXT("Omitting TrackName selects the first float track.")}},
		{TEXT("RemoveTrack"), {{TEXT("AnimationName"), TEXT("TrackName")}, {}, {}}},
		{TEXT("RemoveKey"), {{TEXT("AnimationName"), TEXT("Time")}, {TEXT("TrackName")},
			TEXT("Omitting TrackName selects the first float track.")}},
		{TEXT("Move"), {{TEXT("WidgetName"), TEXT("ParentWidget")}, {TEXT("ChildIndex")}, {}}},
		{TEXT("Wrap"), {{TEXT("WidgetName"), TEXT("WidgetClass")}, {}, TEXT("WidgetClass must be a concrete panel.")}},
		{TEXT("ReplaceWithTemplate"), {{TEXT("WidgetName"), TEXT("WidgetClass")}, {}, {}}},
		{TEXT("ReplaceWithChild"), {{TEXT("WidgetName")}, {}, TEXT("The panel must have exactly one child.")}},
		{TEXT("SetNamedSlotContent"), {{TEXT("WidgetName"), TEXT("WidgetClass"), TEXT("SlotName")}, {TEXT("ParentWidget")},
			TEXT("Use a new WidgetName and an empty slot. Omit ParentWidget for an inherited blueprint slot.")}},
		{TEXT("Rename"), {{TEXT("WidgetName"), TEXT("NewWidgetName")}, {}, {}}},
		{TEXT("SetVariable"), {{TEXT("WidgetName"), TEXT("bIsVariable")}, {}, {}}},
		{TEXT("BindEvent"), {{TEXT("WidgetName"), TEXT("EventName")}, {},
			TEXT("Expose the widget variable and compile before binding a BlueprintAssignable event in the EventGraph.")}},
		{TEXT("AddUIComponent"), {{TEXT("WidgetName"), TEXT("ComponentClass")}, {}, {}}},
		{TEXT("RemoveUIComponent"), {{TEXT("WidgetName"), TEXT("ComponentClass")}, {}, {}}},
		{TEXT("MoveUIComponent"), {{TEXT("WidgetName"), TEXT("ComponentClass"), TEXT("RelativeComponentClass")}, {TEXT("bMoveAfter")},
			TEXT("The relative component must already exist on the same widget.")}},
	};
	Out.Tags = {FNexusMcpTags::Write, FNexusMcpTags::Widget };
	Out.ExtraSearchKeywords = {
		TEXT("wbp"), TEXT("umg"), TEXT("Children"), TEXT("UI"), TEXT("slot"), TEXT("Animation"), TEXT("Key")
	};
	Out.RelatedCapabilities = {
		TEXT("GetAssetUserWidget"), TEXT("CreateAssetUserWidget"), TEXT("SaveAsset"),
		TEXT("GetAssetBlueprint"), TEXT("ManageAssetBlueprint")
	};
	Out.WhenToUse = TEXT("Widget tree/animation tracks use this cap; EventGraph via ManageAssetBlueprint");
}

#if WITH_EDITOR
struct FUserWidgetActionState
{
	UWidgetBlueprint* WBP = nullptr;
	bool bDidMutate = false;
	TSharedPtr<FJsonObject> OutTop;
};

static FUserWidgetActionState* WBPState(FNexusActionContext& Ctx)
{
	return static_cast<FUserWidgetActionState*>(Ctx.Target);
}

static UWidgetBlueprint* WBPFrom(FNexusActionContext& Ctx)
{
	FUserWidgetActionState* S = WBPState(Ctx);
	return S ? S->WBP : nullptr;
}

static void MarkWBPMutated(FNexusActionContext& Ctx)
{
	if (FUserWidgetActionState* S = WBPState(Ctx))
	{
		S->bDidMutate = true;
	}
}

static void HandleWBP_Advanced(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
    FString Error;
    if (!FNexusWidgetAdvancedOps::Apply(WBPFrom(Ctx),Ctx.Action,Op,Ctx.Entry,Error)) { if (!Error.IsEmpty()) Ctx.Entry->SetStringField(TEXT("Error"),Error); }
    else MarkWBPMutated(Ctx);
}

static void HandleWBP_Structure(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
#if !NX_UE_HAS_WIDGET_BLUEPRINT_OPERATIONS
    FString Error;
    if (!FNexusWidgetTreeCompat::Apply(WBPFrom(Ctx), Op, Ctx.Entry, Error)) Ctx.Entry->SetStringField(TEXT("Error"), Error);
    else MarkWBPMutated(Ctx);
#else
	UWidgetBlueprint* BP = WBPFrom(Ctx);
	const FNexusArgs A(Op);
	const FString Action = A.Str(TEXT("Action"));
	const FString Name = A.Str(TEXT("WidgetName"));
	if (!BP || !BP->WidgetTree || Name.IsEmpty()) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetName and a valid widget tree are required")); return; }
	UWidget* Widget = BP->WidgetTree->FindWidget(FName(*Name));
	UClass* Class = nullptr;
	if (Action == TEXT("Wrap") || Action == TEXT("ReplaceWithTemplate") || Action == TEXT("SetNamedSlotContent"))
	{
		Class = FNexusAssetUtils::FindClassWithUPrefix(A.Str(TEXT("WidgetClass")));
		if (!Class || !Class->IsChildOf(UWidget::StaticClass()) || Class->HasAnyClassFlags(CLASS_Abstract)) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetClass must be a concrete widget class")); return; }
	}
	FText Error;
	bool bDone = false;
	if (Action == TEXT("SetNamedSlotContent"))
	{
		FText NameError;
		if (!FName(*Name).IsValidObjectName(NameError)) { Ctx.Entry->SetStringField(TEXT("Error"), NameError.ToString()); return; }
		const FString Parent = A.Str(TEXT("ParentWidget"));
		UWidget* Host = Parent.IsEmpty() ? nullptr : BP->WidgetTree->FindWidget(FName(*Parent));
		INamedSlotInterface* Slots = Parent.IsEmpty() ? static_cast<INamedSlotInterface*>(BP->WidgetTree) : Cast<INamedSlotInterface>(Host);
		const FName Slot(*A.Str(TEXT("SlotName")));
		TArray<FName> Names;
		if (Slots) Slots->GetSlotNames(Names);
		if (Parent.IsEmpty())
		{
			if (const auto* ClassInfo = Cast<UWidgetBlueprintGeneratedClass>(BP->GeneratedClass)) Names = ClassInfo->AvailableNamedSlots;
			if (BP->WidgetTree->FindWidget(Slot)) Names.Remove(Slot);
		}
		if (!Slots || !Names.Contains(Slot) || Slots->GetContentForSlot(Slot) || Widget || FindObject<UObject>(BP->WidgetTree, *Name) || (BP->ParentClass && BP->ParentClass->FindPropertyByName(FName(*Name))))
		{ Ctx.Entry->SetStringField(TEXT("Error"), TEXT("A valid empty named slot and unused WidgetName are required")); return; }
		if (UUserWidget* Template = Cast<UUserWidget>(Class->GetDefaultObject())) if (!BP->IsWidgetFreeFromCircularReferences(Template)) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetClass would create a circular widget reference")); return; }
		BP->Modify(); BP->WidgetTree->Modify(); if (Host) Host->Modify();
		Widget = BP->WidgetTree->ConstructWidget<UWidget>(Class, FName(*Name));
		if (Widget) { BP->OnVariableAdded(Widget->GetFName()); Slots->SetContentForSlot(Slot, Widget); bDone = true; }
	}
	else
	{
		if (!Widget) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetName was not found")); return; }
		if (Action == TEXT("Move"))
		{
			UPanelWidget* Parent = Cast<UPanelWidget>(BP->WidgetTree->FindWidget(FName(*A.Str(TEXT("ParentWidget")))));
			if (!Parent) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Move requires a valid ParentWidget panel")); return; }
			const int32 Index = static_cast<int32>(A.Num(TEXT("ChildIndex"), -1));
			if (Parent == Widget->GetParent())
			{
				if (Index > Parent->GetChildrenCount()) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("ChildIndex exceeds the destination panel")); return; }
				const int32 Destination = Index < 0 ? Parent->GetChildrenCount() - 1 : FMath::Min(Index, Parent->GetChildrenCount() - 1);
				BP->Modify(); BP->WidgetTree->Modify(); Parent->Modify(); Widget->Modify();
				Parent->ShiftChild(Destination, Widget); bDone = Parent->GetChildIndex(Widget) == Destination;
			}
			else bDone = FNexusWidgetBlueprintOperations::MoveWidget(BP, Widget, Parent, Index, Error);
		}
		else if (Action == TEXT("Wrap"))
		{
			if (!Class->IsChildOf(UPanelWidget::StaticClass())) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Wrap requires a panel WidgetClass")); return; }
			UWidget* Wrapper = nullptr;
#if NX_UE_HAS_WIDGET_BLUEPRINT_EDITOR_SUBSYSTEM
			UWidgetBlueprintEditorSubsystem* Subsystem = UWidgetBlueprintEditorSubsystem::Get();
			if (!Subsystem) { Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Widget blueprint editor subsystem is unavailable")); return; }
			const TArray<FUMGWidgetInfo> Wrappers = Subsystem->WrapWidgets(BP, {Widget}, Class);
			if (Wrappers.Num() > 0) Wrapper = Wrappers[0].Widget.Get();
#else
			const TArray<UWidget*> Wrappers = FNexusWidgetBlueprintOperations::WrapWidgets(BP, {Widget}, Class);
			if (Wrappers.Num() > 0) Wrapper = Wrappers[0];
#endif
			bDone = Wrapper != nullptr;
			if (bDone) Ctx.Entry->SetStringField(TEXT("WrapperName"), Wrapper->GetName());
		}
		else if (Action == TEXT("ReplaceWithTemplate")) bDone = FNexusWidgetBlueprintOperations::ReplaceWidgetWithTemplate(BP, Widget, Class, Error);
		else if (Action == TEXT("ReplaceWithChild")) bDone = FNexusWidgetBlueprintOperations::ReplaceWidgetWithChild(BP, Widget, Error);
	}
	if (!bDone) { Ctx.Entry->SetStringField(TEXT("Error"), Error.IsEmpty() ? TEXT("Widget structure operation failed") : Error.ToString()); return; }
	Ctx.Entry->SetStringField(TEXT("WidgetName"), Name);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	MarkWBPMutated(Ctx);
#endif
}

static void HandleWBP_Remove(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	if (!WBP)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetBlueprint is null"));
		return;
	}
	const FString WidgetName = FNexusArgs(Op).Str(TEXT("WidgetName"));
	if (WidgetName.IsEmpty())
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Action=remove requires WidgetName"));
		return;
	}
	Ctx.Entry->SetStringField(TEXT("WidgetName"), WidgetName);
	UWidget* Target = WBP->WidgetTree->FindWidget(FName(*WidgetName));
	if (!Target)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), FString::Printf(TEXT("Widget not found: %s"), *WidgetName));
		return;
	}
#if NX_UE_HAS_WIDGET_BLUEPRINT_OPERATIONS
	FText Error;
	if (!FNexusWidgetBlueprintOperations::RemoveWidget(WBP, Target, Error)) { Ctx.Entry->SetStringField(TEXT("Error"), Error.ToString()); return; }
#else
	WBP->WidgetTree->Modify();
#if NX_UE_HAS_WIDGET_VARIABLE_GUIDS
	TArray<UWidget*> RemovedWidgets = {Target};
	UWidgetTree::GetChildWidgets(Target, RemovedWidgets);
	for (UWidget* Removed : RemovedWidgets) WBP->OnVariableRemoved(Removed->GetFName());
#endif
	if (Target->Slot && Target->Slot->Parent) Target->Slot->Parent->RemoveChild(Target);
	else if (WBP->WidgetTree->RootWidget == Target) WBP->WidgetTree->RootWidget = nullptr;
	Target->Rename(nullptr, GetTransientPackage());
#if NX_UE_HAS_MARK_AS_GARBAGE
	Target->MarkAsGarbage();
#else
	Target->MarkPendingKill();
#endif
#endif
	MarkWBPMutated(Ctx);
}

static void HandleWBP_Add(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	if (!WBP)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetBlueprint is null"));
		return;
	}
	const FNexusArgs A(Op);
	const FString WidgetClass = A.Str(TEXT("WidgetClass"));
	if (WidgetClass.IsEmpty())
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Action=add requires WidgetClass"));
		return;
	}
	FString WidgetName = A.Str(TEXT("WidgetName"));
	const FString ParentName = A.Str(TEXT("ParentWidget"));

	UClass* NewClass = FNexusAssetUtils::FindClassWithUPrefix(WidgetClass);
	if (!NewClass || !NewClass->IsChildOf(UWidget::StaticClass()))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), FString::Printf(TEXT("Widget class not found: %s"), *WidgetClass));
		return;
	}
	if (WidgetName.IsEmpty())
		WidgetName = FString::Printf(TEXT("%s_%d"), *WidgetClass, FMath::Rand() % 10000);
	if (WBP->WidgetTree->FindWidget(FName(*WidgetName)) || (ParentName.IsEmpty() && WBP->WidgetTree->RootWidget))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetName already exists or the root is occupied"));
		return;
	}

	WBP->WidgetTree->SetFlags(RF_Transactional);
	WBP->WidgetTree->Modify();
	UWidget* NewWidget = WBP->WidgetTree->ConstructWidget<UWidget>(NewClass, FName(*WidgetName));
	if (!NewWidget)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), FString::Printf(TEXT("Create Widget failed: %s"), *WidgetClass));
		return;
	}

	FString AttachedTo;
	if (!ParentName.IsEmpty())
	{
		UPanelWidget* Panel = Cast<UPanelWidget>(WBP->WidgetTree->FindWidget(FName(*ParentName)));
		if (!Panel || !Panel->AddChild(NewWidget))
		{
			NewWidget->Rename(nullptr, GetTransientPackage());
#if NX_UE_HAS_MARK_AS_GARBAGE
			NewWidget->MarkAsGarbage();
#else
			NewWidget->MarkPendingKill();
#endif
			Ctx.Entry->SetStringField(TEXT("Error"), FString::Printf(TEXT("Parent panel is unavailable or rejected the widget: %s"), *ParentName));
			return;
		}
		AttachedTo = ParentName;
	}
	else
	{
		if (!WBP->WidgetTree->RootWidget) WBP->WidgetTree->RootWidget = NewWidget;
		AttachedTo = TEXT("(root)");
	}

#if NX_UE_HAS_WIDGET_VARIABLE_GUIDS
	WBP->OnVariableAdded(NewWidget->GetFName());
#endif

	Ctx.Entry->SetStringField(TEXT("WidgetName"),  NewWidget->GetName());
	Ctx.Entry->SetStringField(TEXT("WidgetClass"), NewClass->GetName());
	Ctx.Entry->SetStringField(TEXT("AttachedTo"),  AttachedTo);
	MarkWBPMutated(Ctx);
}

static void HandleWBP_SetSlot(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	if (!WBP)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetBlueprint is null"));
		return;
	}
	const FString WidgetName = FNexusArgs(Op).Str(TEXT("WidgetName"));
	if (WidgetName.IsEmpty())
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Action=SetSlot requires WidgetName"));
		return;
	}
	UWidget* Target = WBP->WidgetTree->FindWidget(FName(*WidgetName));
	if (!Target)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), FString::Printf(TEXT("Widget not found: %s"), *WidgetName));
		return;
	}
	FString SlotErr;
	if (!FNexusWidgetLayoutUtils::ApplyCanvasSlotFields(Target, Op, SlotErr))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), SlotErr);
		return;
	}
	WBP->WidgetTree->Modify();
	Target->Modify();
	Ctx.Entry->SetStringField(TEXT("WidgetName"), WidgetName);
	MarkWBPMutated(Ctx);
}

static void HandleWBP_SetProperty(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	if (WBP && (FNexusAssetEditUtils::IsVerified(Ctx.Args) || Op->HasField(TEXT("ExpectedValue"))))
	{
		FNexusAssetEditUtils::Apply(WBP, TEXT("ManageAssetUserWidget"), Op, FNexusAssetEditUtils::IsVerified(Ctx.Args), Ctx.Entry);
		return;
	}
	if (!WBP)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("WidgetBlueprint is null"));
		return;
	}
	const FNexusArgs A(Op);
	const FString WidgetName = A.Str(TEXT("WidgetName"));
	const FString PropPath = A.Str(TEXT("PropertyPath"));
	const FString Value = A.Str(TEXT("Value"));
	if (WidgetName.IsEmpty() || PropPath.IsEmpty() || !Op->HasField(TEXT("Value")))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("SetProperty requires WidgetName、PropertyPath、value"));
		return;
	}
	UWidget* Target = WBP->WidgetTree->FindWidget(FName(*WidgetName));
	if (!Target)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), FString::Printf(TEXT("Widget not found: %s"), *WidgetName));
		return;
	}
	TArray<FString> Segments;
	FNexusPropertyUtils::AppendPropertyPathSegments(PropPath, Segments);
	FProperty* ResolvedProp = nullptr;
	void* ResolvedPtr = nullptr;
	UObject* ResolvedOwner = nullptr;
	FString OldVal, ActualVal, PropErr;
	if (!FNexusPropertyUtils::ResolvePropertyWrite(Target, Segments, 0, ResolvedProp, ResolvedPtr, PropErr, &ResolvedOwner) || !ResolvedProp || !ResolvedPtr)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), PropErr);
		return;
	}
	UObject* EffectiveOwner = ResolvedOwner ? ResolvedOwner : static_cast<UObject*>(Target);
	const bool bOwnedSubobject = EffectiveOwner == Target
		|| EffectiveOwner->IsIn(Target)
		|| (EffectiveOwner == Target->Slot && EffectiveOwner->IsIn(WBP->WidgetTree));
	if (!bOwnedSubobject)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("Object traversal requires an owned subobject or widget Slot; external references are rejected"));
		return;
	}
	WBP->WidgetTree->Modify();
	Target->SetFlags(RF_Transactional);
	Target->Modify();
	if (EffectiveOwner != Target)
	{
		EffectiveOwner->SetFlags(RF_Transactional);
		EffectiveOwner->Modify();
	}
	if (!FNexusPropertyUtils::WriteResolvedPropertyAndEcho(EffectiveOwner, ResolvedProp, ResolvedPtr, Value, OldVal, ActualVal, PropErr))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), PropErr);
		return;
	}
	Target->SynchronizeProperties();
	if (EffectiveOwner == Target->Slot)
	{
		Target->Slot->SynchronizeProperties();
	}
	FBlueprintEditorUtils::MarkBlueprintAsModified(WBP);
	Ctx.Entry->SetStringField(TEXT("WidgetName"), WidgetName);
	Ctx.Entry->SetStringField(TEXT("PropertyPath"), PropPath);
	Ctx.Entry->SetStringField(TEXT("OldValue"), OldVal);
	Ctx.Entry->SetStringField(TEXT("NewValue"), ActualVal);
	Ctx.Entry->SetStringField(TEXT("Verification"), TEXT("NotRequested"));
	MarkWBPMutated(Ctx);
}

static void HandleWBP_AddAnimation(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	const FString AnimName = FNexusArgs(Op).Str(TEXT("AnimationName"));
	if (AnimName.IsEmpty())
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("AddAnimation requires AnimationName"));
		return;
	}
	FString AnimErr;
	UWidgetAnimation* Anim = FNexusWidgetAnimationUtils::AddAnimation(WBP, AnimName, AnimErr);
	if (!Anim)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), AnimErr);
		return;
	}
	Ctx.Entry->SetStringField(TEXT("AnimationName"), Anim->GetName());
	MarkWBPMutated(Ctx);
}

static void HandleWBP_RemoveAnimation(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	const FString AnimName = FNexusArgs(Op).Str(TEXT("AnimationName"));
	if (AnimName.IsEmpty())
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("RemoveAnimation requires AnimationName"));
		return;
	}
	FString AnimErr;
	if (!FNexusWidgetAnimationUtils::RemoveAnimation(WBP, AnimName, AnimErr))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), AnimErr);
		return;
	}
	Ctx.Entry->SetStringField(TEXT("AnimationName"), AnimName);
	MarkWBPMutated(Ctx);
}

static void HandleWBP_AddTrack(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	const FNexusArgs A(Op);
	const FString AnimName = A.Str(TEXT("AnimationName"));
	const FString TrackName = A.Str(TEXT("TrackName"));
	const FString WidgetName = A.Str(TEXT("WidgetName"));
	const FString PropPath = A.Str(TEXT("PropertyPath"));
	UWidgetAnimation* Anim = FNexusWidgetAnimationUtils::FindAnimation(WBP, AnimName);
	if (!Anim)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("AddTrack requires existing AnimationName"));
		return;
	}
	FString OutTrack, AnimErr;
	const bool bOk = WidgetName.IsEmpty()
		? FNexusWidgetAnimationUtils::AddFloatTrack(Anim, TrackName, OutTrack, AnimErr)
		: FNexusWidgetAnimationUtils::AddBoundFloatTrack(Anim, WBP, WidgetName, PropPath, TrackName, OutTrack, AnimErr);
	if (!bOk)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), AnimErr);
		return;
	}
	Ctx.Entry->SetStringField(TEXT("AnimationName"), Anim->GetName());
	Ctx.Entry->SetStringField(TEXT("TrackName"), OutTrack);
	if (!WidgetName.IsEmpty()) Ctx.Entry->SetStringField(TEXT("WidgetName"), WidgetName);
	if (!PropPath.IsEmpty()) Ctx.Entry->SetStringField(TEXT("PropertyPath"), PropPath);
	MarkWBPMutated(Ctx);
}

static void HandleWBP_AddKey(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	const FNexusArgs A(Op);
	const FString AnimName = A.Str(TEXT("AnimationName"));
	const FString TrackName = A.Str(TEXT("TrackName"));
	UWidgetAnimation* Anim = FNexusWidgetAnimationUtils::FindAnimation(WBP, AnimName);
	if (!Anim)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("AddKey requires existing AnimationName"));
		return;
	}
	if (!Op->HasField(TEXT("Time")) || !Op->HasField(TEXT("KeyValue")))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("AddKey requires time and KeyValue"));
		return;
	}
	const float TimeSec = static_cast<float>(A.Num(TEXT("Time")));
	const float KeyVal  = static_cast<float>(A.Num(TEXT("KeyValue")));
	FString AnimErr;
	if (!FNexusWidgetAnimationUtils::AddFloatKey(Anim, TrackName, TimeSec, KeyVal, AnimErr))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), AnimErr);
		return;
	}
	Ctx.Entry->SetStringField(TEXT("AnimationName"), Anim->GetName());
	if (!TrackName.IsEmpty()) Ctx.Entry->SetStringField(TEXT("TrackName"), TrackName);
	Ctx.Entry->SetNumberField(TEXT("Time"), TimeSec);
	Ctx.Entry->SetNumberField(TEXT("KeyValue"), KeyVal);
	MarkWBPMutated(Ctx);
}

static void HandleWBP_RemoveTrack(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	const FNexusArgs A(Op);
	const FString AnimName = A.Str(TEXT("AnimationName"));
	const FString TrackName = A.Str(TEXT("TrackName"));
	UWidgetAnimation* Anim = FNexusWidgetAnimationUtils::FindAnimation(WBP, AnimName);
	if (!Anim)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("RemoveTrack requires existing AnimationName"));
		return;
	}
	FString AnimErr;
	if (!FNexusWidgetAnimationUtils::RemoveFloatTrack(Anim, TrackName, AnimErr))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), AnimErr);
		return;
	}
	Ctx.Entry->SetStringField(TEXT("AnimationName"), Anim->GetName());
	Ctx.Entry->SetStringField(TEXT("TrackName"), TrackName);
	MarkWBPMutated(Ctx);
}

static void HandleWBP_RemoveKey(const TSharedPtr<FJsonObject>& Op, FNexusActionContext& Ctx)
{
	UWidgetBlueprint* WBP = WBPFrom(Ctx);
	const FNexusArgs A(Op);
	const FString AnimName = A.Str(TEXT("AnimationName"));
	const FString TrackName = A.Str(TEXT("TrackName"));
	UWidgetAnimation* Anim = FNexusWidgetAnimationUtils::FindAnimation(WBP, AnimName);
	if (!Anim)
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("RemoveKey requires existing AnimationName"));
		return;
	}
	if (!Op->HasField(TEXT("Time")))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), TEXT("RemoveKey requires time"));
		return;
	}
	const float TimeSec = static_cast<float>(A.Num(TEXT("Time")));
	FString AnimErr;
	if (!FNexusWidgetAnimationUtils::RemoveFloatKey(Anim, TrackName, TimeSec, AnimErr))
	{
		Ctx.Entry->SetStringField(TEXT("Error"), AnimErr);
		return;
	}
	Ctx.Entry->SetStringField(TEXT("AnimationName"), Anim->GetName());
	Ctx.Entry->SetNumberField(TEXT("Time"), TimeSec);
	MarkWBPMutated(Ctx);
}
#endif // WITH_EDITOR

bool FNexusManageAssetUserWidgetCapability::PrepareTarget(
	const TSharedPtr<FJsonObject>& Args,
	TSharedPtr<FJsonObject>& Entry,
	void*& OutTarget,
	FString& OutError) const
{
#if WITH_EDITOR
	if (!FNexusAssetEditUtils::ValidateOperations(TEXT("ManageAssetUserWidget"), Args, OutError)) return false;
	const FString AssetPath = FNexusArgs(Args).Str(TEXT("AssetPath"));
	Entry->SetStringField(TEXT("Path"), AssetPath);
	UWidgetBlueprint* WBP = FNexusAssetEditorUtils::LoadWidgetBP(AssetPath);
	if (!WBP)
	{
		OutError = FString::Printf(TEXT("WidgetBlueprint not found: %s"), *AssetPath);
		return false;
	}
	if (!WBP->WidgetTree)
	{
		OutError = TEXT("WidgetTree unavailable");
		return false;
	}
	FUserWidgetActionState* State = new FUserWidgetActionState();
	if (!FNexusAssetStructureUtils::Check(WBP, TEXT("ManageAssetUserWidget"), Args, OutError)) { delete State; return false; }
	State->WBP = WBP;
	OutTarget = State;
	return true;
#else
	OutError = TEXT("ManageAssetUserWidget only available in editor builds");
	return false;
#endif
}

void FNexusManageAssetUserWidgetCapability::AfterPrepareTarget(
	void* Target,
	const TSharedPtr<FJsonObject>& Args,
	TSharedPtr<FJsonObject>& OutTop) const
{
#if WITH_EDITOR
	(void)Args;
	if (FUserWidgetActionState* State = static_cast<FUserWidgetActionState*>(Target))
	{
		State->OutTop = OutTop;
	}
#else
	(void)Target;
	(void)Args;
	(void)OutTop;
#endif
}

void FNexusManageAssetUserWidgetCapability::FinalizeTarget(void* Target) const
{
#if WITH_EDITOR
	FUserWidgetActionState* State = static_cast<FUserWidgetActionState*>(Target);
	if (!State)
	{
		return;
	}
	if (State->bDidMutate && State->WBP)
	{
		State->WBP->MarkPackageDirty();
		if (State->OutTop.IsValid())
		{
			State->OutTop->SetStringField(TEXT("Hint"), TEXT("Call SaveAsset to persist changes"));
		}
	}
	delete State;
#else
	(void)Target;
#endif
}

void FNexusManageAssetUserWidgetCapability::RegisterActions(TMap<FString, FNexusActionHandler>& OutHandlers) const
{
#if WITH_EDITOR
    for (const FString& Action : {TEXT("Rename"),TEXT("SetVariable"),TEXT("BindEvent"),TEXT("AddUIComponent"),TEXT("RemoveUIComponent"),TEXT("MoveUIComponent")}) OutHandlers.Add(Action,&HandleWBP_Advanced);
	OutHandlers.Add(TEXT("Remove"),           &HandleWBP_Remove);
	OutHandlers.Add(TEXT("Add"),              &HandleWBP_Add);
	OutHandlers.Add(TEXT("SetSlot"),         &HandleWBP_SetSlot);
	OutHandlers.Add(TEXT("SetProperty"),     &HandleWBP_SetProperty);
	OutHandlers.Add(TEXT("AddAnimation"),    &HandleWBP_AddAnimation);
	OutHandlers.Add(TEXT("RemoveAnimation"), &HandleWBP_RemoveAnimation);
	OutHandlers.Add(TEXT("AddTrack"),        &HandleWBP_AddTrack);
	OutHandlers.Add(TEXT("AddKey"),          &HandleWBP_AddKey);
	OutHandlers.Add(TEXT("RemoveTrack"),     &HandleWBP_RemoveTrack);
	OutHandlers.Add(TEXT("RemoveKey"),       &HandleWBP_RemoveKey);
	for (const FString& Action : {TEXT("Move"), TEXT("Wrap"), TEXT("ReplaceWithTemplate"), TEXT("ReplaceWithChild"), TEXT("SetNamedSlotContent")}) OutHandlers.Add(Action, &HandleWBP_Structure);
	FNexusAssetStructureUtils::Wrap(TEXT("ManageAssetUserWidget"), OutHandlers, [](FNexusActionContext& Context) -> UObject* { return WBPFrom(Context); });
#else
	(void)OutHandlers;
#endif
}

REGISTER_MCP_CAPABILITY(FNexusManageAssetUserWidgetCapability)


