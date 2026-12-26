/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Randomizer for R5: a password, how strong it is, and what is in it.
 */


#include <Application.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <Clipboard.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Slider.h>
#include <StringView.h>

#include <AboutPanel.h>
#include <AccentButton.h>
#include <Card.h>
#include <ChromeView.h>
#include <PasswordControl.h>
#include <R5Icons.h>
#include <R5Security.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include <math.h>

#include <algorithm>
#include <string>

#include "AppParts.h"
#include "Password.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Randomizer"


using namespace BAppearanceKit;


const char* const kAppName = "Randomizer";
static const char* const kSignature = "application/x-vnd.kazenyuk-randomizer";
static const char* const kSettingsFile = "Randomizer_settings";

// The names of Randomizer 1.2.2, so its settings stay.
static const char* const kLengthField = "PassLength";
static const char* const kCapitalsField = "UpperCaseCB";
static const char* const kNumbersField = "NumCB";
static const char* const kSymbolsField = "SpecSymbCB";
static const char* const kPlaceField = "WinOrigin";
static const char* const kLookalikesField = "NoLookalikes";

// Tells programs that keep what is copied, such as ClipUp, to leave this one
// out. KDE's programs and KeePassXC use the same field.
static const char* const kSecretField = "x-kde-passwordManagerHint";
static const char* const kSecretValue = "secret";

static const bigtime_t kCopiedTime = 1500000;

enum {
	kMsgNew = 'rznw',
	kMsgCopy = 'rzcp',
	kMsgCopied = 'rzcd',
	kMsgLength = 'rzln',
	kMsgKinds = 'rzkd',
	kMsgMore = 'rzmr',
	kMsgAbout = 'rzab'
};


static bool
random_bytes(void* buffer, size_t size)
{
	return BSecurityKit::BRandom::Fill(buffer, size) == B_OK;
}


// The password in groups of four, so that it is easy to type over. The gap
// is not part of the password.
class PasswordView : public BView {
public:
	PasswordView()
		:
		BView("password", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	}

	virtual ~PasswordView()
	{
		SetPassword("");
	}

	void SetPassword(const std::string& password)
	{
		if (!fPassword.empty()) {
			BSecurityKit::BSecureBuffer::WipeMemory(&fPassword[0],
				fPassword.size());
		}
		fPassword = password;
		Invalidate();
	}

	virtual BSize MinSize()
	{
		return BSize(px(350), px(64));
	}

	virtual BSize MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, px(64));
	}

	virtual BSize PreferredSize()
	{
		return MinSize();
	}

	virtual void Draw(BRect updateRect)
	{
		const size_t groups = (fPassword.size() + 3) / 4;
		if (groups == 0)
			return;
		const size_t perLine = groups <= 5 ? 5 : 6;
		const size_t lines = (groups + perLine - 1) / perLine;
		BFont font(be_fixed_font);
		font.SetFace(B_BOLD_FACE);
		font.SetSize(be_plain_font->Size() * (lines == 1 ? 1.85f : 1.3f));
		SetFont(&font);
		SetHighUIColor(B_DOCUMENT_TEXT_COLOR);
		SetLowUIColor(B_DOCUMENT_BACKGROUND_COLOR);
		font_height height;
		font.GetHeight(&height);
		const float line = ceilf((height.ascent + height.descent) * 1.1f);
		const float character = font.StringWidth("m");
		const float gap = roundf(character * 0.8f);
		const BRect bounds = Bounds();
		float y = roundf((bounds.Height() - line * lines) / 2 + height.ascent);
		for (size_t first = 0; first < groups; first += perLine, y += line) {
			const size_t start = first * 4;
			const size_t count = std::min(perLine * 4,
				fPassword.size() - start);
			const float width = count * character + (count - 1) / 4 * gap;
			float x = roundf((bounds.Width() - width) / 2);
			for (size_t i = start; i < start + count; i += 4) {
				const size_t length = std::min((size_t)4, start + count - i);
				DrawString(fPassword.data() + i, length, BPoint(x, y));
				x += length * character + gap;
			}
		}
	}

