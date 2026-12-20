// Copyright 2026 the Tipsy contributors. MIT licence.
#include "TipsyView.h"

#include <Application.h>
#include <ControlLook.h>
#include <Dragger.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Window.h>

#include <algorithm>
#include <cmath>
#include <ctime>

#include "About.h"
#include "Constants.h"

using namespace tipsy;

static const char* const kMinusLabel = "\xE2\x88\x92";	// U+2212 MINUS SIGN
static const char* const kPlusLabel = "+";
static const bigtime_t kTickInterval = 1000000;

enum {
	kActionAdd,
	kActionRemove,
	kActionStartOver,
	kActionNone
};


static int64
Now()
{
	return (int64)time(NULL);
}


TipsyView::TipsyView()
	:
	BView(BRect(0, 0, 200, 100), "Tipsy", B_FOLLOW_NONE,
		B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
	fIsReplicant(false)
{
	_Init();

	float width, height;
	GetPreferredSize(&width, &height);
	ResizeTo(width, height);

	BRect bounds = Bounds();
	BDragger* dragger = new BDragger(
		BRect(bounds.right - 7, bounds.bottom - 7, bounds.right, bounds.bottom),
		this, B_FOLLOW_RIGHT | B_FOLLOW_BOTTOM);
	AddChild(dragger);
}


TipsyView::TipsyView(BMessage* archive)
	:
	BView(archive),
	fIsReplicant(true)
{
	_Init();
}


TipsyView::~TipsyView()
{
	delete fRunner;
}


void
TipsyView::_Init()
{
	fStamp = -1;
	fRunner = NULL;
	fPressed = kNoButton;
	fPressedInside = false;

	SetFont(be_plain_font);
	_UpdateMetrics();
	LoadState(fState);
	fStamp = StateFileStamp();
	fLines = _MakeLines();
}


BArchivable*
TipsyView::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, "TipsyView"))
		return NULL;
	return new TipsyView(archive);
}


status_t
TipsyView::Archive(BMessage* archive, bool deep) const
{
	// Deep, so the dragger (our only child) comes along: Tracker's shelf
	// finds it by its name, "_dragger_"
	status_t status = BView::Archive(archive, deep);
	// BArchivable already stored "class"; "add_on" tells the shelf which
	// executable to load the class from
	if (status == B_OK)
		status = archive->AddString("add_on", kAppSignature);
	return status;
}


void
TipsyView::AttachedToWindow()
{
	BView::AttachedToWindow();

	SetViewColor(B_TRANSPARENT_COLOR);
	SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	SetFont(be_plain_font);
	_UpdateMetrics();

	// The font may have changed since the replicant was archived
	float width, height;
	GetPreferredSize(&width, &height);
	if (Bounds().Width() != width || Bounds().Height() != height)
		ResizeTo(width, height);
	_LayoutButtons();

	_Refresh(true);

	BMessage tick(kMsgTick);
	fRunner = new BMessageRunner(BMessenger(this), &tick, kTickInterval);
}


void
TipsyView::DetachedFromWindow()
{
	delete fRunner;
	fRunner = NULL;
	BView::DetachedFromWindow();
}


void
TipsyView::_UpdateMetrics()
{
	BFont plain(be_plain_font);
	BFont bold(be_bold_font);
	BFont big(be_bold_font);
	big.SetSize(bold.Size() * 2.0f);

	font_height height;
	plain.GetHeight(&height);
	fLineHeight = ceilf(height.ascent + height.descent + height.leading);
	big.GetHeight(&height);
	fValueHeight = ceilf(height.ascent + height.descent + height.leading);

	fSpacing = ceilf(be_control_look->DefaultItemSpacing() / 2.0f);
	fInset = ceilf(be_control_look->DefaultItemSpacing());
	fButtonSize = ceilf(fLineHeight * 1.8f);

	// Wide enough for the longest text any state can show, so the view
	// never changes size while counting
	float width = big.StringWidth("0.000%");
	const char* texts[] = {
		"Estimated blood alcohol",
		"99 standard drinks",
		"No drinks counted",
		"Open Tipsy to set it up",
		"Back to zero in 99 h 59 min"
	};
	for (const char* text : texts)
		width = std::max(width, plain.StringWidth(text));
	for (int tier = 0; tier <= EffectTier(1.0); tier++) {
		for (int index = 0; index < kEffectsPerTier; index++)
			width = std::max(width, bold.StringWidth(EffectText(tier, index)));
	}
	fTextWidth = ceilf(width);
}


