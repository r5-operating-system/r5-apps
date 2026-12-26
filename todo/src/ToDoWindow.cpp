/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The window of R5 ToDo.
 */


#include "ToDoWindow.h"

#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <DateFormat.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuItem.h>
#include <MessageFilter.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <TextView.h>
#include <TimeFormat.h>

#include <ChromeView.h>
#include <OverlayScrollView.h>
#include <R5Icons.h>
#include <R5UI.h>
#include <SourceListView.h>
#include <TextField.h>
#include <Themes.h>
#include <ToolButton.h>
#include <WindowEffects.h>

#include <math.h>
#include <stdlib.h>

#include <algorithm>
#include <functional>
#include <string>

#include "AppParts.h"
#include "SideWindows.h"
#include "ToDo.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ToDoWindow"


using namespace BAppearanceKit;


static const char* const kSettingsFile = "R5 ToDo/settings";
static const char* const kFrameField = "frame";

static const char* const kTodayId = "today";
static const char* const kComingId = "coming";
static const char* const kEverythingId = "everything";
static const char* const kDoneId = "done";

static const bigtime_t kSaveDelay = 1000000;
static const bigtime_t kMinute = 60000000;

static const rgb_color kDoneColor = { 0x2f, 0x9e, 0x5b, 255 };
static const rgb_color kLateColor = { 0xd6, 0x3b, 0x40, 255 };

enum {
	kMsgNew = 'wnew',
	kMsgSearch = 'wsea',
	kMsgFind = 'wfnd',
	kMsgMore = 'wmor',
	kMsgNewList = 'wnls',
	kMsgView = 'wvie',
	kMsgTask = 'wtsk',
	kMsgToggle = 'wtog',
	kMsgEdit = 'wedt',
	kMsgTitle = 'wtit',
	kMsgTitleDone = 'wtid',
	kMsgNote = 'wnot',
	kMsgWhen = 'wwhn',
	kMsgOtherDay = 'woth',
	kMsgRemind = 'wrem',
	kMsgRemove = 'wrmv',
	kMsgPutBack = 'wpbk',
	kMsgTaskMenu = 'wtmn',
	kMsgListMenu = 'wlmn',
	kMsgMoveTo = 'wmvt',
	kMsgChangeList = 'wchl',
	kMsgRemoveList = 'wrml',
	kMsgClock = 'wclk',
	kMsgSave = 'wsav'
};


static float
baseline(const BFont& font, float top, float bottom)
{
	font_height height;
	font.GetHeight(&height);
	return roundf((top + bottom + height.ascent - height.descent) / 2);
}


static BBitmap*
draw_bitmap(float side, const std::function<void(BView*)>& draw)
{
	const BRect frame(0, 0, side - 1, side - 1);
	BBitmap* const bitmap = new BBitmap(frame, B_RGBA32, true);
	BView* const view = new BView(frame, NULL, B_FOLLOW_NONE, B_WILL_DRAW);
	bitmap->AddChild(view);
	if (bitmap->Lock()) {
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(0, 0, 0, 0);
		view->FillRect(frame);
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
		draw(view);
		view->Sync();
		bitmap->Unlock();
	}
	return bitmap;
}


// The round check in front of a task.
static void
draw_check(BView* view, BRect frame, bool on, rgb_color line)
{
	const float side = frame.Width();
	if (!on) {
		view->SetHighColor(line);
		view->SetPenSize(px(2));
		view->StrokeEllipse(frame.InsetByCopy(px(1), px(1)));
		return;
	}
	view->SetHighColor(kDoneColor);
	view->FillEllipse(frame);
	view->SetHighColor(255, 255, 255);
	view->SetPenSize(px(2));
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	const auto at = [&frame, side](float x, float y) {
		return BPoint(frame.left + x * side, frame.top + y * side);
	};
	view->StrokeLine(at(0.28f, 0.52f), at(0.44f, 0.68f));
	view->StrokeLine(at(0.44f, 0.68f), at(0.73f, 0.35f));
}


static BString
date_text(int day)
{
	const int kNoon = 12 * 60;
	BString text;
	BDateFormat().Format(text, time_on_day(day, kNoon), B_MEDIUM_DATE_FORMAT);
	return text;
}


static BString
time_text(const Task& task)
{
	BString text;
	BTimeFormat().Format(text, time_on_day(task.day, task.minute),
		B_SHORT_TIME_FORMAT);
	return text;
}


static BString
day_text(int day, int today)
{
	switch (day - today) {
		case -1:
			return B_TRANSLATE("Yesterday");
		case 0:
			return B_TRANSLATE("Today");
		case 1:
			return B_TRANSLATE("Tomorrow");
		default:
			return date_text(day);
	}
}


BString
when_text(const Task& task, int today)
{
	if (!task.HasDay())
		return B_TRANSLATE("No day");
	BString text = day_text(task.day, today);
	if (task.HasTime())
		text << ", " << time_text(task);
	return text;
}