private:
	std::string fPassword;
};


class RandomizerWindow : public BWindow {
public:
								RandomizerWindow();
	virtual						~RandomizerWindow();

	virtual	void				Show();
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			BCheckBox*			_AddKind(BGroupLayout* group,
									const char* label, bool on);
			unsigned			_Flags() const;
			void				_New();
			void				_Copy();
			void				_ShowMenu();
			void				_Load();
			void				_Save();

			std::string			fPassword;
			BChromeView*		fContent;
			PasswordView*		fView;
			BPasswordStrengthBar* fBar;
			BStringView*		fStrength;
			BSlider*			fLength;
			BStringView*		fNumber;
			BCheckBox*			fCapitals;
			BCheckBox*			fNumbers;
			BCheckBox*			fSymbols;
			BCheckBox*			fLookalikes;
			BToolButton*		fMore;
			BAccentButton*		fCopy;
			BMessageRunner*		fRunner;
};


RandomizerWindow::RandomizerWindow()
	:
	BWindow(BRect(0, 0, 10, 10), kAppName, B_TITLED_WINDOW,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_ASYNCHRONOUS_CONTROLS | B_QUIT_ON_WINDOW_CLOSE),
	fRunner(NULL)
{
	fContent = new BChromeView("content", B_VERTICAL);
	fView = new PasswordView;
	fBar = new BPasswordStrengthBar("strength");
	fStrength = new BStringView("strength text", "");
	fStrength->SetFont(be_bold_font);
	fStrength->SetAlignment(B_ALIGN_CENTER);
	fStrength->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	BCard* const card = new BCard("password card", B_CARD_DOCUMENT);
	BLayoutBuilder::Group<>(card, B_VERTICAL, px(6))
		.SetInsets(px(14), px(12), px(14), px(12))
		.Add(fView)
		.Add(fBar)
		.Add(fStrength);

	BStringView* const label = new BStringView("length label",
		B_TRANSLATE("Length"));
	label->SetFont(be_bold_font);
	fLength = new BSlider("length", NULL, new BMessage(kMsgLength),
		kShortestPassword, kLongestPassword, B_HORIZONTAL);
	fLength->SetModificationMessage(new BMessage(kMsgLength));
	fLength->SetToolTip(B_TRANSLATE("How many characters"));
	fNumber = new BStringView("number", "");
	fNumber->SetFont(be_bold_font);
	fNumber->SetAlignment(B_ALIGN_RIGHT);
	fNumber->SetExplicitSize(BSize(px(22), B_SIZE_UNSET));

	BGroupView* const kinds = new BGroupView(B_VERTICAL, px(5));
	kinds->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fCapitals = _AddKind(kinds->GroupLayout(), B_TRANSLATE("Capital letters"),
		true);
	fNumbers = _AddKind(kinds->GroupLayout(), B_TRANSLATE("Numbers"), true);
	fSymbols = _AddKind(kinds->GroupLayout(), B_TRANSLATE("Symbols"), false);
	fSymbols->SetToolTip("!@#$%^&*");
	fLookalikes = _AddKind(kinds->GroupLayout(),
		B_TRANSLATE("Leave out l, I, 0 and O"), true);

	fMore = new BToolButton("more", R5_GLYPH_MORE, new BMessage(kMsgMore));
	fMore->SetToolTip(B_TRANSLATE("More"));
	BButton* const again = new BButton("new", B_TRANSLATE("New password"),
		new BMessage(kMsgNew));
	fCopy = new BAccentButton("copy", B_TRANSLATE("Copy"),
		new BMessage(kMsgCopy));
	// Room for "Copied", so that nothing moves.
	fCopy->SetExplicitMinSize(BSize(std::max(fCopy->PreferredSize().width,
		be_bold_font->StringWidth(B_TRANSLATE("Copied")) + px(32)),
		B_SIZE_UNSET));

	BLayoutBuilder::Group<>(fContent->GroupLayout())
		.SetInsets(px(16))
		.Add(card)
		.AddStrut(px(12))
		.AddGroup(B_HORIZONTAL, px(10))
			.Add(label)
			.Add(fLength)
			.Add(fNumber)
			.End()
		.AddStrut(px(10))
		.Add(kinds)
		.AddStrut(px(14))
		.AddGroup(B_HORIZONTAL, px(8))
			.Add(fMore)
			.AddGlue()
			.Add(again)
			.Add(fCopy);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(fContent);
	SetDefaultButton(fCopy);

	AddShortcut('C', B_COMMAND_KEY, new BMessage(kMsgCopy));
	AddShortcut('N', B_COMMAND_KEY, new BMessage(kMsgNew));

	ResizeToPreferred();
	CenterOnScreen();
	_Load();
	_New();
	fCopy->MakeFocus(true);
}