void
TipsyView::GetPreferredSize(float* _width, float* _height)
{
	float textHeight = fValueHeight + 4 * fLineHeight + 2 * fSpacing;
	float buttonsHeight = 2 * fButtonSize + fSpacing + 8;	// 8: the dragger
	if (_width != NULL)
		*_width = ceilf(fInset * 2 + fTextWidth + fInset + fButtonSize);
	if (_height != NULL)
		*_height = ceilf(fInset * 2 + std::max(textHeight, buttonsHeight));
}


void
TipsyView::FrameResized(float width, float height)
{
	_LayoutButtons();
	Invalidate();
}


void
TipsyView::_LayoutButtons()
{
	BRect bounds = Bounds();
	float left = bounds.right - fInset - fButtonSize;
	fPlusFrame.Set(left, bounds.top + fInset, left + fButtonSize,
		bounds.top + fInset + fButtonSize);
	fMinusFrame = fPlusFrame.OffsetByCopy(0, fButtonSize + fSpacing);
}


bool
TipsyView::_IsReady() const
{
	return fState.acceptedTerms && fState.profileSet;
}


TipsyView::Lines
TipsyView::_MakeLines() const
{
	Lines lines;
	if (!_IsReady()) {
		lines.value = "Tipsy";
		lines.label = fIsReplicant ? "Open Tipsy to set it up" : "Not set up yet";
		return lines;
	}

	Session session = fState.session;
	int64 now = Now();
	Reading reading = Evaluate(session, fState.profile, now);

	lines.value = FormatBac(reading.bac).c_str();
	lines.label = "Estimated blood alcohol";
	if (session.drinks > 0) {
		lines.effect = EffectText(reading.tier,
			EffectIndex(now - session.startTime));
		lines.drinks.SetToFormat(session.drinks == 1
			? "%d standard drink" : "%d standard drinks", (int)session.drinks);
		lines.countdown.SetToFormat("Back to zero in %s",
			FormatDuration(reading.hoursToZero).c_str());
	} else
		lines.drinks = "No drinks counted";
	return lines;
}


void
TipsyView::_Refresh(bool force)
{
	int64 stamp = StateFileStamp();
	if (force || stamp != fStamp) {
		LoadState(fState);
		fStamp = stamp;
		force = true;
	}

	// A session whose estimate reached zero is over: save that once
	bool ended = false;
	if (_IsReady() && fState.session.drinks > 0) {
		Session session = fState.session;
		Evaluate(session, fState.profile, Now(), &ended);
	}
	if (ended)
		_Modify(kActionNone);

	Lines lines = _MakeLines();
	if (force || ended || lines.value != fLines.value || lines.label != fLines.label
		|| lines.effect != fLines.effect || lines.drinks != fLines.drinks
		|| lines.countdown != fLines.countdown) {
		fLines = lines;
		Invalidate();
	}
}


void
TipsyView::_Modify(int action)
{
	// Read the file again first: another copy (the app, another replicant)
	// may have changed it since our last tick
	LoadState(fState);

	Session session = fState.session;
	Evaluate(session, fState.profile, Now());	// drops a finished session
	switch (action) {
		case kActionAdd:
			session = tipsy::AddDrink(session, Now());
			break;
		case kActionRemove:
			session = tipsy::RemoveDrink(session);
			break;
		case kActionStartOver:
			session = Session();
			break;
	}
	fState.session = session;
	SaveState(fState);
	fStamp = StateFileStamp();

	fLines = _MakeLines();
	Invalidate();
}


void
TipsyView::AddDrink()
{
	if (_IsReady())
		_Modify(kActionAdd);
}


void
TipsyView::RemoveDrink()
{
	if (_IsReady() && fState.session.drinks > 0)
		_Modify(kActionRemove);
}


