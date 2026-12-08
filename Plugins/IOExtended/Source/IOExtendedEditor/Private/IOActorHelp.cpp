#include "IOActorHelp.h"
#include "IOExtendedComponent.h"
#include "IOLogicActors.h"
#include "IOVariables.h"
#include "Internationalization/PolyglotTextData.h"
#include "Internationalization/TextLocalizationManager.h"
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
FString FirstSentence(const FString& Page)
{
	const FString Intro = Page.TrimStart();
	const int32 End = Intro.Find(TEXT(". "));
	const int32 Break = Intro.Find(TEXT("\n"));
	if (End != INDEX_NONE && (Break == INDEX_NONE || End < Break))
		return Intro.Left(End + 1);
	return Break == INDEX_NONE ? Intro : Intro.Left(Break);
}

FString PlacementText(const UClass& Class, const UIOExtendedComponent& IO, const FString& Page, bool Russian)
{
	TArray<FString> Inputs;
	for (FName Port : IO.Inputs)
	{
		const auto Type = IO.InputTypes.FindRef(Port);
		Inputs.Add(Type == EIOValueType::None ? Port.ToString() : FString::Printf(TEXT("%s(%s)"),
			*Port.ToString(), *StaticEnum<EIOValueType>()->GetNameStringByValue(static_cast<int64>(Type))));
	}
	TArray<FString> Outputs;
	for (FName Port : IO.Outputs)
		Outputs.Add(Port.ToString());

	FString ReadHint;
	if (&Class == AIOVariables::StaticClass())
	{
		Inputs = Russian
			? TArray<FString>{TEXT("Set.<имя>(тип переменной)"), TEXT("Add.<имя>(Integer/Float)"), TEXT("Toggle.<имя> для Bool")}
			: TArray<FString>{TEXT("Set.<name>(variable type)"), TEXT("Add.<name>(Integer/Float)"), TEXT("Toggle.<name> for Bool")};
		Outputs.Add(Russian ? TEXT("Changed.<имя>") : TEXT("Changed.<name>"));
		ReadHint = Russian ? TEXT("\nЧтение — Get Variable в Blueprint или Value source → Variable в связи.")
			: TEXT("\nRead via Get Variable in Blueprint or Value source → Variable on a connection.");
	}
	if (&Class == AIOCase::StaticClass())
		Outputs.Add(Russian ? TEXT("Case.<имя>") : TEXT("Case.<name>"));

	const FString None = Russian ? TEXT("нет") : TEXT("none");
	return FString::Printf(TEXT("%s\n%s — %s\n%s — %s%s"), *FirstSentence(Page),
		Russian ? TEXT("Входы") : TEXT("Inputs"), Inputs.IsEmpty() ? *None : *FString::Join(Inputs, TEXT(", ")),
		Russian ? TEXT("Выходы") : TEXT("Outputs"), Outputs.IsEmpty() ? *None : *FString::Join(Outputs, TEXT(", ")), *ReadHint);
}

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

void IOActorHelp::RegisterPlacementTooltips(TConstArrayView<UClass*> Classes)
{
	TArray<FPolyglotTextData> Translations;
	for (UClass* Class : Classes)
	{
		const auto* IO = Cast<UIOExtendedComponent>(Class->GetDefaultObject()->GetDefaultSubobjectByName(TEXT("IO")));
		FString English, Russian;
		if (!IO || !Read(*Class, English, Russian))
			continue;

		// Native Place Actors entries read the factory's default actor class tooltip.
		const FString Source = PlacementText(*Class, *IO, English, false);
		Class->SetMetaData(TEXT("ToolTip"), *Source);
		auto& Translation = Translations.Emplace_GetRef(ELocalizedTextSourceCategory::Editor, TEXT("UObjectToolTips"),
			Class->GetFullGroupName(false), Source, TEXT("en"));
		Translation.AddLocalizedString(TEXT("ru"), PlacementText(*Class, *IO, Russian, true));
	}
	FTextLocalizationManager::Get().RegisterPolyglotTextData(Translations);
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