RandomizerWindow::~RandomizerWindow()
{
	delete fRunner;
	if (!fPassword.empty()) {
		BSecurityKit::BSecureBuffer::WipeMemory(&fPassword[0],
			fPassword.size());
	}
}


BCheckBox*
RandomizerWindow::_AddKind(BGroupLayout* group, const char* label, bool on)
{
	BCheckBox* const box = new BCheckBox(label, label,
		new BMessage(kMsgKinds));
	box->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
	group->AddView(box);
	return box;
}


void
RandomizerWindow::Show()
{
	BWindow::Show();
	BView* const parts[] = { fContent };
	show_glass(this, parts, 1);
}


bool
RandomizerWindow::QuitRequested()
{
	_Save();
	return true;
}


void
RandomizerWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgLength:
		{
			// While the knob is dragged, only when the number changes.
			BString number;
			number << fLength->Value();
			if (number != fNumber->Text())
				_New();
			break;
		}
		case kMsgKinds:
		case kMsgNew:
			_New();
			break;
		case kMsgCopy:
			_Copy();
			break;
		case kMsgCopied:
			fCopy->SetLabel(B_TRANSLATE("Copy"));
			break;
		case kMsgMore:
			_ShowMenu();
			break;
		case kMsgAbout:
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


unsigned
RandomizerWindow::_Flags() const
{
	return (fCapitals->Value() == B_CONTROL_ON ? kCapitals : 0)
		| (fNumbers->Value() == B_CONTROL_ON ? kNumbers : 0)
		| (fSymbols->Value() == B_CONTROL_ON ? kSymbols : 0)
		| (fLookalikes->Value() == B_CONTROL_ON ? kNoLookalikes : 0);
}


void
RandomizerWindow::_New()
{
	const int length = fLength->Value();
	BString number;
	number << length;
	fNumber->SetText(number);
	if (!fPassword.empty()) {
		BSecurityKit::BSecureBuffer::WipeMemory(&fPassword[0],
			fPassword.size());
	}
	const bool made = make_password(length, _Flags(), random_bytes,
		&fPassword);
	fView->SetPassword(fPassword);
	fCopy->SetEnabled(made);
	if (!made) {
		fBar->SetStrength(0);
		fStrength->SetText("");
		warn(B_TRANSLATE("R5 cannot give random numbers now, so there is no "
			"password."));
		return;
	}
	const int strength = password_strength(password_bits(length, _Flags()));
	fBar->SetStrength(strength);
	static const char* const kNames[] = { B_TRANSLATE_MARK("Weak"),
		B_TRANSLATE_MARK("Fair"), B_TRANSLATE_MARK("Strong"),
		B_TRANSLATE_MARK("Very strong") };
	fStrength->SetText(B_TRANSLATE_NOCOLLECT(kNames[strength - 1]));
}


