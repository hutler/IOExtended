#include "IOActorHelp.h"
#include "Interfaces/IPluginManager.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/FileHelper.h"
#include "Styling/CoreStyle.h"
#include "UObject/Class.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

bool IOActorHelp::Read(const UClass& BuiltInClass, FString& English, FString& Russian)
{
	const FString File = IPluginManager::Get().FindPlugin(TEXT("IOExtended"))->GetBaseDir()
		/ TEXT("Resources/ActorHelp") / (BuiltInClass.GetName() + TEXT(".md"));
	FString Document;
	if (!FFileHelper::LoadFileToString(Document, *File))
		return false;
	Document.ReplaceInline(TEXT("\r"), TEXT(""));
	FString Header, Body;
	return Document.Split(TEXT("\n## English\n"), &Header, &Body)
		&& Body.Split(TEXT("\n## Русский\n"), &English, &Russian)
		&& !English.TrimStartAndEnd().IsEmpty() && !Russian.TrimStartAndEnd().IsEmpty();
}

namespace
{
TSharedRef<SWidget> HelpPage(const FString& Markdown)
{
	auto Page = SNew(SScrollBox);
	TArray<FString> Lines;
	Markdown.ParseIntoArrayLines(Lines, true);
	for (FString& Line : Lines)
	{
		const bool Heading = Line.RemoveFromStart(TEXT("### "));
		Page->AddSlot().Padding(8.f, Heading ? 8.f : 3.f, 8.f, 2.f)[
			SNew(STextBlock).Text(FText::FromString(Line)).WrapTextAt(414.f)
			.Font(FCoreStyle::GetDefaultFontStyle(Heading ? "Bold" : "Regular", 10))];
	}
	return Page;
}
}

TSharedRef<SWidget> IOActorHelp::MakeMenu(const UClass& BuiltInClass)
{
	FString English, Russian;
	if (!Read(BuiltInClass, English, Russian))
		return SNew(STextBlock).Text(NSLOCTEXT("IOExtended", "HelpMissing", "The installed plugin is missing this operator’s help file."));

	const bool RussianEditor = FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("ru");
	auto Pages = SNew(SWidgetSwitcher).WidgetIndex(RussianEditor ? 1 : 0)
		+ SWidgetSwitcher::Slot()[HelpPage(English)]
		+ SWidgetSwitcher::Slot()[HelpPage(Russian)];
	auto Languages = SNew(SHorizontalBox);
	Languages->AddSlot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("English")))
		.OnClicked_Lambda([Pages] { Pages->SetActiveWidgetIndex(0); return FReply::Handled(); })];
	Languages->AddSlot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Русский")))
		.OnClicked_Lambda([Pages] { Pages->SetActiveWidgetIndex(1); return FReply::Handled(); })];
	return SNew(SBox).WidthOverride(458.f).MaxDesiredHeight(420.f)[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[
			SNew(STextBlock).Text(BuiltInClass.GetDisplayNameText()).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))]
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 0.f)[Languages]
		+ SVerticalBox::Slot().FillHeight(1.f)[Pages]];
}
