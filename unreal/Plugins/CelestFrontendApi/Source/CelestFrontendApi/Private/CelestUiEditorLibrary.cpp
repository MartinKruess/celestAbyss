#include "CelestUiEditorLibrary.h"
#if WITH_EDITOR
#include "CelestUiStyle.h"
#include "CelestCharacterWidget.h"
#include "CelestCharacterHudLayout.h"
#include "CelestActionButtonWidget.h"
#include "CelestLoginWidget.h"
#include "CelestCharacterCreationWidget.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

bool UCelestUiEditorLibrary::RebuildCharacterHUDTemplate()
{
#if WITH_EDITOR
    const FString Path = TEXT("/Game/UI/WBP_CharacterHUD");
    auto* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, *Path);
    if (!Blueprint || !Blueprint->WidgetTree || Blueprint->Animations.Num() != 0 || !Blueprint->ParentClass->IsChildOf(UCelestCharacterHUD::StaticClass())) return false;
    Blueprint->WidgetTree->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
    Blueprint->WidgetTree = NewObject<UWidgetTree>(Blueprint, TEXT("WidgetTree"), RF_Transactional);
    BuildCelestCharacterHud(Blueprint->WidgetTree);
    Blueprint->WidgetVariableNameToGuidMap.Empty();
    Blueprint->WidgetTree->ForEachWidget([Blueprint](UWidget* Widget) { Blueprint->OnVariableAdded(Widget->GetFName()); });
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if (Blueprint->Status == BS_Error) return false;
    Blueprint->MarkPackageDirty();
    FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone; Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Blueprint->GetOutermost(), Blueprint, *FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension()), Args);
#else
    return false;
#endif
}

bool UCelestUiEditorLibrary::BuildCharacterCreationTemplate()
{
#if WITH_EDITOR
    const FString Path = TEXT("/Game/UI/WBP_CharacterCreation");
    auto* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, *Path);
    if (!Blueprint)
    {
        Blueprint = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
            UCelestCharacterCreationWidget::StaticClass(), CreatePackage(*Path), TEXT("WBP_CharacterCreation"), BPTYPE_Normal,
            UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
        if (!Blueprint) return false;
        if (!Blueprint->WidgetTree) Blueprint->WidgetTree = NewObject<UWidgetTree>(Blueprint, TEXT("WidgetTree"), RF_Transactional);
    }
    Blueprint->bCanCallInitializedWithoutPlayerContext = true;
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if (Blueprint->Status == BS_Error) return false;
    auto* Defaults = Cast<UCelestCharacterCreationWidget>(Blueprint->GeneratedClass->GetDefaultObject());
    Defaults->HumanIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Icons/Races/T_RaceHuman.T_RaceHuman"));
    Defaults->AuroraIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Icons/Races/T_RaceAurora.T_RaceAurora"));
    Defaults->UmbraIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Icons/Races/T_RaceUmbra.T_RaceUmbra"));
    Defaults->BackIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Icons/T_LucideArrowLeft.T_LucideArrowLeft"));
    if (!Defaults->BackIcon || !Defaults->HumanIcon || !Defaults->AuroraIcon || !Defaults->UmbraIcon) return false;
    Blueprint->MarkPackageDirty();
    FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone; Args.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Blueprint->GetOutermost(), Blueprint, *FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension()), Args);
#else
    return false;
#endif
}