void
RandomizerWindow::_Copy()
{
	if (fPassword.empty())
		return;
	status_t status = B_ERROR;
	if (be_clipboard->Lock()) {
		be_clipboard->Clear();
		BMessage* const clip = be_clipboard->Data();
		if (clip != NULL) {
			clip->AddData("text/plain", B_MIME_TYPE, fPassword.data(),
				fPassword.size());
			clip->AddData(kSecretField, B_MIME_TYPE, kSecretValue,
				strlen(kSecretValue));
			status = be_clipboard->Commit();
		}
		be_clipboard->Unlock();
	}
	if (status != B_OK) {
		warn(B_TRANSLATE("The password cannot be copied."), status);
		return;
	}
	fCopy->SetLabel(B_TRANSLATE("Copied"));
	delete fRunner;
	const BMessage copied(kMsgCopied);
	fRunner = new BMessageRunner(BMessenger(this), &copied, kCopiedTime, 1);
}


void
RandomizerWindow::_ShowMenu()
{
	BPopUpMenu* menu = new BPopUpMenu("more", false, false);
	menu->SetAsyncAutoDestruct(true);
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("About Randomizer" B_UTF8_ELLIPSIS),
		new BMessage(kMsgAbout)));
	menu->SetTargetForItems(this);
	menu->Go(fMore->ConvertToScreen(fMore->Bounds().LeftBottom()), true, true,
		true);
}


void
RandomizerWindow::_Load()
{
	BMessage saved;
	read_message(settings_file(kSettingsFile), &saved);
	const int32 length = saved.GetInt32(kLengthField, kDefaultLength);
	fLength->SetValue(std::max((int32)kShortestPassword,
		std::min((int32)kLongestPassword, length)));
	const auto set = [&saved](BCheckBox* box, const char* name) {
		const bool on = saved.GetBool(name, box->Value() == B_CONTROL_ON);
		box->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
	};
	set(fCapitals, kCapitalsField);
	set(fNumbers, kNumbersField);
	set(fSymbols, kSymbolsField);
	set(fLookalikes, kLookalikesField);
	BPoint place;
	if (saved.FindPoint(kPlaceField, &place) == B_OK) {
		MoveTo(place);
		MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
	}
}


void
RandomizerWindow::_Save()
{
	const BString path = settings_file(kSettingsFile);
	BMessage saved;
	read_message(path, &saved);
	saved.SetInt32(kLengthField, fLength->Value());
	saved.SetBool(kCapitalsField, fCapitals->Value() == B_CONTROL_ON);
	saved.SetBool(kNumbersField, fNumbers->Value() == B_CONTROL_ON);
	saved.SetBool(kSymbolsField, fSymbols->Value() == B_CONTROL_ON);
	saved.SetBool(kLookalikesField, fLookalikes->Value() == B_CONTROL_ON);
	saved.SetPoint(kPlaceField, Frame().LeftTop());
	write_message(path, saved);
}


class RandomizerApp : public BApplication {
public:
	RandomizerApp()
		:
		BApplication(kSignature),
		fWindow(NULL)
	{
	}

	virtual void ReadyToRun()
	{
		fWindow = new RandomizerWindow;
		fWindow->Show();
	}

	virtual void MessageReceived(BMessage* message)
	{
		if (message->what == B_SILENT_RELAUNCH && fWindow != NULL)
			fWindow->Activate();
		else
			BApplication::MessageReceived(message);
	}

	virtual void AboutRequested()
	{
		BAboutPanel* const about = new BAboutPanel(kAppName, kSignature);
		about->SetVersionNote(B_TRANSLATE("Enhanced for R5 Operating System"),
			APP_VERSION);
		about->SetDescription(B_TRANSLATE("Passwords that nobody can guess."));
		about->AddInfo("Randomizer", "Sergey S. Kazenyuk");
		about->AddInfo(B_TRANSLATE("Later versions"),
			"Humdinger, Janus, HaikuArchives");
		about->AddInfo(B_TRANSLATE("The version for R5"),
			"R5 Operating System Contributors");
		about->AddInfo(B_TRANSLATE("License"), "MIT");
		about->Show();
	}

private:
	RandomizerWindow*	fWindow;
};


int
main()
{
	RandomizerApp app;
	app.Run();
	return 0;
}