static void
add_id(BMessage& message, uint64_t id)
{
	message.AddUInt64("id", id);
}


// #pragma mark - the column at the left


class SidebarView : public BSourceListView {
public:
	SidebarView()
		:
		BSourceListView("sidebar")
	{
	}

	virtual void MouseDown(BPoint where)
	{
		int32 buttons = B_PRIMARY_MOUSE_BUTTON;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		const uint64_t list = ListOf(ItemAt(IndexOf(where)));
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) == 0) {
			BSourceListView::MouseDown(where);
			return;
		}
		if (list != 0) {
			BMessage message(kMsgListMenu);
			add_id(message, list);
			message.AddPoint("where", ConvertToScreen(where));
			Window()->PostMessage(&message);
		}
	}

	// 0 when the row is not a list of the person.
	static uint64_t ListOf(const BListItem* item)
	{
		const BSourceListItem* const row
			= dynamic_cast<const BSourceListItem*>(item);
		return row != NULL ? strtoull(row->Id(), NULL, 10) : 0;
	}
};


// #pragma mark - the tasks


class HeadingItem : public BSourceListItem {
public:
	HeadingItem(const char* label, bool late)
		:
		BSourceListItem(label, "", NULL, B_SOURCE_LIST_HEADING),
		fLate(late)
	{
	}

	virtual void Update(BView* owner, const BFont* font)
	{
		BSourceListItem::Update(owner, font);
		SetHeight(px(34));
	}

	virtual void DrawItem(BView* owner, BRect frame, bool complete)
	{
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size() * 13 / 12);
		owner->SetFont(&font);
		owner->SetHighColor(fLate
			? kLateColor : ui_color(B_DOCUMENT_TEXT_COLOR));
		owner->SetLowColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
		owner->DrawString(Label(), BPoint(frame.left + px(16),
			baseline(font, frame.top + px(9), frame.bottom)));
	}

private:
	const bool	fLate;
};


class TaskItem : public BSourceListItem {
public:
	TaskItem(const Task& task, const BString& tag, bool late)
		:
		BSourceListItem(task.title.c_str(), ""),
		fId(task.id),
		fDone(task.IsDone()),
		fTag(tag),
		fLate(late)
	{
	}

	uint64_t TaskId() const { return fId; }

	static BRect CheckFrame(BRect frame)
	{
		const float side = px(18);
		const float left = frame.left + px(16);
		const float top = frame.top + floorf((frame.Height() - side) / 2);
		return BRect(left, top, left + side - 1, top + side - 1);
	}

	virtual void Update(BView* owner, const BFont* font)
	{
		BSourceListItem::Update(owner, font);
		SetHeight(px(38));
	}

	virtual void DrawItem(BView* owner, BRect frame, bool complete)
	{
		const rgb_color paper = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
		const rgb_color ink = ui_color(B_DOCUMENT_TEXT_COLOR);
		const rgb_color less = quiet(B_DOCUMENT_BACKGROUND_COLOR,
			B_DOCUMENT_TEXT_COLOR);
		const rgb_color accent = ui_color(B_STATUS_BAR_COLOR);
		const rgb_color face
			= IsSelected() ? mix_color(paper, accent, 46) : paper;
		owner->PushState();
		owner->SetHighColor(face);
		owner->FillRect(frame);
		owner->SetHighColor(mix_color(paper, ink, 28));
		owner->StrokeLine(frame.LeftBottom(), frame.RightBottom());
		owner->SetDrawingMode(B_OP_ALPHA);
		owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		draw_check(owner, CheckFrame(frame), fDone, less);

		float right = frame.right - px(16);
		if (!fTag.IsEmpty()) {
			BFont small(be_bold_font);
			small.SetSize(be_plain_font->Size() * 11 / 12);
			const float width = ceilf(small.StringWidth(fTag)) + px(18);
			const float middle = roundf((frame.top + frame.bottom) / 2);
			const BRect label(right - width, middle - px(9), right,
				middle + px(8));
			rgb_color tint = fLate ? kLateColor : accent;
			const rgb_color text = mix_color(tint, ink, 60);
			tint.alpha = 38;
			owner->SetHighColor(tint);
			owner->FillRoundRect(label, label.Height() / 2,
				label.Height() / 2);
			owner->SetHighColor(text);
			owner->SetFont(&small);
			owner->DrawString(fTag, BPoint(label.left + px(9),
				baseline(small, label.top, label.bottom)));
			right = label.left - px(8);
		}

		const BFont font(be_plain_font);
		const float left = CheckFrame(frame).right + px(11);
		BString title(Label());
		font.TruncateString(&title, B_TRUNCATE_END,
			std::max(0.0f, right - left));
		const float base = baseline(font, frame.top, frame.bottom);
		owner->SetFont(&font);
		owner->SetHighColor(fDone ? less : ink);
		owner->DrawString(title, BPoint(left, base));
		if (fDone) {
			const float y = roundf(base - font.Size() * 0.3f);
			owner->StrokeLine(BPoint(left, y),
				BPoint(left + font.StringWidth(title), y));
		}
		owner->PopState();
	}

private:
	const uint64_t	fId;
	const bool		fDone;
	const BString	fTag;
	const bool		fLate;
};


