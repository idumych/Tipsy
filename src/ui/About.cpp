/*
 * Copyright 2026 the Tipsy contributors. Distributed under the MIT licence.
 */
#include "About.h"

#if __has_include(<AboutWindow.h>)
#	include <AboutWindow.h>
#else
#	include <private/interface/AboutWindow.h>
#endif

#include "Constants.h"


void
ShowAboutWindow()
{
	BAboutWindow* about = new BAboutWindow(kAppName, kAppSignature);
	// Not AddCopyright(): it adds "All Rights Reserved", and Tipsy is MIT
	about->AddDescription(
		"Counts standard drinks and gives a rough estimate of your blood "
		"alcohol, for fun only: it cannot tell whether you are fit to drive.");
	about->AddExtraInfo(
		"\xC2\xA9 2026 the Tipsy contributors. Distributed under the MIT "
		"licence.\n\n"
		"Based on SoberUp, a Pebble watch app, "
		"\xC2\xA9 2014 AlumniLikeTurtles, MIT licence.");
	about->Show();
}
