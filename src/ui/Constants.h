// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_CONSTANTS_H
#define TIPSY_CONSTANTS_H

#include <SupportDefs.h>

#define TIPSY_APP_SIGNATURE "application/x-vnd.idumych-Tipsy"

static const char* const kAppName = "Tipsy";
static const char* const kAppSignature = TIPSY_APP_SIGNATURE;
static const char* const kSettingsFileName = "Tipsy_settings";

enum {
	kMsgAddDrink		= 'Tadd',
	kMsgRemoveDrink		= 'Trem',
	kMsgStartOver		= 'Tnew',
	kMsgShowSettings	= 'Tset',
	kMsgShowMain		= 'Tmai',
	kMsgTick			= 'Ttik',
	kMsgStateChanged	= 'Tchg',	// broadcast by the app after it saved the state
	kMsgAcceptTerms		= 'Tacc',
	kMsgDeclineTerms	= 'Tdec'
};

#endif	// TIPSY_CONSTANTS_H
