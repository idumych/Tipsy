// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_TERMS_WINDOW_H
#define TIPSY_TERMS_WINDOW_H

#include <Window.h>


// Shown once, before first use: Tipsy is a rough guess for entertainment, not
// a way to decide whether anyone is fit to drive.
class TermsWindow : public BWindow {
public:
								TermsWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			bool				fAnswered;
};

#endif	// TIPSY_TERMS_WINDOW_H