class TaskListView : public BSourceListView {
public:
	TaskListView()
		:
		BSourceListView("tasks")
	{
	}

	virtual void AttachedToWindow()
	{
		BSourceListView::AttachedToWindow();
		SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	}

	TaskItem* Selected() const
	{
		return dynamic_cast<TaskItem*>(ItemAt(CurrentSelection()));
	}

	void SelectTask(uint64_t id)
	{
		for (int32 i = 0; i < CountItems(); i++) {
			const TaskItem* const item = dynamic_cast<TaskItem*>(ItemAt(i));
			if (item != NULL && item->TaskId() == id) {
				Select(i);
				ScrollToSelection();
				return;
			}
		}
		DeselectAll();
	}

	void SetTitle(uint64_t id, const char* title)
	{
		for (int32 i = 0; i < CountItems(); i++) {
			TaskItem* const item = dynamic_cast<TaskItem*>(ItemAt(i));
			if (item != NULL && item->TaskId() == id) {
				item->SetLabel(title);
				InvalidateItem(i);
			}
		}
	}

	virtual void MouseDown(BPoint where)
	{
		const int32 index = IndexOf(where);
		TaskItem* const item = dynamic_cast<TaskItem*>(ItemAt(index));
		if (item == NULL) {
			// Below the tasks: a new one.
			if (index < 0)
				Window()->PostMessage(kMsgNew);
			return;
		}
		int32 buttons = B_PRIMARY_MOUSE_BUTTON;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		const float edge = TaskItem::CheckFrame(ItemFrame(index)).right;
		BMessage message(kMsgToggle);
		add_id(message, item->TaskId());
		if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
			Select(index);
			message.what = kMsgTaskMenu;
			message.AddPoint("where", ConvertToScreen(where));
		} else if (where.x > edge + px(5)) {
			BSourceListView::MouseDown(where);
			return;
		}
		Window()->PostMessage(&message);
	}

	virtual void KeyDown(const char* bytes, int32 count)
	{
		const TaskItem* const item = Selected();
		if (item == NULL || count != 1) {
			BSourceListView::KeyDown(bytes, count);
			return;
		}
		BMessage message(kMsgToggle);
		add_id(message, item->TaskId());
		switch (bytes[0]) {
			case B_SPACE:
				break;
			case B_DELETE:
				message.what = kMsgRemove;
				break;
			case B_ENTER:
				message.what = kMsgEdit;
				break;
			default:
				BSourceListView::KeyDown(bytes, count);
				return;
		}
		Window()->PostMessage(&message);
	}
};


// #pragma mark - the note


class NoteView : public BTextView {
public:
	NoteView()
		:
		BTextView("note")
	{
		SetInsets(px(7), px(6), px(7), px(6));
	}

protected:
	virtual void InsertText(const char* text, int32 length, int32 offset,
		const text_run_array* runs)
	{
		BTextView::InsertText(text, length, offset, runs);
		_Tell();
	}

	virtual void DeleteText(int32 from, int32 to)
	{
		BTextView::DeleteText(from, to);
		_Tell();
	}

private:
	void _Tell()
	{
		if (Window() != NULL)
			Window()->PostMessage(kMsgNote);
	}
};


// #pragma mark - ToDoWindow


static filter_result
search_filter(BMessage* message, BHandler** target, BMessageFilter* filter)
{
	const char* bytes;
	if (message->FindString("bytes", &bytes) != B_OK || bytes[0] != B_ESCAPE)
		return B_DISPATCH_MESSAGE;
	BTextView* const text = dynamic_cast<BTextView*>(*target);
	if (text == NULL || text->TextLength() == 0)
		return B_DISPATCH_MESSAGE;
	text->SetText("");
	filter->Looper()->PostMessage(kMsgSearch);
	return B_SKIP_MESSAGE;
}