void
TipsyView::StartOver()
{
	if (_IsReady() && fState.session.drinks > 0)
		_Modify(kActionStartOver);
}


bool
TipsyView::_IsEnabled(Button button) const
{
	if (!_IsReady())
		return false;
	if (button == kPlusButton)
		return fState.session.drinks < kMaxDrinks;
	if (button == kMinusButton)
		return fState.session.drinks > 0;
	return false;
}


TipsyView::Button
TipsyView::_ButtonAt(BPoint where) const
{
	if (fPlusFrame.Contains(where))
		return kPlusButton;
	if (fMinusFrame.Contains(where))
		return kMinusButton;
	return kNoButton;
}


void
TipsyView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = mix_color(text, background, 110);

	SetHighColor(background);
	FillRect(bounds);

	if (fIsReplicant) {
		// A replicant gets a frame of its own, so it stands out on the Desktop
		SetHighColor(tint_color(background, B_DARKEN_2_TINT));
		StrokeRect(bounds);
		SetHighColor(tint_color(background, B_LIGHTEN_2_TINT));
		StrokeLine(BPoint(bounds.left + 1, bounds.bottom - 1),
			BPoint(bounds.left + 1, bounds.top + 1));
		StrokeLine(BPoint(bounds.right - 1, bounds.top + 1));
	}

	SetDrawingMode(B_OP_ALPHA);
	SetLowColor(background);

	float x = bounds.left + fInset;
	float y = bounds.top + fInset;

	BFont big(be_bold_font);
	big.SetSize(big.Size() * 2.0f);
	font_height height;
	big.GetHeight(&height);
	SetFont(&big);
	SetHighColor(text);
	DrawString(fLines.value.String(), BPoint(x, y + ceilf(height.ascent)));
	y += fValueHeight;

	be_plain_font->GetHeight(&height);
	float ascent = ceilf(height.ascent);

	SetFont(be_plain_font);
	SetHighColor(dim);
	DrawString(fLines.label.String(), BPoint(x, y + ascent));
	y += fLineHeight + fSpacing;

	SetFont(be_bold_font);
	SetHighColor(text);
	DrawString(fLines.effect.String(), BPoint(x, y + ascent));
	y += fLineHeight + fSpacing;

	SetFont(be_plain_font);
	DrawString(fLines.drinks.String(), BPoint(x, y + ascent));
	y += fLineHeight;

	SetHighColor(dim);
	DrawString(fLines.countdown.String(), BPoint(x, y + ascent));

	SetDrawingMode(B_OP_COPY);
	_DrawButton(fPlusFrame, kPlusLabel, kPlusButton, updateRect);
	_DrawButton(fMinusFrame, kMinusLabel, kMinusButton, updateRect);
}


void
TipsyView::_DrawButton(BRect frame, const char* label, Button button,
	BRect updateRect)
{
	if (!frame.Intersects(updateRect))
		return;

	rgb_color base = ui_color(B_CONTROL_BACKGROUND_COLOR);
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	uint32 flags = 0;
	if (!_IsEnabled(button))
		flags |= BControlLook::B_DISABLED;
	if (fPressed == button && fPressedInside)
		flags |= BControlLook::B_ACTIVATED;

	BFont font(be_bold_font);
	font.SetSize(font.Size() * 1.4f);
	SetFont(&font);

	BRect rect(frame);
	be_control_look->DrawButtonFrame(this, rect, updateRect, base, background,
		flags);
	be_control_look->DrawButtonBackground(this, rect, updateRect, base, flags);
	// On the Desktop the control look draws labels white or black to stand
	// out against the Desktop colour, whatever colour is passed, unless
	// B_IGNORE_OUTLINE is set. The label is on a button face, not the Desktop.
	rgb_color textColor = ui_color(B_CONTROL_TEXT_COLOR);
	be_control_look->DrawLabel(this, label, rect, updateRect, base,
		flags | BControlLook::B_IGNORE_OUTLINE,
		BAlignment(B_ALIGN_CENTER, B_ALIGN_MIDDLE), &textColor);

	SetFont(be_plain_font);
}


