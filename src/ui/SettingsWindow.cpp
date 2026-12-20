// Copyright 2026 the Tipsy contributors. MIT licence.
#include "SettingsWindow.h"

#include <Box.h>
#include <Button.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <StringView.h>
#include <TextControl.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "Constants.h"

using namespace tipsy;

enum {
	kMsgWeightChanged	= 'Swgt',
	kMsgKilograms		= 'Skg ',
	kMsgPounds			= 'Slb ',
	kMsgFemale			= 'Ssxf',
	kMsgMale			= 'Ssxm',
	kMsgDefaults		= 'Sdef',
	kMsgRevert			= 'Srev'
};

static const double kMinimumKilograms = 20.0;
static const double kMaximumKilograms = 400.0;


static BString
FormatWeight(double kilograms, WeightUnit unit)
{
	double value = unit == kPounds ? KilogramsToPounds(kilograms) : kilograms;
	BString text;
	if (fabs(value - round(value)) < 0.05)
		text.SetToFormat("%.0f", round(value));
	else
		text.SetToFormat("%.1f", value);
	return text;
}


static TipsyState
DefaultState()
{
	// Female is the default: it gives the higher of the two estimates
	return TipsyState();
}


SettingsWindow::SettingsWindow(BRect frame)
	:
	BWindow(frame.IsValid() ? frame : BRect(100, 100, 400, 300), "Settings",
		B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS
			| B_CLOSE_ON_ESCAPE)
{
	fWeight = new BTextControl("weight", "Weight:", "", NULL);
	fWeight->SetModificationMessage(new BMessage(kMsgWeightChanged));
	BTextView* textView = fWeight->TextView();
	for (uint32 c = 0; c < 256; c++) {
		if (!(c >= '0' && c <= '9') && c != '.' && c != ',')
			textView->DisallowChar(c);
	}
	textView->SetMaxBytes(6);

	BPopUpMenu* unitMenu = new BPopUpMenu("unit");
	unitMenu->AddItem(new BMenuItem("kilograms", new BMessage(kMsgKilograms)));
	unitMenu->AddItem(new BMenuItem("pounds", new BMessage(kMsgPounds)));
	// Size the field for "kilograms", the longer choice, so the window keeps
	// its width when the unit changes (the real choice is marked further down)
	unitMenu->ItemAt(0)->SetMarked(true);
	fUnit = new BMenuField("unit", NULL, unitMenu);
	fUnit->SetExplicitMinSize(BSize(fUnit->PreferredSize().width,
		B_SIZE_UNSET));

	fFemale = new BRadioButton("female", "Female", new BMessage(kMsgFemale));
	fMale = new BRadioButton("male", "Male", new BMessage(kMsgMale));

	BBox* sexBox = new BBox("sex");
	sexBox->SetLabel("Estimate for");
	BLayoutBuilder::Group<>(sexBox, B_VERTICAL, 0)
		.SetInsets(B_USE_DEFAULT_SPACING, B_USE_BIG_SPACING,
			B_USE_DEFAULT_SPACING, B_USE_DEFAULT_SPACING)
		.Add(fFemale)
		.Add(fMale);

	BStringView* note = new BStringView("note",
		"One standard drink is 10 g of alcohol.");

	fDefaults = new BButton("defaults", "Defaults", new BMessage(kMsgDefaults));
	fRevert = new BButton("revert", "Revert", new BMessage(kMsgRevert));

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGrid()
			.Add(fWeight->CreateLabelLayoutItem(), 0, 0)
			.Add(fWeight->CreateTextViewLayoutItem(), 1, 0)
			.Add(fUnit, 2, 0)
		.End()
		.Add(sexBox)
		.Add(note)
		.AddGroup(B_HORIZONTAL)
			.Add(fDefaults)
			.AddGlue()
			.Add(fRevert)
		.End();

	LoadState(fOriginal);
	_ShowValues(fOriginal);

	if (!frame.IsValid())
		CenterOnScreen();
	fWeight->MakeFocus(true);
}


void
SettingsWindow::_ShowValues(const TipsyState& state)
{
	fShownUnit = state.unit;
	fWeight->SetText(FormatWeight(state.profile.weightKg, state.unit));
	fWeight->MarkAsInvalid(false);
	fUnit->Menu()->ItemAt(state.unit == kPounds ? 1 : 0)->SetMarked(true);
	(state.profile.sex == kMale ? fMale : fFemale)->SetValue(B_CONTROL_ON);
	_UpdateButtons();
}


bool
SettingsWindow::_ReadWeight(double* kilograms) const
{
	BString text(fWeight->Text());
	text.ReplaceAll(',', '.');
	char* end = NULL;
	double value = strtod(text.String(), &end);
	if (text.IsEmpty() || end == NULL || *end != '\0')
		return false;

	if (fShownUnit == kPounds)
		value = PoundsToKilograms(value);
	if (value < kMinimumKilograms || value > kMaximumKilograms)
		return false;

	*kilograms = value;
	return true;
}


void
SettingsWindow::_Apply()
{
	double kilograms;
	bool valid = _ReadWeight(&kilograms);
	fWeight->MarkAsInvalid(!valid);
	if (!valid)
		return;

	TipsyState state;
	LoadState(state);
	// Unit conversions round the shown number: keep the stored weight unless
	// the user really changed it
	if (fabs(state.profile.weightKg - kilograms) >= 0.05)
		state.profile.weightKg = kilograms;
	state.profile.sex = fMale->Value() == B_CONTROL_ON ? kMale : kFemale;
	state.unit = fShownUnit;
	state.profileSet = true;
	SaveState(state);

	_UpdateButtons();
}


void
SettingsWindow::_UpdateButtons()
{
	double kilograms = -1;
	_ReadWeight(&kilograms);
	Sex sex = fMale->Value() == B_CONTROL_ON ? kMale : kFemale;

	TipsyState defaults = DefaultState();
	fDefaults->SetEnabled(fabs(kilograms - defaults.profile.weightKg) >= 0.05
		|| sex != defaults.profile.sex || fShownUnit != defaults.unit);
	fRevert->SetEnabled(fabs(kilograms - fOriginal.profile.weightKg) >= 0.05
		|| sex != fOriginal.profile.sex || fShownUnit != fOriginal.unit);
}


void
SettingsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgWeightChanged:
		case kMsgFemale:
		case kMsgMale:
			_Apply();
			break;

		case kMsgKilograms:
		case kMsgPounds:
		{
			WeightUnit unit = message->what == kMsgPounds ? kPounds : kKilograms;
			if (unit == fShownUnit)
				break;
			// Show the same weight in the new unit
			double kilograms;
			bool valid = _ReadWeight(&kilograms);
			fShownUnit = unit;
			if (valid)
				fWeight->SetText(FormatWeight(kilograms, unit));
			_Apply();
			break;
		}

		case kMsgDefaults:
		{
			TipsyState defaults = DefaultState();
			TipsyState state;
			LoadState(state);
			state.profile = defaults.profile;
			state.unit = defaults.unit;
			_ShowValues(state);
			_Apply();
			break;
		}

		case kMsgRevert:
			_ShowValues(fOriginal);
			_Apply();
			break;

		default:
			BWindow::MessageReceived(message);
	}
}


bool
SettingsWindow::QuitRequested()
{
	// Closing the window keeps what it shows, so a first run that only looked
	// at the defaults is set up too
	_Apply();

	TipsyState state;
	LoadState(state);
	state.settingsFrame = Frame();
	SaveState(state);
	return true;
}