ToDoWindow::ToDoWindow(const Tasks& tasks)
	:
	BWindow(BRect(0, 0, px(740), px(480)), kAppName, B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS
			| B_QUIT_ON_WINDOW_CLOSE),
	fTasks(tasks),
	fCurrent(0),
	fAdding(false),
	fFilling(false),
	fDirty(false),
	fSaveFailed(false),
	fView(kTodayView),
	fList(0),
	fToday(day_of_time(time(NULL))),
	fSaver(NULL)
{
	fToolbar = new BChromeView("toolbar", B_HORIZONTAL, px(4),
		B_CHROME_EDGE_BOTTOM);
	fNew = new BToolButton("new", B_TRANSLATE("New task"),
		new BMessage(kMsgNew));
	fSearch = new BTextField("search");
	fSearch->SetPlaceholder(B_TRANSLATE("Search"));
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fSearch->SetExplicitSize(BSize(px(180), B_SIZE_UNSET));
	fSearch->TextView()->AddFilter(new BMessageFilter(B_ANY_DELIVERY,
		B_ANY_SOURCE, B_KEY_DOWN, search_filter));
	fMore = new BToolButton("more", R5_GLYPH_MORE, new BMessage(kMsgMore));
	fMore->SetToolTip(B_TRANSLATE("More"));
	BLayoutBuilder::Group<>(fToolbar->GroupLayout())
		.SetInsets(px(8), px(6), px(8), px(6))
		.Add(fNew)
		.AddGlue()
		.Add(fSearch)
		.Add(fMore);

	fSide = new BChromeView("side", B_VERTICAL, 0, B_CHROME_EDGE_RIGHT);
	fSidebar = new SidebarView;
	fSidebar->SetSelectionMessage(new BMessage(kMsgView));
	fNewList = new BToolButton("new list", B_TRANSLATE("New list"),
		new BMessage(kMsgNewList));
	BLayoutBuilder::Group<>(fSide->GroupLayout())
		.SetInsets(0, px(6), 1, px(6))
		.Add(new BOverlayScrollView("side scroll", fSidebar, 0, false, true,
			B_NO_BORDER))
		.AddGroup(B_HORIZONTAL, 0, 0)
			.SetInsets(px(8), px(4), px(8), 0)
			.Add(fNewList)
			.AddGlue();
	fSide->SetExplicitSize(BSize(px(170), B_SIZE_UNSET));

	fRows = new TaskListView;
	fRows->SetSelectionMessage(new BMessage(kMsgTask));
	BOverlayScrollView* const scroll = new BOverlayScrollView("task scroll",
		fRows, 0, false, true, B_NO_BORDER);
	scroll->SetExplicitMinSize(BSize(px(240), px(200)));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fToolbar)
		.AddGroup(B_HORIZONTAL, 0)
			.Add(fSide)
			.Add(scroll)
			.Add(new BSeparatorView(B_VERTICAL))
			.Add(_MakePanel());

	AddShortcut('N', B_COMMAND_KEY, new BMessage(kMsgNew));
	AddShortcut('F', B_COMMAND_KEY, new BMessage(kMsgFind));
	_UpdateIcons();
	_FillSidebar();
	CenterOnScreen();
	_LoadSettings();
	_NewTask();
	fRows->MakeFocus(true);

	const BMessage clock(kMsgClock);
	fClock = new BMessageRunner(BMessenger(this), &clock, kMinute);
}


ToDoWindow::~ToDoWindow()
{
	delete fSaver;
	delete fClock;
}


BView*
ToDoWindow::_MakePanel()
{
	fTitle = new BTextField("title", new BMessage(kMsgTitleDone));
	fTitle->SetPlaceholder(B_TRANSLATE("What do you need to do?"));
	fTitle->SetModificationMessage(new BMessage(kMsgTitle));
	fNote = new NoteView;
	BScrollView* const note = new BScrollView("note scroll", fNote, 0, false,
		true, B_FANCY_BORDER);
	note->SetExplicitMinSize(BSize(px(100), px(80)));
	note->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, px(160)));
	fWhen = new BButton("when", "", new BMessage(kMsgWhen));
	fWhen->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fRemind = new BCheckBox("remind", B_TRANSLATE("Tell me on time"),
		new BMessage(kMsgRemind));
	fRemind->SetToolTip(B_TRANSLATE(
		"Without a time you hear it at 9 in the morning."));

	const auto label = [](const char* text) {
		BStringView* const view = new BStringView(NULL, text);
		view->SetHighColor(quiet(B_PANEL_BACKGROUND_COLOR,
			B_PANEL_TEXT_COLOR));
		return view;
	};
	BGroupView* const panel = new BGroupView(B_VERTICAL, 0);
	panel->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	BLayoutBuilder::Group<>(panel)
		.SetInsets(px(14))
		.Add(fTitle)
		.AddStrut(px(10))
		.Add(label(B_TRANSLATE("Note")))
		.AddStrut(px(4))
		.Add(note)
		.AddStrut(px(12))
		.Add(label(B_TRANSLATE("When")))
		.AddStrut(px(4))
		.Add(fWhen)
		.AddStrut(px(10))
		.Add(fRemind)
		.AddGlue();
	panel->SetExplicitSize(BSize(px(215), B_SIZE_UNSET));
	return panel;
}


void
ToDoWindow::Show()
{
	BWindow::Show();
	BView* const parts[] = { fToolbar, fSide };
	show_glass(this, parts, B_COUNT_OF(parts));
}


bool
ToDoWindow::QuitRequested()
{
	if (fDirty)
		_Save();
	_SaveSettings();
	return true;
}