bool UCelestUiEditorLibrary::RebuildLoginTemplate(const FString& AssetPath)
{
#if WITH_EDITOR
    if (AssetPath != TEXT("/Game/UI/WBP_Login")) return false;
    // A named reusable asset, not a copied button subtree in every screen.
    const FString ActionPath = TEXT("/Game/UI/Components/WBP_ActionButton");
    auto* ActionBlueprint = LoadObject<UWidgetBlueprint>(nullptr, *ActionPath);
    if (!ActionBlueprint)
    {
        auto* Package = CreatePackage(*ActionPath);
        ActionBlueprint = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
            UCelestActionButtonWidget::StaticClass(), Package, TEXT("WBP_ActionButton"), BPTYPE_Normal,
            UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
        if (!ActionBlueprint) return false;
        if (!ActionBlueprint->WidgetTree) ActionBlueprint->WidgetTree = NewObject<UWidgetTree>(ActionBlueprint, TEXT("WidgetTree"), RF_Transactional);
        ActionBlueprint->bCanCallInitializedWithoutPlayerContext = true;
        FKismetEditorUtilities::CompileBlueprint(ActionBlueprint);
        if (ActionBlueprint->Status == BS_Error) return false;
        FSavePackageArgs ActionArgs; ActionArgs.TopLevelFlags = RF_Public | RF_Standalone; ActionArgs.SaveFlags = SAVE_NoError;
        if (!UPackage::SavePackage(Package, ActionBlueprint, *FPackageName::LongPackageNameToFilename(ActionPath, FPackageName::GetAssetPackageExtension()), ActionArgs)) return false;
    }
    auto* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, *AssetPath);
    if (!Blueprint || !Blueprint->WidgetTree || Blueprint->Animations.Num() != 0) return false;
    // Create a new tree so rebuilding does not leave duplicate named controls behind.
    Blueprint->WidgetTree->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
    auto* Tree = NewObject<UWidgetTree>(Blueprint, TEXT("WidgetTree"), RF_Transactional);
    Blueprint->WidgetTree = Tree;
    auto* Column = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LoginLayout"));
    Tree->RootWidget = Column;
    auto AddText = [&](const TCHAR* Name, const TCHAR* Value, int32 Size, bool Bold, FLinearColor Color, FMargin Padding)
    {
        auto* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Text->SetText(FText::FromString(Value)); Text->SetFont(CelestUi::Font(Size, Bold));
        Text->SetColorAndOpacity(Color); Text->SetAutoWrapText(true);
        Column->AddChildToVerticalBox(Text)->SetPadding(Padding); return Text;
    };
    auto* Brand = AddText(TEXT("BrandLabel"), TEXT("CELEST ABYSS"), 11, true, CelestUi::Accent(), FMargin(0, 0, 0, 20));
    auto BrandFont = CelestUi::Font(11, true); BrandFont.LetterSpacing = 240; Brand->SetFont(BrandFont);
    AddText(TEXT("LoginTitle"), TEXT("Willkommen zurück"), 27, true, CelestUi::Ink(), FMargin(0, 0, 0, 6));
    AddText(TEXT("LoginSubtitle"), TEXT("Melde dich an und setze deine Reise fort."), 12, false, CelestUi::Muted(), FMargin(0, 0, 0, 30));
    auto AddInput = [&](const TCHAR* Name, const TCHAR* Hint, bool Password)
    {
        auto* Box = Tree->ConstructWidget<USizeBox>(); Box->SetMinDesiredHeight(48);
        auto* Input = Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), Name);
        Input->SetWidgetStyle(CelestUi::Input()); Input->SetHintText(FText::FromString(Hint));
        Input->SetIsPassword(Password); Input->SetClearKeyboardFocusOnCommit(false);
        if (Password)
        {
            auto InputStyle = CelestUi::Input(); InputStyle.SetPadding(FMargin(14, 12, 56, 12)); Input->SetWidgetStyle(InputStyle);
            auto* Overlay = Tree->ConstructWidget<UOverlay>(); Box->AddChild(Overlay);
            auto* InputSlot = Overlay->AddChildToOverlay(Input);
            InputSlot->SetHorizontalAlignment(HAlign_Fill); InputSlot->SetVerticalAlignment(VAlign_Fill);
            auto* ToggleClass = LoadClass<UCelestActionButtonWidget>(nullptr, TEXT("/Game/UI/Components/WBP_ActionButton.WBP_ActionButton_C"));
            if (!ToggleClass) return;
            auto* Toggle = Tree->ConstructWidget<UCelestActionButtonWidget>(ToggleClass, TEXT("PasswordVisibilityActionButton"));
            Toggle->SetIconColor(CelestUi::Muted());
            Toggle->SetToolTipText(FText::FromString(TEXT("Passwort anzeigen")));
            auto* ToggleSlot = Overlay->AddChildToOverlay(Toggle);
            ToggleSlot->SetHorizontalAlignment(HAlign_Right); ToggleSlot->SetVerticalAlignment(VAlign_Center); ToggleSlot->SetPadding(FMargin(0, 0, 4, 0));
        }
        else Box->AddChild(Input);
        Column->AddChildToVerticalBox(Box)->SetPadding(FMargin(0, 0, 0, 20));
    };
    AddText(TEXT("UsernameLabel"), TEXT("Benutzername"), 11, true, CelestUi::Ink(), FMargin(0, 0, 0, 8));
    AddInput(TEXT("UsernameInput"), TEXT("Dein Benutzername"), false);
    AddText(TEXT("PasswordLabel"), TEXT("Passwort"), 11, true, CelestUi::Ink(), FMargin(0, 0, 0, 8));
    AddInput(TEXT("PasswordInput"), TEXT("Dein Passwort"), true);
    auto AddButton = [&](const TCHAR* Name, const TCHAR* Label, bool Primary)
    {
        auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
        Button->SetStyle(CelestUi::Button(Primary)); Button->SetBackgroundColor(FLinearColor::White);
        auto* Text = Tree->ConstructWidget<UTextBlock>(); Text->SetText(FText::FromString(Label));
        Text->SetFont(CelestUi::Font(14, true)); Text->SetColorAndOpacity(Primary ? CelestUi::Color(TEXT("082621")) : CelestUi::Ink());
        Button->AddChild(Text); Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 4, 0, 0));
        return Button;
    };
    AddButton(TEXT("LoginButton"), TEXT("Anmelden"), true);
    auto* Register = AddButton(TEXT("RegisterButton"), TEXT("Registrieren"), false);
    Cast<UVerticalBoxSlot>(Register->Slot)->SetPadding(FMargin(0, 10, 0, 0));
    Register->SetToolTipText(FText::FromString(TEXT("Registrierung über die Webseite – bald verfügbar.")));
    auto* Recovery = AddButton(TEXT("PasswordRecoveryButton"), TEXT("Passwort vergessen?"), false);
    auto RecoveryStyle = CelestUi::Button(false);
    RecoveryStyle.SetNormal(CelestUi::Rounded(FLinearColor::Transparent, 3, FLinearColor::Transparent, 0));
    RecoveryStyle.SetHovered(CelestUi::Rounded(CelestUi::Color(TEXT("182D40")), 3, FLinearColor::Transparent, 0));
    RecoveryStyle.SetPressed(CelestUi::Rounded(CelestUi::Color(TEXT("0B1826")), 3, FLinearColor::Transparent, 0));
    RecoveryStyle.SetNormalPadding(FMargin(8, 8)); RecoveryStyle.SetPressedPadding(FMargin(8, 8));
    Recovery->SetStyle(RecoveryStyle);
    Recovery->SetToolTipText(FText::FromString(TEXT("Passwort über die Webseite zurücksetzen – bald verfügbar.")));
    if (auto* Label = Cast<UTextBlock>(Recovery->GetChildAt(0)))
    { Label->SetFont(CelestUi::Font(11)); Label->SetColorAndOpacity(CelestUi::Muted()); }
    // Deliberate placeholders: no guessed URL, browser action or registration request.
    AddButton(TEXT("LogoutButton"), TEXT("Abmelden"), false)->SetVisibility(ESlateVisibility::Collapsed);
    AddText(TEXT("StatusText"), TEXT("Melde dich mit deinem Konto an."), 11, false, CelestUi::Muted(), FMargin(0, 16, 0, 0));
    TSet<FName> CurrentNames;
    Tree->ForEachWidget([Blueprint, &CurrentNames](UWidget* Widget)
    {
        CurrentNames.Add(Widget->GetFName());
        if (!Blueprint->WidgetVariableNameToGuidMap.Contains(Widget->GetFName()))
            Blueprint->OnVariableAdded(Widget->GetFName());
    });
    for (auto It = Blueprint->WidgetVariableNameToGuidMap.CreateIterator(); It; ++It)
        if (!CurrentNames.Contains(It.Key())) It.RemoveCurrent();
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    if (Blueprint->Status == BS_Error) return false;
    auto* Defaults = Cast<UCelestLoginWidget>(Blueprint->GeneratedClass->GetDefaultObject());
    if (!Defaults) return false;
    Defaults->PasswordRevealIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Icons/T_LucideEye.T_LucideEye"));
    Defaults->PasswordHideIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Icons/T_LucideEyeOff.T_LucideEyeOff"));
    if (!Defaults->PasswordRevealIcon || !Defaults->PasswordHideIcon) return false;
    Blueprint->MarkPackageDirty();
    FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone; Args.SaveFlags = SAVE_NoError;
    const auto Filename = FPackageName::LongPackageNameToFilename(Blueprint->GetOutermost()->GetName(), FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Blueprint->GetOutermost(), Blueprint, *Filename, Args);
#else
    return false;
#endif
}
