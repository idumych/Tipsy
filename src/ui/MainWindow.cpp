// Copyright 2026 the Tipsy contributors. MIT licence.
#include "MainWindow.h"

#include <Application.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Screen.h>

#include "Constants.h"
#include "State.h"
#include "TipsyView.h"


static BRect
UsableFrame(BRect frame)
{
	return frame.IsValid() ? frame : BRect(100, 100, 300, 300);
}


MainWindow::MainWindow(BRect frame)
	:
	BWindow(UsableFrame(frame), kAppName, B_TITLED_WINDOW,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS
			| B_QUIT_ON_WINDOW_CLOSE)
{
	BMenuBar* menuBar = new BMenuBar(Bounds(), "menu bar");

	BMenu* appMenu = new BMenu(kAppName);
	appMenu->AddItem(new BMenuItem("About Tipsy" B_UTF8_ELLIPSIS,
		new BMessage(B_ABOUT_REQUESTED)));
	appMenu->AddItem(new BMenuItem("Settings" B_UTF8_ELLIPSIS,
		new BMessage(kMsgShowSettings), ','));
	appMenu->AddSeparatorItem();
	appMenu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	appMenu->SetTargetForItems(be_app);
	menuBar->AddItem(appMenu);

	BMenu* drinksMenu = new BMenu("Drinks");
	drinksMenu->AddItem(new BMenuItem("Add a drink", new BMessage(kMsgAddDrink)));
	drinksMenu->AddItem(new BMenuItem("Remove a drink",
		new BMessage(kMsgRemoveDrink)));
	drinksMenu->AddSeparatorItem();
	drinksMenu->AddItem(new BMenuItem("Start over", new BMessage(kMsgStartOver)));
	menuBar->AddItem(drinksMenu);

	AddChild(menuBar);

	fView = new TipsyView();
	float menuHeight = menuBar->Frame().Height() + 1;
	fView->MoveTo(0, menuHeight);
	AddChild(fView);
	drinksMenu->SetTargetForItems(fView);

	ResizeTo(fView->Frame().Width(), fView->Frame().bottom);

	if (!frame.IsValid()) {
		CenterOnScreen();
	} else {
		// Keep a remembered position on screen
		BRect screen = BScreen(this).Frame();
		if (!screen.Contains(Frame().LeftTop()))
			CenterOnScreen();
	}

	fView->MakeFocus(true);
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgAddDrink:
		case kMsgRemoveDrink:
		case kMsgStartOver:
			PostMessage(message, fView);
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


bool
MainWindow::QuitRequested()
{
	TipsyState state;
	LoadState(state);
	state.mainFrame = Frame();
	SaveState(state);
	return true;
}
