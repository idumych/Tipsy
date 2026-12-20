// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_MAIN_WINDOW_H
#define TIPSY_MAIN_WINDOW_H

#include <Window.h>

class TipsyView;


class MainWindow : public BWindow {
public:
								MainWindow(BRect frame);

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			TipsyView*			fView;
};

#endif	// TIPSY_MAIN_WINDOW_H