void
TipsyView::MouseDown(BPoint where)
{
	int32 buttons = 0;
	if (Window()->CurrentMessage() != NULL)
		Window()->CurrentMessage()->FindInt32("buttons", &buttons);

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		_ShowContextMenu(where);
		return;
	}

	if (!fIsReplicant)
		MakeFocus(true);

	if (!_IsReady()) {
		// Nothing to count yet: a click opens the app so it can be set up
		if (fIsReplicant)
			_OpenApp(kMsgShowMain);
		return;
	}

	Button button = _ButtonAt(where);
	if (button == kNoButton || !_IsEnabled(button))
		return;

	fPressed = button;
	fPressedInside = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	Invalidate(button == kPlusButton ? fPlusFrame : fMinusFrame);
}


void
TipsyView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	if (fPressed == kNoButton)
		return;

	bool inside = _ButtonAt(where) == fPressed;
	if (inside != fPressedInside) {
		fPressedInside = inside;
		Invalidate(fPressed == kPlusButton ? fPlusFrame : fMinusFrame);
	}
}


void
TipsyView::MouseUp(BPoint where)
{
	if (fPressed == kNoButton)
		return;

	Button pressed = fPressed;
	bool inside = _ButtonAt(where) == pressed;
	fPressed = kNoButton;
	fPressedInside = false;
	Invalidate(pressed == kPlusButton ? fPlusFrame : fMinusFrame);

	if (!inside)
		return;
	if (pressed == kPlusButton)
		AddDrink();
	else
		RemoveDrink();
}


void
TipsyView::KeyDown(const char* bytes, int32 numBytes)
{
	if (numBytes == 1) {
		switch (bytes[0]) {
			case '+':
			case '=':
				AddDrink();
				return;
			case '-':
				RemoveDrink();
				return;
		}
	}
	BView::KeyDown(bytes, numBytes);
}


void
TipsyView::_ShowContextMenu(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu("Tipsy", false, false);

	BMenuItem* add = new BMenuItem("Add a drink", new BMessage(kMsgAddDrink));
	BMenuItem* remove = new BMenuItem("Remove a drink",
		new BMessage(kMsgRemoveDrink));
	BMenuItem* startOver = new BMenuItem("Start over",
		new BMessage(kMsgStartOver));
	add->SetEnabled(_IsEnabled(kPlusButton));
	remove->SetEnabled(_IsEnabled(kMinusButton));
	startOver->SetEnabled(_IsEnabled(kMinusButton));
	menu->AddItem(add);
	menu->AddItem(remove);
	menu->AddSeparatorItem();
	menu->AddItem(startOver);
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Settings" B_UTF8_ELLIPSIS,
		new BMessage(kMsgShowSettings)));
	if (fIsReplicant)
		menu->AddItem(new BMenuItem("Open Tipsy", new BMessage(kMsgShowMain)));

	BMenuItem* chosen = menu->Go(ConvertToScreen(where), false, true);
	uint32 what = chosen != NULL ? chosen->Message()->what : 0;
	delete menu;

	if (what != 0) {
		BMessage message(what);
		MessageReceived(&message);
	}
}


void
TipsyView::_OpenApp(uint32 what)
{
	BMessage message(what);
	if (!fIsReplicant && be_app != NULL) {
		be_app->PostMessage(&message);
		return;
	}

	// We run inside Tracker: talk to the app, starting it if needed
	BMessenger app(kAppSignature);
	if (app.IsValid())
		app.SendMessage(&message);
	else
		be_roster->Launch(kAppSignature, &message);
}


void
TipsyView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgTick:
			_Refresh(false);
			break;
		case B_ABOUT_REQUESTED:
			// From the dragger's menu, in Tracker
			ShowAboutWindow();
			break;
		case kMsgAddDrink:
			AddDrink();
			break;
		case kMsgRemoveDrink:
			RemoveDrink();
			break;
		case kMsgStartOver:
			StartOver();
			break;
		case kMsgStateChanged:
			_Refresh(true);
			break;
		case kMsgShowSettings:
		case kMsgShowMain:
			_OpenApp(message->what);
			break;
		default:
			BView::MessageReceived(message);
	}
}
