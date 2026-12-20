// The counter itself: the estimate, what it feels like, the drinks and the
// time back to zero, with buttons to add and remove a drink. The app window
// shows one, and its dragger puts a copy (a replicant) on the Desktop, where it
// runs inside Tracker. Every copy reads the same settings file, so they agree.
//
// Copyright 2026 the Tipsy contributors. MIT licence.
#ifndef TIPSY_VIEW_H
#define TIPSY_VIEW_H

#include <String.h>
#include <View.h>

#include "State.h"

class BMessageRunner;


class _EXPORT TipsyView : public BView {
public:
								TipsyView();
								TipsyView(BMessage* archive);
	virtual						~TipsyView();

	static	BArchivable*		Instantiate(BMessage* archive);
	virtual	status_t			Archive(BMessage* archive, bool deep = true) const;

	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				GetPreferredSize(float* width, float* height);
	virtual	void				FrameResized(float width, float height);

			void				AddDrink();
			void				RemoveDrink();
			void				StartOver();

private:
	enum Button {
		kNoButton = 0,
		kPlusButton,
		kMinusButton
	};

	struct Lines {
		BString					value;		// "0.084%"
		BString					label;		// "Estimated blood alcohol"
		BString					effect;		// "Disinhibition"
		BString					drinks;		// "4 standard drinks"
		BString					countdown;	// "Back to zero in 4 h 56 min"
	};

			void				_Init();
			void				_UpdateMetrics();
			void				_LayoutButtons();
			void				_Refresh(bool force);
			Lines				_MakeLines() const;
			bool				_IsReady() const;
			void				_Modify(int action);
			void				_DrawButton(BRect frame, const char* label,
									Button button, BRect updateRect);
			Button				_ButtonAt(BPoint where) const;
			bool				_IsEnabled(Button button) const;
			void				_ShowContextMenu(BPoint where);
			void				_OpenApp(uint32 what);

			TipsyState			fState;
			int64				fStamp;
			Lines				fLines;
			BMessageRunner*		fRunner;
			bool				fIsReplicant;

			Button				fPressed;
			bool				fPressedInside;

			BRect				fPlusFrame;
			BRect				fMinusFrame;
			float				fInset;
			float				fSpacing;
			float				fButtonSize;
			float				fTextWidth;
			float				fLineHeight;
			float				fValueHeight;
};

#endif	// TIPSY_VIEW_H
