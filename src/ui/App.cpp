// Tipsy: count standard drinks and see a rough estimate of your blood alcohol,
// in a window or as a replicant on the Desktop.
//
// Copyright 2026 the Tipsy contributors. MIT licence.
#include <Application.h>
#include <ControlLook.h>
#include <Messenger.h>
#include <Screen.h>
#include <Window.h>

#include "About.h"
#include "Constants.h"
#include "MainWindow.h"
#include "SettingsWindow.h"
#include "State.h"
#include "TermsWindow.h"


class TipsyApp : public BApplication {
public:
								TipsyApp();

	virtual	void				ReadyToRun();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();

private:
			void				_ShowMain();
			void				_ShowSettings();
			bool				_TermsAccepted();
			void				_AskForTerms();
	static	void				_Activate(BMessenger& messenger);

			BMessenger			fMain;
			BMessenger			fSettings;
			BMessenger			fTerms;
			bool				fSettingsAfterTerms;
};


TipsyApp::TipsyApp()
	:
	BApplication(kAppSignature),
	fSettingsAfterTerms(false)
{
}


void
TipsyApp::_Activate(BMessenger& messenger)
{
	BLooper* looper = NULL;
	messenger.Target(&looper);
	BWindow* window = dynamic_cast<BWindow*>(looper);
	if (window != NULL && window->Lock()) {
		window->Activate();
		window->Unlock();
	}
}


bool
TipsyApp::_TermsAccepted()
{
	TipsyState state;
	LoadState(state);
	return state.acceptedTerms;
}


void
TipsyApp::_AskForTerms()
{
	if (fTerms.IsValid()) {
		_Activate(fTerms);
		return;
	}
	TermsWindow* window = new TermsWindow();
	fTerms = BMessenger(window);
	window->Show();
}


void
TipsyApp::ReadyToRun()
{
	if (!_TermsAccepted()) {
		_AskForTerms();
		return;
	}

	// A replicant may have launched us with "Settings…" or "Open Tipsy",
	// which arrives before ReadyToRun(): keep the window it asked for in front
	bool settingsAsked = fSettings.IsValid();
	if (!fMain.IsValid())
		_ShowMain();

	TipsyState state;
	LoadState(state);
	if (!state.profileSet || settingsAsked)
		_ShowSettings();
}


void
TipsyApp::_ShowMain()
{
	if (fMain.IsValid()) {
		_Activate(fMain);
		return;
	}

	TipsyState state;
	LoadState(state);
	MainWindow* window = new MainWindow(state.mainFrame);
	fMain = BMessenger(window);
	window->Show();
}


void
TipsyApp::_ShowSettings()
{
	if (fSettings.IsValid()) {
		_Activate(fSettings);
		return;
	}

	TipsyState state;
	LoadState(state);
	SettingsWindow* window = new SettingsWindow(state.settingsFrame);
	fSettings = BMessenger(window);

	// The first time, put it beside the main window rather than on top of it
	BLooper* looper = NULL;
	fMain.Target(&looper);
	BWindow* main = dynamic_cast<BWindow*>(looper);
	if (!state.settingsFrame.IsValid() && main != NULL && main->Lock()) {
		BRect mainFrame = main->Frame();
		main->Unlock();
		if (window->Lock()) {
			float spacing = be_control_look->DefaultItemSpacing() * 2;
			window->MoveTo(mainFrame.right + spacing, mainFrame.top);
			BRect screen = BScreen(window).Frame();
			if (window->Frame().right > screen.right)
				window->MoveTo(mainFrame.left - spacing - window->Frame().Width(),
					mainFrame.top);
			window->Unlock();
		}
	}
	window->Show();
}


void
TipsyApp::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgShowMain:
		case kMsgShowSettings:
			if (!_TermsAccepted()) {
				fSettingsAfterTerms = message->what == kMsgShowSettings;
				_AskForTerms();
				break;
			}
			_ShowMain();
			if (message->what == kMsgShowSettings)
				_ShowSettings();
			break;

		case kMsgAcceptTerms:
		{
			TipsyState state;
			LoadState(state);
			state.acceptedTerms = true;
			SaveState(state);

			_ShowMain();
			if (!state.profileSet || fSettingsAfterTerms)
				_ShowSettings();
			break;
		}

		case kMsgDeclineTerms:
			if (!fMain.IsValid())
				PostMessage(B_QUIT_REQUESTED);
			break;

		default:
			BApplication::MessageReceived(message);
	}
}


void
TipsyApp::AboutRequested()
{
	ShowAboutWindow();
}


int
main()
{
	TipsyApp app;
	app.Run();
	return 0;
}
