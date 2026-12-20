// Copyright 2026 the Tipsy contributors. MIT licence.
#include "TermsWindow.h"

#include <Application.h>
#include <Button.h>
#include <ControlLook.h>
#include <LayoutBuilder.h>
#include <ScrollView.h>
#include <TextView.h>

#include "Constants.h"

static const char* const kTerms =
	"Tipsy estimates how much alcohol is in your blood from the standard "
	"drinks you count, your weight and your sex. It is a rough guess, meant "
	"for fun.\n\n"
	"It cannot tell whether you are drunk, impaired, or fit to drive, ride, "
	"swim or use machines. Never use it to decide that. Alcohol affects "
	"everyone differently, and your real level can be much higher than "
	"the estimate.\n\n"
	"Do not drink if you are under the legal drinking age, pregnant, or "
	"taking medicine that does not mix with alcohol. If someone has had far "
	"too much, call for medical help.\n\n"
	"Tipsy comes with no warranty of any kind. You use it at your own risk.";


TermsWindow::TermsWindow()
	:
	BWindow(BRect(0, 0, 400, 300), "Before you start", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_ASYNCHRONOUS_CONTROLS),
	fAnswered(false)
{
	BTextView* text = new BTextView("terms");
	text->SetText(kTerms);
	text->MakeEditable(false);
	text->SetWordWrap(true);
	text->SetStylable(false);
	text->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	text->SetInsets(be_control_look->DefaultLabelSpacing(),
		be_control_look->DefaultLabelSpacing(),
		be_control_look->DefaultLabelSpacing(),
		be_control_look->DefaultLabelSpacing());

	font_height height;
	be_plain_font->GetHeight(&height);
	float lineHeight = height.ascent + height.descent + height.leading;
	text->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 36,
		lineHeight * 19));

	BScrollView* scroll = new BScrollView("terms scroll", text, 0, false, true);

	BButton* quit = new BButton("quit", "Quit", new BMessage(kMsgDeclineTerms));
	BButton* accept = new BButton("accept", "Accept",
		new BMessage(kMsgAcceptTerms));

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.Add(scroll)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(quit)
			.Add(accept)
		.End();

	accept->MakeDefault(true);
	accept->MakeFocus(true);
	CenterOnScreen();
}


void
TermsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgAcceptTerms:
		case kMsgDeclineTerms:
			fAnswered = true;
			be_app->PostMessage(message->what);
			Quit();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


bool
TermsWindow::QuitRequested()
{
	// Closing the window without an answer means "not now"
	if (!fAnswered)
		be_app->PostMessage(kMsgDeclineTerms);
	return true;
}
