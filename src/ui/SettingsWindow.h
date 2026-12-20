// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_SETTINGS_WINDOW_H
#define TIPSY_SETTINGS_WINDOW_H

#include <Window.h>

#include "State.h"

class BButton;
class BMenuField;
class BRadioButton;
class BTextControl;


class SettingsWindow : public BWindow {
public:
								SettingsWindow(BRect frame);

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			void				_ShowValues(const TipsyState& state);
			bool				_ReadWeight(double* kilograms) const;
			void				_Apply();
			void				_UpdateButtons();

			BTextControl*		fWeight;
			BMenuField*			fUnit;
			BRadioButton*		fFemale;
			BRadioButton*		fMale;
			BButton*			fDefaults;
			BButton*			fRevert;

			TipsyState			fOriginal;	// for Revert
			tipsy::WeightUnit	fShownUnit;
};

#endif	// TIPSY_SETTINGS_WINDOW_H