void
ToDoWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	BWindow::DispatchMessage(message, handler);
	if (message->what == B_COLORS_UPDATED && handler == this) {
		_UpdateIcons();
		_FillSidebar();
	}
}


void
ToDoWindow::MessageReceived(BMessage* message)
{
	const uint64_t id = message->GetUInt64("id", fCurrent);
	switch (message->what) {
		case kMsgNew:
			fSearch->SetText("");
			_NewTask();
			fTitle->MakeFocus(true);
			break;
		case kMsgFind:
			fSearch->MakeFocus(true);
			break;
		case kMsgSearch:
			_Fill();
			break;
		case kMsgView:
			_SetView();
			break;
		case kMsgTask:
			if (!fFilling && fRows->Selected() != NULL)
				_Choose(fRows->Selected()->TaskId());
			break;
		case kMsgToggle:
			_SetDone(id);
			break;
		case kMsgEdit:
			fTitle->MakeFocus(true);
			break;
		case kMsgTitle:
			_TitleTyped();
			break;
		case kMsgTitleDone:
			if (fAdding && fCurrent != 0) {
				_NewTask();
				fTitle->MakeFocus(true);
			} else if (fCurrent != 0)
				fRows->MakeFocus(true);
			break;
		case kMsgNote:
			_NoteTyped();
			break;
		case kMsgWhen:
			_ShowWhenMenu();
			break;
		case kMsgWhenSet:
			// The small window can be about another task than the panel.
			if (id != fCurrent && fTasks.Find(id) != NULL)
				_Choose(id);
			if (id == fCurrent) {
				_SetWhen(message->GetInt32("day", kNoDay),
					message->GetInt32("minute", kNoMinute));
			}
			break;
		case kMsgOtherDay:
		{
			WhenWindow* const when = new WhenWindow(this, _Current());
			when->Show();
			break;
		}
		case kMsgRemind:
			_Current().remind = fRemind->Value() == B_CONTROL_ON;
			_Changed();
			break;
		case kMsgRemove:
			_Remove(id);
			break;
		case kMsgPutBack:
			_PutBack();
			break;
		case kMsgMoveTo:
			if (Task* const task = fTasks.Find(id)) {
				task->list = message->GetUInt64("list", 0);
				_Changed();
				_Fill();
			}
			break;
		case kMsgNewList:
		{
			TaskList list;
			list.color = fTasks.lists.size() % kListColorCount;
			ListWindow* const window = new ListWindow(this, list);
			window->Show();
			break;
		}
		case kMsgChangeList:
			if (const TaskList* const list = fTasks.FindList(id)) {
				ListWindow* const window = new ListWindow(this, *list);
				window->Show();
			}
			break;
		case kMsgListSaved:
			_SaveList(message);
			break;
		case kMsgRemoveList:
			fTasks.RemoveList(id);
			if (fDraft.list == id)
				fDraft.list = 0;
			if (fView == kListView && fList == id)
				fView = kEverythingView;
			_Changed();
			_FillSidebar();
			_Fill();
			break;
		case kMsgTaskMenu:
			_ShowTaskMenu(message);
			break;
		case kMsgListMenu:
			_ShowListMenu(message);
			break;
		case kMsgMore:
			_ShowMoreMenu();
			break;
		case kMsgClock:
			_CheckDay();
			break;
		case kMsgTell:
			if (tell_due_tasks(&fTasks))
				_Save();
			break;
		case kMsgSave:
			_Save();
			break;
		case B_WINDOW_EFFECTS_CHANGED:
			fToolbar->MessageReceived(message);
			fSide->MessageReceived(message);
			fSidebar->MessageReceived(message);
			BWindow::MessageReceived(message);
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


// #pragma mark - what is shown


Task&
ToDoWindow::_Current()
{
	Task* const task = fTasks.Find(fCurrent);
	return task != NULL ? *task : fDraft;
}


void
ToDoWindow::_FillSidebar()
{
	fFilling = true;
	for (int32 i = fSidebar->FullListCountItems(); i-- > 0;)
		delete fSidebar->RemoveItem(i);
	const float side = fSidebar->IconSize();
	const rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
	const auto add = [this](const char* label, const char* id,
			BBitmap* icon) {
		fSidebar->AddItem(new BSourceListItem(label, id, icon));
		delete icon;
	};
	add(B_TRANSLATE("Today"), kTodayId, r5_glyph_bitmap(R5_GLYPH_SUN, side,
		ink));
	add(B_TRANSLATE("Coming up"), kComingId, r5_glyph_bitmap(R5_GLYPH_CLOCK,
		side, ink));
	add(B_TRANSLATE("Everything"), kEverythingId, r5_glyph_bitmap(
		R5_GLYPH_BULLETED_LIST, side, ink));
	add(B_TRANSLATE("Done"), kDoneId, draw_bitmap(side, [side](BView* view) {
		draw_check(view, BRect(0, 0, side - 1, side - 1), true, kDoneColor);
	}));
	if (!fTasks.lists.empty()) {
		fSidebar->AddItem(new BSourceListItem(B_TRANSLATE("Lists"), "", NULL,
			B_SOURCE_LIST_HEADING));
	}
	for (const TaskList& list : fTasks.lists) {
		BString id;
		id << list.id;
		const rgb_color color = kListColors[list.color];
		add(list.name.c_str(), id, draw_bitmap(side,
			[side, color](BView* view) {
				const float gap = floorf(side * 0.2f);
				view->SetHighColor(color);
				view->FillEllipse(BRect(gap, gap, side - 1 - gap,
					side - 1 - gap));
			}));
	}
	BString id;
	switch (fView) {
		case kComingView:
			id = kComingId;
			break;
		case kEverythingView:
			id = kEverythingId;
			break;
		case kDoneView:
			id = kDoneId;
			break;
		case kListView:
			id << fList;
			break;
		default:
			id = kTodayId;
			break;
	}
	fSidebar->SelectId(id);
	fFilling = false;
	_UpdateCounts();
}


void
ToDoWindow::_UpdateCounts()
{
	const auto count = [this](const char* id, task_view view, uint64_t list) {
		BSourceListItem* const item = fSidebar->ItemForId(id);
		const int found = fTasks.Count(view, list, fToday);
		if (item != NULL)
			item->SetCount(found > 0 ? found : -1);
	};
	count(kTodayId, kTodayView, 0);
	count(kComingId, kComingView, 0);
	count(kEverythingId, kEverythingView, 0);
	for (const TaskList& list : fTasks.lists) {
		BString id;
		id << list.id;
		count(id, kListView, list.id);
	}
	fSidebar->Invalidate();
}


void
ToDoWindow::_Fill()
{
	static const char* const kHeadings[kGroupCount] = {
		B_TRANSLATE_MARK("Late"),
		B_TRANSLATE_MARK("Today"),
		B_TRANSLATE_MARK("Tomorrow"),
		B_TRANSLATE_MARK("Later"),
		B_TRANSLATE_MARK("No day"),
		B_TRANSLATE_MARK("Done")
	};
	const std::string search(fSearch->Text());
	const task_view view = search.empty() ? fView : kSearchView;
	const std::vector<TaskRow> rows = fTasks.Rows(view, fList, search,
		fToday);

	fFilling = true;
	const float place = fRows->ScrollBar(B_VERTICAL) != NULL
		? fRows->ScrollBar(B_VERTICAL)->Value() : 0;
	for (int32 i = fRows->FullListCountItems(); i-- > 0;)
		delete fRows->RemoveItem(i);
	int group = -1;
	for (const TaskRow& row : rows) {
		if (row.group != group) {
			group = row.group;
			fRows->AddItem(new HeadingItem(
				B_TRANSLATE_NOCOLLECT(kHeadings[group]),
				group == kLateGroup));
		}
		const Task& task = fTasks.all[row.index];
		const TaskList* const list = fTasks.FindList(task.list);
		BString tag;
		if (row.group == kDoneGroup)
			tag = day_text(task.doneDay, fToday);
		else if (row.group == kLateGroup)
			tag = day_text(task.day, fToday);
		else if (row.group == kLaterGroup)
			tag = date_text(task.day);
		else if (task.HasTime())
			tag = time_text(task);
		else if (list != NULL && view != kListView)
			tag = list->name.c_str();
		fRows->AddItem(new TaskItem(task, tag, row.group == kLateGroup));
	}
	if (rows.empty()) {
		fRows->AddItem(new HeadingItem(search.empty()
			? B_TRANSLATE("Nothing to do") : B_TRANSLATE("Nothing found"),
			false));
	}
	if (fRows->ScrollBar(B_VERTICAL) != NULL)
		fRows->ScrollBar(B_VERTICAL)->SetValue(place);
	fRows->SelectTask(fCurrent);
	fFilling = false;
	_UpdateCounts();
}


// Puts the current task in the panel.
void
ToDoWindow::_ShowTask()
{
	const Task& task = _Current();
	fFilling = true;
	if (task.title != fTitle->Text())
		fTitle->SetText(task.title.c_str());
	if (task.note != fNote->Text())
		fNote->SetText(task.note.c_str());
	fWhen->SetLabel(when_text(task, fToday));
	fRemind->SetValue(task.remind ? B_CONTROL_ON : B_CONTROL_OFF);
	fRemind->SetEnabled(task.HasDay());
	fFilling = false;
}


void
ToDoWindow::_SetView()
{
	if (fFilling || fSidebar->SelectedId() == NULL)
		return;
	const BString id(fSidebar->SelectedId());
	uint64_t list = 0;
	task_view view;
	if (id == kTodayId)
		view = kTodayView;
	else if (id == kComingId)
		view = kComingView;
	else if (id == kEverythingId)
		view = kEverythingView;
	else if (id == kDoneId)
		view = kDoneView;
	else {
		view = kListView;
		list = strtoull(id, NULL, 10);
	}
	if (view == fView && list == fList)
		return;		// the column was only filled again
	fView = view;
	fList = list;
	fSearch->SetText("");
	_NewTask();
}


void
ToDoWindow::_CheckDay()
{
	const int today = day_of_time(time(NULL));
	if (today == fToday)
		return;
	fToday = today;
	_Fill();
	_ShowTask();
}


// #pragma mark - changing tasks


// An empty panel. The task is there from the first letter on.
void
ToDoWindow::_NewTask()
{
	fDraft = Task();
	if (fView == kTodayView)
		fDraft.day = fToday;
	else if (fView == kComingView)
		fDraft.day = fToday + 1;
	else if (fView == kListView)
		fDraft.list = fList;
	fCurrent = 0;
	fAdding = true;
	_Fill();
	_ShowTask();
}


void
ToDoWindow::_Choose(uint64_t id)
{
	if (id == fCurrent)
		return;
	fCurrent = id;
	fAdding = false;
	fRows->SelectTask(id);
	_ShowTask();
}


void
ToDoWindow::_TitleTyped()
{
	BString title(fTitle->Text());
	title.Trim();
	Task& task = _Current();
	// A task without a title would be a row with nothing on it, so the last
	// one that was not empty stays.
	if (fFilling || title.IsEmpty() || task.title == title.String())
		return;
	task.title = title.String();
	if (fCurrent == 0) {
		fCurrent = fTasks.Add(fDraft).id;
		_Fill();
	} else
		fRows->SetTitle(fCurrent, title);
	_Changed();
}


void
ToDoWindow::_NoteTyped()
{
	Task& task = _Current();
	if (fFilling || task.note == fNote->Text())
		return;
	task.note = fNote->Text();
	_Changed();
}


void
ToDoWindow::_SetDone(uint64_t id)
{
	Task* const task = fTasks.Find(id);
	if (task == NULL)
		return;
	task->doneDay = task->IsDone() ? kNoDay : fToday;
	_Changed();
	_Fill();
}


void
ToDoWindow::_SetWhen(int day, int minute)
{
	Task& task = _Current();
	task.day = day;
	task.minute = day == kNoDay ? kNoMinute : minute;
	if (day == kNoDay)
		task.remind = false;
	_Changed();
	_Fill();
	_ShowTask();
}


void
ToDoWindow::_Remove(uint64_t id)
{
	const Task* const task = fTasks.Find(id);
	if (task == NULL)
		return;
	fRemoved = *task;
	fTasks.Remove(id);
	_Changed();
	if (id == fCurrent)
		_NewTask();
	else
		_Fill();
}


void
ToDoWindow::_PutBack()
{
	if (fRemoved.id == 0)
		return;
	if (fTasks.FindList(fRemoved.list) == NULL)
		fRemoved.list = 0;
	fTasks.all.push_back(fRemoved);
	fCurrent = fRemoved.id;
	fAdding = false;
	fRemoved = Task();
	_Changed();
	_Fill();
	_ShowTask();
}


void
ToDoWindow::_SaveList(const BMessage* message)
{
	TaskList list;
	list.id = message->GetUInt64("id", 0);
	list.name = message->GetString("name", "");
	list.color = message->GetInt32("color", 0) % kListColorCount;
	TaskList* const old = fTasks.FindList(list.id);
	if (old != NULL)
		*old = list;
	else {
		fList = fTasks.Add(list).id;
		fView = kListView;
	}
	_Changed();
	_FillSidebar();
	if (old != NULL)
		_Fill();
	else
		_NewTask();
}


// #pragma mark - menus


static BPopUpMenu*
new_menu()
{
	BPopUpMenu* const menu = new BPopUpMenu("menu", false, false);
	menu->SetAsyncAutoDestruct(true);
	return menu;
}


void
ToDoWindow::_ShowWhenMenu()
{
	const Task& task = _Current();
	BPopUpMenu* const menu = new_menu();
	const auto add = [&](const char* label, int day) {
		BMessage* const message = new BMessage(kMsgWhenSet);
		add_id(*message, fCurrent);
		message->AddInt32("day", day);
		// Another day, the same time.
		message->AddInt32("minute", task.minute);
		BMenuItem* const item = new BMenuItem(label, message);
		item->SetMarked(task.day == day);
		menu->AddItem(item);
	};
	add(B_TRANSLATE("Today"), fToday);
	add(B_TRANSLATE("Tomorrow"), fToday + 1);
	add(B_TRANSLATE("In a week"), fToday + 7);
	menu->AddItem(new BMenuItem(
		B_TRANSLATE("Another day or time" B_UTF8_ELLIPSIS),
		new BMessage(kMsgOtherDay)));
	menu->AddSeparatorItem();
	add(B_TRANSLATE("No day"), kNoDay);
	menu->SetTargetForItems(this);
	menu->Go(fWhen->ConvertToScreen(fWhen->Bounds().LeftBottom()), true, true,
		true);
}


void
ToDoWindow::_ShowTaskMenu(const BMessage* message)
{
	const uint64_t id = message->GetUInt64("id", 0);
	const Task* const task = fTasks.Find(id);
	if (task == NULL)
		return;
	BPopUpMenu* const menu = new_menu();
	const auto item = [id](const char* label, uint32 what) {
		BMessage* const command = new BMessage(what);
		add_id(*command, id);
		return new BMenuItem(label, command);
	};
	menu->AddItem(item(task->IsDone() ? B_TRANSLATE("Not done yet")
		: B_TRANSLATE("Done"), kMsgToggle));
	BMenu* const lists = new BMenu(B_TRANSLATE("Move to"));
	for (const TaskList& list : fTasks.lists) {
		BMenuItem* const choice = item(list.name.c_str(), kMsgMoveTo);
		choice->Message()->AddUInt64("list", list.id);
		choice->SetMarked(list.id == task->list);
		lists->AddItem(choice);
	}
	if (!fTasks.lists.empty())
		lists->AddSeparatorItem();
	BMenuItem* const none = item(B_TRANSLATE("No list"), kMsgMoveTo);
	none->SetMarked(task->list == 0);
	lists->AddItem(none);
	lists->SetTargetForItems(this);
	menu->AddItem(lists);
	menu->AddSeparatorItem();
	menu->AddItem(item(B_TRANSLATE("Delete"), kMsgRemove));
	menu->SetTargetForItems(this);
	menu->Go(message->GetPoint("where", BPoint()), true, true, true);
}


void
ToDoWindow::_ShowListMenu(const BMessage* message)
{
	const uint64_t id = message->GetUInt64("id", 0);
	BPopUpMenu* const menu = new_menu();
	BMessage* const change = new BMessage(kMsgChangeList);
	add_id(*change, id);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Change list" B_UTF8_ELLIPSIS),
		change));
	BMessage* const remove = new BMessage(kMsgRemoveList);
	add_id(*remove, id);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Delete list, keep the tasks"),
		remove));
	menu->SetTargetForItems(this);
	menu->Go(message->GetPoint("where", BPoint()), true, true, true);
}


