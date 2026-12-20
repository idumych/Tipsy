// The state Tipsy keeps between runs: the profile, the current drinking
// session and window positions. It lives in one settings file that the app and
// every replicant read, so a drink added on the desktop shows up in the app
// window and the other way round.
//
// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_STATE_H
#define TIPSY_STATE_H

#include <Rect.h>
#include <SupportDefs.h>

#include "Estimate.h"

struct TipsyState {
	tipsy::Profile		profile;
	tipsy::WeightUnit	unit = tipsy::kKilograms;
	tipsy::Session		session;
	bool				acceptedTerms = false;
	bool				profileSet = false;	// the user saved settings at least once
	BRect				mainFrame;			// invalid until the window was moved
	BRect				settingsFrame;
};

// Reads the settings file; missing or unreadable fields keep their defaults.
// Returns false when there is no settings file yet.
bool LoadState(TipsyState& state);
status_t SaveState(const TipsyState& state);

// Something that changes whenever the settings file is rewritten, for cheap
// polling: modification time and size. 0 if the file doesn't exist.
int64 StateFileStamp();

#endif	// TIPSY_STATE_H