void
ToDoWindow::_ShowMoreMenu()
{
	BPopUpMenu* const menu = new_menu();
	BMenuItem* const back = new BMenuItem(
		B_TRANSLATE("Put back the deleted task"), new BMessage(kMsgPutBack));
	back->SetEnabled(fRemoved.id != 0);
	menu->AddItem(back);
	menu->AddSeparatorItem();
	BMenuItem* const about = new BMenuItem(
		B_TRANSLATE("About R5 ToDo" B_UTF8_ELLIPSIS),
		new BMessage(B_ABOUT_REQUESTED));
	menu->AddItem(about);
	menu->SetTargetForItems(this);
	about->SetTarget(be_app);
	menu->Go(fMore->ConvertToScreen(fMore->Bounds().LeftBottom()), true, true,
		true);
}


// #pragma mark - files


// Saves a second later, so that not every letter is a write.
void
ToDoWindow::_Changed()
{
	fDirty = true;
	if (fSaver != NULL)
		return;
	const BMessage save(kMsgSave);
	fSaver = new BMessageRunner(BMessenger(this), &save, kSaveDelay, 1);
}


void
ToDoWindow::_Save()
{
	delete fSaver;
	fSaver = NULL;
	const status_t status = save_tasks(fTasks);
	fDirty = status != B_OK;
	if (status == B_OK)
		update_deskbar(fTasks);
	else if (!fSaveFailed)
		warn(B_TRANSLATE("Your tasks cannot be saved."), status);
	fSaveFailed = status != B_OK;
}


void
ToDoWindow::_LoadSettings()
{
	BMessage settings;
	read_message(settings_file(kSettingsFile), &settings);
	BRect frame;
	if (settings.FindRect(kFrameField, &frame) == B_OK) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
		MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
	}
}


void
ToDoWindow::_SaveSettings()
{
	BMessage settings;
	settings.AddRect(kFrameField, Frame());
	write_message(settings_file(kSettingsFile), settings);
}


void
ToDoWindow::_UpdateIcons()
{
	set_symbol(fNew, R5_GLYPH_PLUS);
	set_symbol(fNewList, R5_GLYPH_PLUS);
	BBitmap* const search = r5_glyph_bitmap(R5_GLYPH_SEARCH, px(16),
		quiet(B_DOCUMENT_BACKGROUND_COLOR, B_DOCUMENT_TEXT_COLOR));
	fSearch->SetIcon(search);
	delete search;
	BBitmap* const clock = r5_glyph_bitmap(R5_GLYPH_CLOCK, px(15),
		ui_color(B_CONTROL_TEXT_COLOR));
	fWhen->SetIcon(clock);
	delete clock;
}
