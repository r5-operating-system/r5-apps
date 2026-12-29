/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The list of posts, notifications and people.
 */


#include "PostList.h"

#include <BarberPole.h>
#include <Button.h>
#include <ControlLook.h>
#include <Cursor.h>
#include <DateTimeFormat.h>
#include <LayoutUtils.h>
#include <ScrollBar.h>
#include <Shape.h>
#include <Window.h>

#include <R5Icons.h>
#include <R5UI.h>
#include <SegmentedControl.h>
#include <Themes.h>

#include <math.h>

#include <algorithm>

#include "AppParts.h"
#include "Words.h"


using namespace BAppearanceKit;


enum {
	kMsgProfileMessage = 'plpm',
	kMsgProfileFollow = 'plpf',
	kMsgProfileTab = 'plpt',
	kMsgEmpty = 'plem'
};

static const int32 kQuoteLines = 6;


struct PostList::Colors {
	rgb_color	background;
	rgb_color	text;
	rgb_color	quiet;
	rgb_color	link;
	rgb_color	line;
	rgb_color	accent;
	rgb_color	panel;
	rgb_color	edge;
};


struct PostList::Layout {
	float					top = 0;
	float					height = 0;
	float					width = 0;
	float					left = 0;
		// of the text
	float					nameTop = 0;
	BRect					avatar;
	TextBlock				text;
	float					textTop = 0;
	TextBlock				warning;
	BRect					warningFrame;
	std::vector<BRect>		media;
	BRect					mediaFrame;
	BRect					pollFrame;
	TextBlock				quote;
	BRect					quoteFrame;
	float					originalTop = 0;
	float					factsTop = 0;
	float					actionsTop = 0;
	std::vector<TextBlock>	fields;
	std::vector<float>		fieldTops;
	float					fieldLeft = 0;
	float					countsTop = 0;
	float					tabsTop = 0;
	std::vector<Spot>		spots;

	void Add(spot_kind kind, BRect frame, int32 index = 0)
	{
		Spot spot;
		spot.kind = kind;
		spot.index = index;
		spot.frame = frame;
		spots.push_back(spot);
	}
};


static float
baseline(float top, float height, const BFont& font)
{
	font_height metrics;
	font.GetHeight(&metrics);
	return top + roundf((height - metrics.ascent - metrics.descent) / 2
		+ metrics.ascent);
}


static BString
short_address(const BString& address)
{
	BString text(address);
	if (text.CountChars() > 200) {
		text.TruncateChars(200);
		text << "\xe2\x80\xa6";
	}
	return text;
}


static bool
shows_results(const Row& row)
{
	const Poll& poll = *row.post->poll;
	return poll.ended || poll.voted || row.showResults;
}


// #pragma mark - PostList


PostList::PostList(const char* name, PostListListener* listener)
	:
	BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE
		| B_FULL_UPDATE_ON_RESIZE),
	fListener(listener),
	fPictures(this, [this] { Invalidate(); }),
	fPressedRow(-1),
	fInside(false),
	fWidth(-1),
	fTotal(0),
	fLoading(false),
	fPole(new BarberPole("pole")),
	fEmptyButton(new BButton("empty", "", new BMessage(kMsgEmpty))),
	fMessageButton(new BButton("message", word("isMessage"),
		new BMessage(kMsgProfileMessage))),
	fFollowButton(new BButton("follow", word("follow"),
		new BMessage(kMsgProfileFollow))),
	fTabs(new BSegmentedControl("tabs", new BMessage(kMsgProfileTab)))
{
	SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	SetLowUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	fTabs->AddSegment(word("activity"));
	fTabs->AddSegment(word("mediaTab"));
	fTabs->AddSegment(word("featured"));
	BView* const parts[] = { fPole, fEmptyButton, fMessageButton,
		fFollowButton, fTabs };
	for (size_t i = 0; i < B_COUNT_OF(parts); i++) {
		AddChild(parts[i]);
		parts[i]->Hide();
	}
	_Fonts();
}


PostList::~PostList()
{
}


void
PostList::_Fonts()
{
	fPlain = *be_plain_font;
	fBold = *be_bold_font;
	fBold.SetSize(fPlain.Size());
	fSmall = fPlain;
	fSmall.SetSize(fPlain.Size() * 11 / 12);
	fSmallBold = fBold;
	fSmallBold.SetSize(fSmall.Size());
	fLarge = fPlain;
	fLarge.SetSize(fPlain.Size() * 14 / 12);
	fTitle = fBold;
	fTitle.SetSize(fPlain.Size() * 17 / 12);
}


void
PostList::AttachedToWindow()
{
	BView::AttachedToWindow();
	fEmptyButton->SetTarget(this);
	fMessageButton->SetTarget(this);
	fFollowButton->SetTarget(this);
	fTabs->SetTarget(this);
	_LayoutAll();
}


void
PostList::DetachedFromWindow()
{
	fPressedRow = -1;
	BView::DetachedFromWindow();
}


void
PostList::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCourier:
			Courier::Arrived(message);
			break;
		case kMsgEmpty:
			fListener->EmptyButton(this);
			break;
		case kMsgProfileMessage:
		case kMsgProfileFollow:
			if (!fRows.empty() && fRows[0]->kind == ROW_PROFILE) {
				fListener->ProfileButton(this, fRows[0],
					message->what == kMsgProfileFollow);
			}
			break;
		case kMsgProfileTab:
			if (!fRows.empty() && fRows[0]->kind == ROW_PROFILE) {
				fListener->ProfileTab(this, fRows[0], fTabs->Value());
			}
			break;
		case B_FONTS_UPDATED:
			_Fonts();
			_LayoutAll();
			BView::MessageReceived(message);
			break;
		case B_COLORS_UPDATED:
			Invalidate();
			BView::MessageReceived(message);
			break;
		default:
			BView::MessageReceived(message);
			break;
	}
}


BSize
PostList::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(px(240), px(60)));
}


BSize
PostList::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


BSize
PostList::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
		BSize(px(464), px(560)));
}


// #pragma mark - rows


void
PostList::SetRows(const std::vector<RowRef>& rows, const BString& server)
{
	// the first row in view that is still there keeps its place
	const float offset = Bounds().top;
	BString anchor;
	float distance = 0;
	if (offset > 0) {
		for (int32 i = std::max(_RowAt(offset), (int32)0);
				i < (int32)fRows.size(); i++) {
			bool found = false;
			for (size_t j = 0; j < rows.size() && !found; j++)
				found = rows[j]->id == fRows[i]->id;
			if (found) {
				anchor = fRows[i]->id;
				distance = fLayouts[i]->top - offset;
				break;
			}
		}
	}
	fPressedRow = -1;
	fServer = server;
	fRows = rows;
	bool selected = false;
	for (size_t i = 0; i < fRows.size(); i++)
		selected |= fRows[i]->id == fSelected;
	if (!selected)
		fSelected.Truncate(0);
	_LayoutAll();
	float top = 0;
	if (!anchor.IsEmpty()) {
		for (size_t i = 0; i < fRows.size(); i++) {
			if (fRows[i]->id == anchor)
				top = fLayouts[i]->top - distance;
		}
	}
	ScrollTo(BPoint(0, std::max(std::min(top,
		fTotal - Bounds().Height() - 1), 0.0f)));
}


void
PostList::RowChanged(const RowRef& row)
{
	for (size_t i = 0; i < fRows.size(); i++) {
		if (fRows[i] == row)
			_LayoutRow(i);
	}
	_Place();
	Invalidate();
}


void
PostList::PostsChanged()
{
	_LayoutAll();
}


void
PostList::SetState(bool loading, const char* text, const char* button)
{
	fLoading = loading;
	fStateText = text != NULL ? text : "";
	const bool show = button != NULL;
	if (show)
		fEmptyButton->SetLabel(button);
	if (show == fEmptyButton->IsHidden(fEmptyButton)) {
		if (show)
			fEmptyButton->Show();
		else
			fEmptyButton->Hide();
	}
	if (loading == fPole->IsHidden(fPole)) {
		if (loading) {
			fPole->Show();
			fPole->Start();
		} else {
			fPole->Stop();
			fPole->Hide();
		}
	}
	_Place();
	Invalidate();
}


RowRef
PostList::Selection() const
{
	for (size_t i = 0; i < fRows.size() && !fSelected.IsEmpty(); i++) {
		if (fRows[i]->id == fSelected)
			return fRows[i];
	}
	return NULL;
}


void
PostList::Select(const RowRef& row, bool show)
{
	const BString id(row != NULL ? row->id : BString());
	if (id == fSelected)
		return;
	for (size_t i = 0; i < fRows.size(); i++) {
		if (fRows[i]->id == fSelected || fRows[i]->id == id)
			_InvalidateRow(i);
	}
	fSelected = id;
	if (show && row != NULL)
		ScrollToRow(row);
	fListener->SelectionChanged(this);
}


void
PostList::ScrollToRow(const RowRef& row)
{
	for (size_t i = 0; i < fRows.size(); i++) {
		if (fRows[i] != row)
			continue;
		const BRect bounds = Bounds();
		const float top = fLayouts[i]->top;
		const float bottom = top + fLayouts[i]->height;
		if (top < bounds.top || fLayouts[i]->height > bounds.Height())
			ScrollTo(BPoint(0, top));
		else if (bottom > bounds.bottom)
			ScrollTo(BPoint(0, bottom - bounds.Height()));
	}
}


void
PostList::ScrollToTop()
{
	ScrollTo(B_ORIGIN);
}


bool
PostList::IsAtTop() const
{
	return Bounds().top <= 0;
}


void
PostList::_InvalidateRow(int32 index)
{
	if (index < 0 || index >= (int32)fLayouts.size())
		return;
	const Layout& layout = *fLayouts[index];
	Invalidate(BRect(0, layout.top, fWidth, layout.top + layout.height - 1));
}


int32
PostList::_RowAt(float y) const
{
	for (size_t i = 0; i < fLayouts.size(); i++) {
		if (y < fLayouts[i]->top + fLayouts[i]->height)
			return y >= fLayouts[i]->top ? i : -1;
	}
	return -1;
}


// #pragma mark - layout


void
PostList::_LayoutAll()
{
	if (Window() == NULL)
		return;
	fWidth = Bounds().Width() + 1;
	fLayouts.clear();
	for (size_t i = 0; i < fRows.size(); i++) {
		fLayouts.push_back(std::unique_ptr<Layout>(new Layout));
		_LayoutRow(i);
	}
	_Place();
	Invalidate();
}


void
PostList::_LayoutRow(size_t index)
{
	if (index >= fLayouts.size())
		return;
	const float top = fLayouts[index]->top;
	fLayouts[index].reset(new Layout);
	Layout& layout = *fLayouts[index];
	const Row& row = *fRows[index];
	layout.top = top;
	layout.width = fWidth;
	switch (row.kind) {
		case ROW_POST:
			_LayoutPost(row, layout);
			break;
		case ROW_LINE:
			_LayoutLine(row, layout);
			break;
		case ROW_TAG:
			layout.height = px(38);
			break;
		case ROW_HEADING:
			layout.height = px(30);
			break;
		case ROW_PROFILE:
			_LayoutProfile(row, layout);
			break;
	}
}


void
PostList::_Place()
{
	float top = 0;
	for (size_t i = 0; i < fLayouts.size(); i++) {
		fLayouts[i]->top = top;
		top += fLayouts[i]->height;
	}
	// room for the line about loading under the last row
	if (!fRows.empty() && (fLoading || !fStateText.IsEmpty()))
		top += px(fEmptyButton->IsHidden(fEmptyButton) ? 44 : 84);
	fTotal = top;
	BScrollBar* const bar = ScrollBar(B_VERTICAL);
	if (bar != NULL) {
		const float height = Bounds().Height() + 1;
		bar->SetProportion(fTotal > 0 ? std::min(height / fTotal, 1.0f) : 1);
		bar->SetRange(0, std::max(fTotal - height, 0.0f));
		bar->SetSteps(px(40), std::max(height - px(40), 1.0f));
	}
	_PlaceControls();
}


static void
show_control(BView* view, bool show)
{
	if (show == view->IsHidden(view)) {
		if (show)
			view->Show();
		else
			view->Hide();
	}
}


void
PostList::_PlaceControls()
{
	const BRect bounds = Bounds();
	const bool empty = fRows.empty();
	const bool profile = !empty && fRows[0]->kind == ROW_PROFILE;
	const bool onlyProfile = fRows.size() == 1 && profile;
	// where the text of the state is: in the middle of what is free
	float middle = empty ? floorf(bounds.Height() / 2)
		: onlyProfile ? fTotal - px(24) : fTotal - px(22);
	if (!fEmptyButton->IsHidden(fEmptyButton)) {
		const BSize size = fEmptyButton->PreferredSize();
		if (!empty)
			middle -= px(20);
		fEmptyButton->MoveTo(floorf((fWidth - size.width) / 2),
			middle + px(22));
		fEmptyButton->ResizeTo(size.width, size.height);
	}
	if (!fPole->IsHidden(fPole)) {
		fPole->MoveTo(floorf((fWidth - px(150)) / 2), empty
			? middle + px(16) : middle + px(6));
		fPole->ResizeTo(px(150) - 1, px(12) - 1);
	}

	const bool buttons = profile && !fRows[0]->own;
	if (profile && !fLayouts.empty()) {
		const Row& row = *fRows[0];
		const Layout& layout = *fLayouts[0];
		const Relation& relation = row.relation;
		fFollowButton->SetLabel(word(relation.blocking ? "unblock"
			: relation.requested ? "cancelRequest"
			: relation.following ? "unfollow"
			: relation.followedBy ? "followBack"
			: row.person->locked ? "requestFollow" : "follow"));
		if (relation.blocking) {
			fFollowButton->SetLabel(word_with("unblock", "name",
				row.person->user));
		}
		fFollowButton->SetEnabled(relation.known);
		const BSize follow = fFollowButton->PreferredSize();
		const BSize message = fMessageButton->PreferredSize();
		const float right = fWidth - px(14);
		const float bottom = layout.top + px(104) + px(42);
		fFollowButton->MoveTo(right - follow.width, bottom - follow.height);
		fFollowButton->ResizeTo(follow.width, follow.height);
		fMessageButton->MoveTo(right - follow.width - px(8) - message.width,
			bottom - message.height);
		fMessageButton->ResizeTo(message.width, message.height);
		const BSize tabs = fTabs->PreferredSize();
		fTabs->MoveTo(px(14), layout.top + layout.tabsTop
			+ floorf((px(45) - tabs.height) / 2));
		fTabs->ResizeTo(tabs.width, tabs.height);
		if (fTabs->Value() != row.tab)
			fTabs->SetValue(row.tab);
	}
	show_control(fFollowButton, buttons);
	show_control(fMessageButton, buttons);
	show_control(fTabs, profile);
}


void
PostList::_LayoutPost(const Row& row, Layout& layout)
{
	const Post& post = *row.post;
	const float line = px(17);
	const float left = px(64);
	const float right = fWidth - px(14);
	const float width = std::max(right - left, px(80));
	layout.left = left;
	layout.avatar = BRect(px(14), px(11), px(54) - 1, px(51) - 1);
	layout.Add(SPOT_PERSON, layout.avatar);
	float y = px(11);
	if (post.booster != NULL) {
		layout.Add(SPOT_BOOSTER, BRect(left, y, right, y + px(16)));
		y += px(19);
	}
	layout.nameTop = y;
	const float nameWidth = std::min(width - px(50),
		fBold.StringWidth(post.author->name) + px(6)
			+ fPlain.StringWidth(post.author->address) + px(12));
	layout.Add(SPOT_PERSON, BRect(left, y, left + nameWidth, y + line - 1));
	y += line + px(1);

	const bool hidden = !post.warning.IsEmpty() && !row.showText;
	if (!post.warning.IsEmpty()) {
		y += px(5);
		const float button = std::max(px(60), std::max(
			fPlain.StringWidth(word("showPost")),
			fPlain.StringWidth(word("hidePost"))) + px(22));
		layout.warning.SetTo(post.warning, fPlain,
			width - button - px(26), line);
		const float height = std::max(layout.warning.Height() + px(12),
			px(38));
		layout.warningFrame = BRect(left, y, right - 1, y + height - 1);
		const float buttonTop = y + floorf((height - px(26)) / 2);
		layout.Add(SPOT_SHOW_TEXT, BRect(right - px(6) - button, buttonTop,
			right - px(6) - 1, buttonTop + px(26) - 1));
		y += height;
	}
	if (!hidden) {
		const PostText& text = row.translated ? row.translation : post.text;
		if (!text.text.IsEmpty()) {
			if (row.chosen || !post.warning.IsEmpty())
				y += px(5);
			layout.textTop = y;
			layout.text.SetTo(text, row.chosen ? fLarge : fPlain, width,
				row.chosen ? px(20) : line);
			y += layout.text.Height();
		}
		if (row.translated) {
			layout.originalTop = y + px(4);
			layout.Add(SPOT_ORIGINAL, BRect(left, y + px(4),
				left + fSmall.StringWidth(word("showOriginal")),
				y + px(20)));
			y += px(20);
		}
		if (post.poll != NULL) {
			y += px(7);
			y += _LayoutPoll(row, layout, left, y, width);
		}
		if (!post.media.empty()) {
			y += px(7);
			const size_t count = post.media.size();
			const float gap = px(4);
			if (count == 1) {
				float height = post.media[0].kind == MEDIA_SOUND
					|| post.media[0].kind == MEDIA_OTHER ? px(44)
					: std::min(width / post.media[0].aspect, px(320));
				height = std::max(floorf(height), px(44));
				layout.media.push_back(BRect(left, y, right - 1,
					y + height - 1));
				y += height;
			} else {
				const float cell = floorf((width - gap) / 2);
				const float height = floorf(cell * 0.66f);
				for (size_t i = 0; i < count; i++) {
					const bool last = i == count - 1 && count % 2 == 1;
					const float x = left + (i % 2) * (cell + gap);
					layout.media.push_back(BRect(x, y, last ? right - 1
						: x + cell - 1, y + height - 1));
					if (i % 2 == 1 || last)
						y += height + (i == count - 1 ? 0 : gap);
				}
			}
			layout.mediaFrame = BRect(left, layout.media[0].top, right - 1,
				y - 1);
			const bool covered = post.sensitive && post.warning.IsEmpty()
				&& !row.showMedia;
			if (covered)
				layout.Add(SPOT_SHOW_MEDIA, layout.mediaFrame);
			else {
				for (size_t i = 0; i < count; i++)
					layout.Add(SPOT_MEDIA, layout.media[i], i);
			}
		}
		if (post.quote != NULL || post.quoteGone) {
			y += px(7);
			float height = px(18) + line;
			if (post.quote != NULL) {
				const BString& warning = post.quote->warning;
				if (!warning.IsEmpty()) {
					layout.quote.SetTo(warning, fPlain, width - px(20), line,
						kQuoteLines);
				} else {
					layout.quote.SetTo(post.quote->text, fPlain,
						width - px(20), line, kQuoteLines);
				}
				height += layout.quote.Height();
			}
			layout.quoteFrame = BRect(left, y, right - 1, y + height - 1);
			if (post.quote != NULL)
				layout.Add(SPOT_QUOTE, layout.quoteFrame);
			y += height;
		}
	}
	if (row.chosen) {
		y += px(8);
		layout.factsTop = y;
		y += px(16);
	}
	y += px(3);
	layout.actionsTop = y;
	const struct {
		spot_kind	kind;
		int64		count;
		bool		done;
	} kActions[] = { { SPOT_REPLY, post.replies, false },
		{ SPOT_BOOST, post.boosts, post.boosted },
		{ SPOT_LIKE, post.likes, post.liked }, { SPOT_SAVE, 0, post.saved },
		{ SPOT_MORE, 0, false } };
	float x = left;
	for (size_t i = 0; i < B_COUNT_OF(kActions); i++) {
		float actionWidth = px(16);
		if (kActions[i].count > 0) {
			const BFont& font = kActions[i].done ? fSmallBold : fSmall;
			actionWidth += px(5) + ceilf(font.StringWidth(
				short_number(kActions[i].count)));
		}
		layout.Add(kActions[i].kind, BRect(x - px(6), y, x + actionWidth
			+ px(6), y + px(26) - 1));
		x += actionWidth + px(22);
	}
	y += px(26);
	layout.height = std::max(y + px(7), px(51) + px(7)) + 1;
}


float
PostList::_LayoutPoll(const Row& row, Layout& layout, float left, float top,
	float width)
{
	const Poll& poll = *row.post->poll;
	const float height = px(28);
	float y = top;
	const bool results = shows_results(row);
	for (size_t i = 0; i < poll.options.size(); i++) {
		if (!results) {
			layout.Add(SPOT_CHOICE, BRect(left, y, left + width - 1,
				y + height - 1), i);
		}
		y += height;
	}
	y += px(4);
	if (!results) {
		const float button = std::max(px(60), fPlain.StringWidth(word("vote"))
			+ px(22));
		layout.Add(SPOT_VOTE, BRect(left, y, left + button - 1,
			y + px(26) - 1));
		layout.Add(SPOT_RESULTS, BRect(left + button + px(10), y, left
			+ button + px(10) + fPlain.StringWidth(word("pollResults")),
			y + px(26) - 1));
		y += px(30);
	}
	y += px(16);
	layout.pollFrame = BRect(left, top, left + width - 1, y - 1);
	return y - top;
}


void
PostList::_LayoutLine(const Row& row, Layout& layout)
{
	layout.height = px(52);
	layout.avatar = BRect(px(14), px(10), px(46) - 1, px(42) - 1);
	layout.left = px(56);
	if (row.person != NULL)
		layout.Add(SPOT_PERSON, layout.avatar);
}


void
PostList::_LayoutProfile(const Row& row, Layout& layout)
{
	const Person& person = *row.person;
	const float line = px(17);
	const float left = px(14);
	const float width = std::max(fWidth - left * 2, px(80));
	layout.left = left;
	layout.avatar = BRect(left, px(74), left + px(72) - 1, px(146) - 1);
	float y = px(146) + px(8);
	layout.nameTop = y;
	y += px(22) + line;
	if (!person.about.text.IsEmpty()) {
		y += px(7);
		layout.textTop = y;
		layout.text.SetTo(person.about, fPlain, width, line);
		y += layout.text.Height();
	}
	if (!person.fields.empty()) {
		float names = 0;
		for (size_t i = 0; i < person.fields.size(); i++) {
			names = std::max(names,
				fPlain.StringWidth(person.fields[i].name));
		}
		names = ceilf(std::min(names, width * 0.4f));
		layout.fieldLeft = left + names + px(12);
		y += px(8);
		layout.fields.resize(person.fields.size());
		for (size_t i = 0; i < person.fields.size(); i++) {
			layout.fieldTops.push_back(y);
			layout.fields[i].SetTo(person.fields[i].value, fPlain,
				fWidth - left - layout.fieldLeft, line);
			y += std::max(layout.fields[i].Height(), line) + px(3);
		}
	}
	y += px(9);
	layout.countsTop = y;
	y += line + px(10) + 1;
	layout.tabsTop = y;
	layout.height = y + px(45);
}


// #pragma mark - drawing


void
PostList::_Text(const char* text, BPoint start, float width,
	const BFont& font, rgb_color color)
{
	if (width <= 0)
		return;
	BString cut(text);
	font.TruncateString(&cut, B_TRUNCATE_END, width);
	SetFont(&font);
	SetHighColor(color);
	DrawString(cut, start);
}


static rgb_color
mix(rgb_color a, rgb_color b, int percentOfB)
{
	return mix_color(a, b, percentOfB * 255 / 100);
}


void
PostList::Draw(BRect updateRect)
{
	Colors colors;
	colors.background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	colors.text = ui_color(B_DOCUMENT_TEXT_COLOR);
	colors.link = ui_color(B_LINK_TEXT_COLOR);
	colors.accent = ui_color(B_STATUS_BAR_COLOR);
	colors.panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	const bool light = colors.background.IsLight();
	colors.line = mix(colors.background, colors.text, 14);
	const rgb_color document = colors.background;
	const bool active = Window()->IsActive();

	for (size_t i = 0; i < fLayouts.size(); i++) {
		const Layout& layout = *fLayouts[i];
		if (layout.top > updateRect.bottom)
			break;
		if (layout.top + layout.height <= updateRect.top)
			continue;
		const Row& row = *fRows[i];
		const bool selected = row.id == fSelected && !row.chosen
			&& row.kind != ROW_PROFILE && row.kind != ROW_HEADING;
		colors.background = !selected ? document
			: active ? mix(document, colors.accent, light ? 18 : 36)
			: mix(document, colors.text, 10);
		colors.quiet = mix(colors.background, colors.text,
			selected ? 80 : light ? 66 : 70);
		colors.edge = mix(colors.background, colors.text, 14);
		const float bottom = layout.top + layout.height - 1;
		if (selected) {
			SetHighColor(colors.background);
			FillRect(BRect(0, layout.top, fWidth, bottom));
		}
		SetLowColor(colors.background);
		SetDrawingMode(B_OP_OVER);
		// the line to the post above and the one under it
		if (row.kind == ROW_POST && row.thread) {
			SetHighColor(colors.line);
			FillRect(BRect(px(33), layout.top + px(55), px(33) + px(2) - 1,
				bottom));
		}
		switch (row.kind) {
			case ROW_POST:
				_DrawPost(row, layout, layout.top, colors);
				break;
			case ROW_LINE:
			case ROW_TAG:
				_DrawLine(row, layout, layout.top, colors);
				break;
			case ROW_HEADING:
				_Text(row.title, BPoint(px(14), baseline(layout.top,
					layout.height, fSmall)), fWidth - px(28), fSmall,
					colors.quiet);
				break;
			case ROW_PROFILE:
				_DrawProfile(row, layout, layout.top, colors);
				break;
		}
		SetDrawingMode(B_OP_COPY);
		SetHighColor(colors.line);
		StrokeLine(BPoint(row.kind == ROW_POST && row.thread ? px(64) : 0,
			bottom), BPoint(fWidth, bottom));
	}
	colors.background = document;
	colors.quiet = mix(document, colors.text, light ? 66 : 70);
	SetLowColor(document);
	_DrawState(colors);
	if (IsFocus() && active && fSelected.IsEmpty() && !fRows.empty()) {
		SetHighColor(keyboard_navigation_color());
		StrokeRect(Bounds());
	}
}


void
PostList::_DrawState(const Colors& colors)
{
	const char* const text = fLoading ? word("loading") : fStateText.String();
	if (text[0] == '\0')
		return;
	const bool empty = fRows.empty();
	// long in some languages: it is set in lines, in the middle
	TextBlock block;
	const float width = std::min(fWidth - px(40), px(320));
	block.SetTo(text, fPlain, width, px(17));
	const float middle = empty ? floorf(Bounds().Height() / 2)
		: fTotal - px(fEmptyButton->IsHidden(fEmptyButton) ? 22 : 42);
	const float top = empty ? middle + px(10) - block.Height()
		: middle - px(fLoading ? 14 : 8);
	const float textWidth = block.Height() <= px(17)
		? fPlain.StringWidth(text) : width;
	SetDrawingMode(B_OP_OVER);
	block.Draw(this, BPoint(floorf((fWidth - textWidth) / 2), top),
		colors.quiet, colors.link);
	SetDrawingMode(B_OP_COPY);
}


void
PostList::_DrawPerson(const PersonRef& person, BRect circle,
	const Colors& colors)
{
	const PictureRef picture = person == NULL ? NULL
		: fPictures.Person(person->picture, fServer, circle.Width() + 1);
	if (picture != NULL) {
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(picture.get(), circle);
	} else {
		SetHighColor(mix(colors.background, colors.text, 12));
		r5_fill_ellipse(this, circle);
		const float side = floorf(circle.Width() * 0.6f);
		const BBitmap* const person = icon(ICON_PERSON, side);
		if (person != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(person, BPoint(
				floorf(circle.left + (circle.Width() + 1 - side) / 2),
				floorf(circle.top + (circle.Height() + 1 - side) / 2)));
		}
	}
	SetHighColor(colors.edge);
	StrokeEllipse(circle);
	SetDrawingMode(B_OP_OVER);
}


void
PostList::_DrawButton(BRect frame, const char* label, bool pressed,
	bool enabled)
{
	uint32 flags = 0;
	if (pressed)
		flags |= BControlLook::B_ACTIVATED;
	if (!enabled)
		flags |= BControlLook::B_DISABLED;
	const rgb_color base = ui_color(B_CONTROL_BACKGROUND_COLOR);
	const rgb_color text = ui_color(B_CONTROL_TEXT_COLOR);
	SetDrawingMode(B_OP_COPY);
	SetFont(&fPlain);
	BRect rect = frame;
	be_control_look->DrawButtonFrame(this, rect, frame, base, LowColor(),
		flags);
	be_control_look->DrawButtonBackground(this, rect, frame, base, flags);
	be_control_look->DrawLabel(this, label, rect, frame, base, flags,
		BAlignment(B_ALIGN_CENTER, B_ALIGN_MIDDLE), &text);
	SetDrawingMode(B_OP_OVER);
}


bool
PostList::_IsPressed(const Layout& layout, const Spot& spot) const
{
	return fInside && fPressedRow >= 0
		&& fPressedRow < (int32)fLayouts.size()
		&& fLayouts[fPressedRow].get() == &layout
		&& fPressed.kind == spot.kind && fPressed.index == spot.index;
}


static void
draw_icon(BView* view, icon_id id, BPoint where, bool faded = false)
{
	const BBitmap* const bitmap = icon(id, px(16), faded);
	if (bitmap == NULL)
		return;
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->DrawBitmap(bitmap, where);
	view->SetDrawingMode(B_OP_OVER);
}


static BString
facts_of(const Post& post)
{
	BString date;
	BString text;
	BDateTimeFormat().Format(text, post.created, B_MEDIUM_DATE_FORMAT,
		B_SHORT_TIME_FORMAT);
	text << " \xc2\xb7 " << word(post.visibility == VISIBLE_PUBLIC ? "public"
		: post.visibility == VISIBLE_UNLISTED ? "unlisted"
		: post.visibility == VISIBLE_FOLLOWERS ? "followersOnly"
		: "private");
	if (post.edited != 0) {
		BDateTimeFormat().Format(date, post.edited, B_MEDIUM_DATE_FORMAT,
			B_SHORT_TIME_FORMAT);
		text << " \xc2\xb7 " << word_with("edited", "date", date);
	}
	return text;
}


void
PostList::_DrawPost(const Row& row, const Layout& layout, float top,
	const Colors& colors)
{
	const Post& post = *row.post;
	const float left = layout.left;
	const float right = fWidth - px(14);
	const float line = px(17);
	_DrawPerson(post.author, layout.avatar.OffsetByCopy(0, top), colors);
	if (post.booster != NULL) {
		draw_icon(this, ICON_BOOST, BPoint(left, top + px(11)));
		_Text(word_with("boosted", "name", post.booster->name),
			BPoint(left + px(22), baseline(top + px(11), px(16), fSmall)),
			right - left - px(22), fSmall, colors.quiet);
	}

	const float base = baseline(top + layout.nameTop, line, fPlain);
	const BString age = short_age(post.created, time(NULL));
	const float ageWidth = ceilf(fPlain.StringWidth(age));
	_Text(age, BPoint(right - ageWidth, base), ageWidth + 1, fPlain,
		colors.quiet);
	const float room = right - ageWidth - px(8) - left;
	const float nameWidth = std::min(ceilf(fBold.StringWidth(
		post.author->name)), room);
	_Text(post.author->name, BPoint(left, base), nameWidth + 1, fBold,
		colors.text);
	BString address("@");
	address << post.author->address;
	_Text(address, BPoint(left + nameWidth + px(6), base),
		room - nameWidth - px(6), fPlain, colors.quiet);

	const float radius = theme_corner_radius(B_THEME_CORNER_CARD);
	if (!post.warning.IsEmpty()) {
		const BRect frame = layout.warningFrame.OffsetByCopy(0, top);
		SetHighColor(colors.line);
		r5_fill_round_rect(this, frame, radius, radius);
		SetHighColor(colors.panel);
		r5_fill_round_rect(this, frame.InsetByCopy(1, 1),
			std::max(radius - 1, 0.0f), std::max(radius - 1, 0.0f));
		SetLowColor(colors.panel);
		SetDrawingMode(B_OP_OVER);
		layout.warning.Draw(this, BPoint(frame.left + px(10), frame.top
			+ floorf((frame.Height() + 1 - layout.warning.Height()) / 2)),
			ui_color(B_PANEL_TEXT_COLOR), colors.link);
		for (size_t i = 0; i < layout.spots.size(); i++) {
			if (layout.spots[i].kind == SPOT_SHOW_TEXT) {
				_DrawButton(layout.spots[i].frame.OffsetByCopy(0, top),
					word(row.showText ? "hidePost" : "showPost"),
					_IsPressed(layout, layout.spots[i]));
			}
		}
		SetLowColor(colors.background);
	}
	layout.text.Draw(this, BPoint(left, top + layout.textTop), colors.text,
		colors.link);
	if (layout.originalTop > 0) {
		const float width = ceilf(fSmall.StringWidth(word("showOriginal")));
		const float originalBase = baseline(top + layout.originalTop, px(16),
			fSmall);
		_Text(word("showOriginal"), BPoint(left, originalBase), width + 1,
			fSmall, colors.link);
		if (!row.translatedBy.IsEmpty()) {
			BString by("\xc2\xb7 ");
			by << row.translatedBy;
			_Text(by, BPoint(left + width + px(5), originalBase),
				right - left - width - px(5), fSmall, colors.quiet);
		}
	}
	if (layout.pollFrame.IsValid())
		_DrawPoll(row, layout, top, colors);
	if (!layout.media.empty())
		_DrawMedia(row, layout, top, colors);
	if (layout.quoteFrame.IsValid()) {
		const BRect frame = layout.quoteFrame.OffsetByCopy(0, top);
		SetHighColor(mix(colors.background, colors.text, 20));
		r5_fill_round_rect(this, frame, radius, radius);
		SetHighColor(colors.background);
		r5_fill_round_rect(this, frame.InsetByCopy(1, 1),
			std::max(radius - 1, 0.0f), std::max(radius - 1, 0.0f));
		const float quoteLeft = frame.left + px(10);
		const float quoteBase = baseline(frame.top + px(9), line, fPlain);
		const float quoteRoom = frame.Width() - px(20);
		if (post.quote == NULL) {
			_Text(word("quoteGone"), BPoint(quoteLeft, quoteBase), quoteRoom,
				fPlain, colors.quiet);
		} else {
			const Person& author = *post.quote->author;
			const float width = std::min(ceilf(fBold.StringWidth(
				author.name)), quoteRoom);
			_Text(author.name, BPoint(quoteLeft, quoteBase), width + 1,
				fBold, colors.text);
			BString quoteAddress("@");
			quoteAddress << author.address;
			_Text(quoteAddress, BPoint(quoteLeft + width + px(6), quoteBase),
				quoteRoom - width - px(6), fPlain, colors.quiet);
			layout.quote.Draw(this, BPoint(quoteLeft, frame.top + px(9)
				+ line), colors.text, colors.link);
		}
	}
	if (row.chosen) {
		_Text(facts_of(post), BPoint(left, baseline(top + layout.factsTop,
			px(16), fSmall)), right - left, fSmall, colors.quiet);
	}
	_DrawActions(row, layout, top, colors);
}


void
PostList::_DrawActions(const Row& row, const Layout& layout, float top,
	const Colors& colors)
{
	const Post& post = *row.post;
	for (size_t i = 0; i < layout.spots.size(); i++) {
		const Spot& spot = layout.spots[i];
		icon_id id = ICON_NONE;
		int64 count = 0;
		bool done = false;
		bool faded = false;
		switch (spot.kind) {
			case SPOT_REPLY:
				id = ICON_REPLY;
				count = post.replies;
				break;
			case SPOT_BOOST:
				id = ICON_BOOST;
				count = post.boosts;
				done = post.boosted;
				faded = !done;
				break;
			case SPOT_LIKE:
				done = post.liked;
				id = done ? ICON_STAR : ICON_STAR_OFF;
				count = post.likes;
				break;
			case SPOT_SAVE:
				id = ICON_SAVE;
				done = post.saved;
				faded = !done;
				break;
			case SPOT_MORE:
				break;
			default:
				continue;
		}
		const BRect frame = spot.frame.OffsetByCopy(0, top);
		if (_IsPressed(layout, spot)) {
			SetHighColor(mix(colors.background, colors.text, 11));
			const float radius = theme_corner_radius(B_THEME_CORNER_CONTROL);
			r5_fill_round_rect(this, frame, radius, radius);
		}
		const BPoint where(frame.left + px(6), frame.top + px(5));
		if (spot.kind == SPOT_MORE) {
			r5_glyph_draw(this, R5_GLYPH_MORE, BRect(where.x, where.y,
				where.x + px(16) - 1, where.y + px(16) - 1), colors.quiet);
			continue;
		}
		draw_icon(this, id, where, faded);
		if (count > 0) {
			_Text(short_number(count), BPoint(where.x + px(21),
				baseline(frame.top, px(26), fSmall)), px(80),
				done ? fSmallBold : fSmall, done ? colors.link
				: colors.quiet);
		}
	}
}


static void
clip_round(BView* view, BRect frame, float radius)
{
	if (radius <= 0) {
		view->ClipToRect(frame);
		return;
	}
	const float right = frame.right + 1;
	const float bottom = frame.bottom + 1;
	const float k = radius * 0.4477f;
	BShape shape;
	shape.MoveTo(BPoint(frame.left + radius, frame.top));
	shape.LineTo(BPoint(right - radius, frame.top));
	shape.BezierTo(BPoint(right - k, frame.top), BPoint(right, frame.top + k),
		BPoint(right, frame.top + radius));
	shape.LineTo(BPoint(right, bottom - radius));
	shape.BezierTo(BPoint(right, bottom - k), BPoint(right - k, bottom),
		BPoint(right - radius, bottom));
	shape.LineTo(BPoint(frame.left + radius, bottom));
	shape.BezierTo(BPoint(frame.left + k, bottom),
		BPoint(frame.left, bottom - k), BPoint(frame.left, bottom - radius));
	shape.LineTo(BPoint(frame.left, frame.top + radius));
	shape.BezierTo(BPoint(frame.left, frame.top + k),
		BPoint(frame.left + k, frame.top),
		BPoint(frame.left + radius, frame.top));
	shape.Close();
	view->MovePenTo(B_ORIGIN);
	view->ClipToShape(&shape);
}


// The part of the picture that fills the frame.
static void
draw_covering(BView* view, const BBitmap* picture, BRect frame)
{
	BRect source = picture->Bounds();
	const float width = source.Width() + 1;
	const float height = source.Height() + 1;
	const float wanted = (frame.Width() + 1) / (frame.Height() + 1);
	if (width / height > wanted)
		source.InsetBy(floorf((width - height * wanted) / 2), 0);
	else
		source.InsetBy(0, floorf((height - width / wanted) / 2));
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->DrawBitmap(picture, source, frame, B_FILTER_BITMAP_BILINEAR);
	view->SetDrawingMode(B_OP_OVER);
}


void
PostList::_DrawMedia(const Row& row, const Layout& layout, float top,
	const Colors& colors)
{
	const Post& post = *row.post;
	const float radius = theme_corner_radius(B_THEME_CORNER_CARD);
	const bool covered = post.sensitive && post.warning.IsEmpty()
		&& !row.showMedia;
	const rgb_color plate = mix(colors.background, colors.text, 8);
	if (covered) {
		const BRect frame = layout.mediaFrame.OffsetByCopy(0, top);
		SetHighColor(plate);
		r5_fill_round_rect(this, frame, radius, radius);
		SetLowColor(plate);
		const char* const label = word("showMedia");
		const float width = std::max(px(60), fPlain.StringWidth(label)
			+ px(22));
		BRect button(0, 0, width - 1, px(26) - 1);
		button.OffsetTo(floorf(frame.left + (frame.Width() - width) / 2),
			floorf(frame.top + (frame.Height() - px(26)) / 2));
		_DrawButton(button, label, _IsPressed(layout, layout.spots.back()));
		const char* const text = word("sensitive");
		const float textWidth = ceilf(fPlain.StringWidth(text));
		if (button.top - frame.top > px(24)) {
			_Text(text, BPoint(floorf(frame.left + (frame.Width()
				- textWidth) / 2), button.top - px(10)), textWidth + 1,
				fPlain, colors.text);
		}
		SetLowColor(colors.background);
		return;
	}
	for (size_t i = 0; i < layout.media.size(); i++) {
		const Media& media = post.media[i];
		const BRect frame = layout.media[i].OffsetByCopy(0, top);
		picture_state state = PICTURE_MISSING;
		PictureRef picture;
		if (!media.preview.IsEmpty()) {
			picture = fPictures.Preview(media.preview, fServer,
				frame.Width() + 1, frame.Height() + 1, &state);
		}
		SetHighColor(plate);
		r5_fill_round_rect(this, frame, radius, radius);
		if (picture != NULL) {
			PushState();
			clip_round(this, frame, radius);
			draw_covering(this, picture.get(), frame);
			PopState();
			SetDrawingMode(B_OP_OVER);
		} else if (state == PICTURE_MISSING) {
			// what it is, when it cannot be shown
			const BString text = media.description.IsEmpty()
				? BString(media.kind == MEDIA_PICTURE ? "" : word("mediaTab"))
				: media.description;
			TextBlock block;
			const float space = frame.Height() - px(12);
			block.SetTo(text, fSmall, frame.Width() - px(48), px(15),
				std::max((int32)(space / px(15)), (int32)1));
			draw_icon(this, ICON_IMAGE, BPoint(frame.left + px(12),
				floorf(frame.top + (frame.Height() - px(16)) / 2)));
			block.Draw(this, BPoint(frame.left + px(38), floorf(frame.top
				+ (frame.Height() - block.Height()) / 2)), colors.text,
				colors.link);
		}
		if (media.kind == MEDIA_VIDEO || media.kind == MEDIA_MOVING
			|| media.kind == MEDIA_SOUND) {
			// a sign that it can be played
			const float side = std::min(px(40), frame.Height() * 0.7f);
			BRect circle(0, 0, side - 1, side - 1);
			circle.OffsetTo(floorf(media.kind == MEDIA_SOUND
				? frame.right - side - px(8)
				: frame.left + (frame.Width() - side) / 2),
				floorf(frame.top + (frame.Height() - side) / 2));
			SetHighColor(0, 0, 0, 170);
			r5_fill_ellipse(this, circle);
			SetHighColor(255, 255, 255);
			const float x = circle.left + side * 0.4f;
			FillTriangle(BPoint(x, circle.top + side * 0.3f),
				BPoint(x, circle.top + side * 0.7f),
				BPoint(circle.left + side * 0.72f, circle.top + side * 0.5f));
		}
		if (!media.description.IsEmpty() && picture != NULL) {
			BFont small(fSmallBold);
			small.SetSize(fPlain.Size() * 10 / 12);
			const float width = ceilf(small.StringWidth(word("alt")))
				+ px(14);
			BRect badge(frame.left + px(7), frame.bottom - px(7) - px(18)
				+ 1, 0, frame.bottom - px(7));
			badge.right = badge.left + width - 1;
			SetHighColor(0, 0, 0, 173);
			r5_fill_round_rect(this, badge, px(9), px(9));
			_Text(word("alt"), BPoint(badge.left + px(7),
				baseline(badge.top, px(18), small)), width, small,
				make_color(255, 255, 255));
		}
		SetHighColor(colors.edge);
		if (radius > 0)
			StrokeRoundRect(frame, radius, radius);
		else
			StrokeRect(frame);
	}
}


void
PostList::_DrawPoll(const Row& row, const Layout& layout, float top,
	const Colors& colors)
{
	const Poll& poll = *row.post->poll;
	const BRect frame = layout.pollFrame.OffsetByCopy(0, top);
	const float height = px(28);
	const bool results = shows_results(row);
	const double total = poll.multiple && poll.voters > 0 ? poll.voters
		: poll.votes;
	const float radius = theme_corner_radius(B_THEME_CORNER_CONTROL);
	bool chosen = false;
	for (size_t i = 0; i < poll.options.size(); i++) {
		const Poll::Option& option = poll.options[i];
		const BRect line(frame.left, frame.top + i * height, frame.right,
			frame.top + (i + 1) * height - 1);
		float x = line.left + px(8);
		const float base = baseline(line.top, height, fPlain);
		if (results) {
			const double share = total > 0 && option.votes > 0
				? std::min(option.votes / total, 1.0) : 0;
			BRect bar(line.left, line.top + 2, line.left + std::max(
				floorf(line.Width() * share), radius * 2), line.bottom - 2);
			SetHighColor(mix(colors.background, colors.accent,
				option.own ? 34 : 18));
			if (share > 0)
				r5_fill_round_rect(this, bar, radius, radius);
			BString percent;
			percent << (int32)round(share * 100) << '%';
			_Text(percent, BPoint(x, base), px(40), fBold, colors.text);
			x += px(44);
		} else {
			const bool on = i < row.votes.size() && row.votes[i];
			chosen |= on;
			BRect box(x, line.top + px(7), x + px(14) - 1,
				line.top + px(21) - 1);
			const uint32 flags = on ? BControlLook::B_ACTIVATED : 0;
			const rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
			SetDrawingMode(B_OP_COPY);
			if (poll.multiple)
				be_control_look->DrawCheckBox(this, box, box, base, flags);
			else
				be_control_look->DrawRadioButton(this, box, box, base, flags);
			SetDrawingMode(B_OP_OVER);
			x += px(22);
		}
		_Text(option.title, BPoint(x, base), line.right - x, option.own
			? fBold : fPlain, colors.text);
	}
	for (size_t i = 0; i < layout.spots.size(); i++) {
		const Spot& spot = layout.spots[i];
		if (spot.kind == SPOT_VOTE) {
			_DrawButton(spot.frame.OffsetByCopy(0, top), word("vote"),
				_IsPressed(layout, spot), chosen);
		} else if (spot.kind == SPOT_RESULTS) {
			_Text(word("pollResults"), BPoint(spot.frame.left,
				baseline(top + spot.frame.top, px(26), fPlain)),
				spot.frame.Width() + 2, fPlain, colors.link);
		}
	}
	BString facts = poll.voters >= 0 ? word_count("pollPeople", poll.voters)
		: word_count("pollVotes", poll.votes);
	if (poll.ended)
		facts << " \xc2\xb7 " << word("pollClosed");
	_Text(facts, BPoint(frame.left, baseline(frame.bottom + 1 - px(16),
		px(16), fSmall)), frame.Width(), fSmall, colors.quiet);
}


void
PostList::_DrawLine(const Row& row, const Layout& layout, float top,
	const Colors& colors)
{
	const float right = fWidth - px(14);
	if (row.kind == ROW_TAG) {
		draw_icon(this, ICON_TAG, BPoint(px(14), floorf(top
			+ (layout.height - 1 - px(16)) / 2)));
		_Text(row.title, BPoint(px(40), baseline(top, layout.height - 1,
			fPlain)), right - px(40), fPlain, colors.text);
		return;
	}
	const float line = px(17);
	const float left = layout.left;
	_DrawPerson(row.person, layout.avatar.OffsetByCopy(0, top), colors);
	float end = right;
	if (row.icon != ICON_NONE) {
		end -= px(16);
		draw_icon(this, row.icon, BPoint(end, floorf(top + (layout.height
			- px(16)) / 2)));
		end -= px(10);
	}
	const float first = baseline(top + px(9), line, fPlain);
	const BString age = short_age(row.when, time(NULL));
	const float ageWidth = ceilf(fPlain.StringWidth(age));
	_Text(age, BPoint(end - ageWidth, first), ageWidth + 1, fPlain,
		colors.quiet);
	const BFont& font = row.unread ? fBold : fPlain;
	_Text(row.title, BPoint(left, first), end - ageWidth - px(8) - left,
		font, colors.text);
	BString detail(row.detail);
	detail.ReplaceAll('\n', ' ');
	_Text(detail, BPoint(left, baseline(top + px(26), line, fPlain)),
		end - left, font, colors.quiet);
}


void
PostList::_DrawProfile(const Row& row, const Layout& layout, float top,
	const Colors& colors)
{
	const Person& person = *row.person;
	const float left = layout.left;
	const float width = fWidth - left * 2;
	const float line = px(17);
	const BRect banner(0, top, fWidth - 1, top + px(104) - 1);
	SetHighColor(mix(colors.background, colors.text, 10));
	FillRect(banner);
	const PictureRef picture = fPictures.Preview(person.banner, fServer,
		banner.Width() + 1, banner.Height() + 1);
	if (picture != NULL)
		draw_covering(this, picture.get(), banner);
	const BRect avatar = layout.avatar.OffsetByCopy(0, top);
	SetHighColor(colors.background);
	r5_fill_ellipse(this, avatar.InsetByCopy(-px(3), -px(3)));
	_DrawPerson(row.person, avatar, colors);

	_Text(person.name, BPoint(left, baseline(top + layout.nameTop, px(22),
		fTitle)), width, fTitle, colors.text);
	BString address("@");
	address << person.address;
	if (person.bot)
		address << " \xc2\xb7 " << word("bot");
	if (row.relation.followedBy)
		address << " \xc2\xb7 " << word("followsYou");
	if (row.relation.muting)
		address << " \xc2\xb7 " << word("muted");
	if (row.relation.blocking)
		address << " \xc2\xb7 " << word("blocked");
	_Text(address, BPoint(left, baseline(top + layout.nameTop + px(22), line,
		fPlain)), width, fPlain, colors.quiet);
	layout.text.Draw(this, BPoint(left, top + layout.textTop), colors.text,
		colors.link);
	for (size_t i = 0; i < layout.fields.size(); i++) {
		BString name(person.fields[i].name);
		const float room = layout.fieldLeft - px(12) - left;
		fPlain.TruncateString(&name, B_TRUNCATE_END, room);
		_Text(name, BPoint(left + room - fPlain.StringWidth(name),
			baseline(top + layout.fieldTops[i], line, fPlain)), room + 1,
			fPlain, colors.quiet);
		layout.fields[i].Draw(this, BPoint(layout.fieldLeft,
			top + layout.fieldTops[i]), colors.text, colors.link);
	}

	const struct {
		const char*	id;
		int64		count;
	} kCounts[] = { { "posts", person.posts },
		{ "following", person.following },
		{ "followers", person.followers } };
	float x = left;
	const float base = baseline(top + layout.countsTop, line, fPlain);
	for (size_t i = 0; i < B_COUNT_OF(kCounts); i++) {
		// the number bold, wherever the language puts it
		const BString number = short_number(kCounts[i].count);
		BString text = word_count(kCounts[i].id, kCounts[i].count);
		const int32 at = std::max(text.FindFirst(number), (int32)0);
		const BString before(text.String(), at);
		const BString after(text.String() + std::min(at + number.Length(),
			text.Length()));
		const struct {
			const BString&	text;
			const BFont&	font;
		} kParts[] = { { before, fPlain }, { number, fBold },
			{ after, fPlain } };
		for (size_t j = 0; j < B_COUNT_OF(kParts); j++) {
			_Text(kParts[j].text, BPoint(x, base), fWidth - x, kParts[j].font,
				colors.text);
			x += kParts[j].font.StringWidth(kParts[j].text);
		}
		x = ceilf(x) + px(18);
	}
	SetHighColor(colors.line);
	StrokeLine(BPoint(0, top + layout.tabsTop - 1),
		BPoint(fWidth, top + layout.tabsTop - 1));
}


// #pragma mark - the person


Spot
PostList::_SpotAt(BPoint where, int32* _row) const
{
	Spot spot;
	*_row = _RowAt(where.y);
	if (*_row < 0)
		return spot;
	const Layout& layout = *fLayouts[*_row];
	where.y -= layout.top;
	const bool profile = fRows[*_row]->kind == ROW_PROFILE;
	int32 link = layout.text.LinkAt(where
		- BPoint(layout.left, layout.textTop));
	if (link >= 0) {
		spot.kind = profile ? SPOT_ABOUT_LINK : SPOT_LINK;
		spot.index = link;
		return spot;
	}
	for (size_t i = 0; i < layout.fields.size(); i++) {
		link = layout.fields[i].LinkAt(where
			- BPoint(layout.fieldLeft, layout.fieldTops[i]));
		if (link >= 0) {
			spot.kind = SPOT_FIELD_LINK;
			spot.index = i;
			spot.part = link;
			return spot;
		}
	}
	for (size_t i = 0; i < layout.spots.size(); i++) {
		if (layout.spots[i].frame.Contains(where))
			return layout.spots[i];
	}
	return spot;
}


void
PostList::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	if (width + 1 != fWidth) {
		_LayoutAll();
	} else {
		_Place();
		Invalidate();
	}
}


void
PostList::WindowActivated(bool active)
{
	BView::WindowActivated(active);
	Invalidate();
}


void
PostList::MakeFocus(bool focus)
{
	if (IsFocus() == focus)
		return;
	BView::MakeFocus(focus);
	if (fSelected.IsEmpty())
		Invalidate();
}


void
PostList::MouseDown(BPoint where)
{
	MakeFocus(true);
	const BMessage* const message = Window()->CurrentMessage();
	int32 index;
	const Spot spot = _SpotAt(where, &index);
	if (index < 0)
		return;
	const RowRef row = fRows[index];
	const bool canSelect = row->kind != ROW_PROFILE
		&& row->kind != ROW_HEADING;
	if (message != NULL && (message->GetInt32("buttons", 0)
			& B_SECONDARY_MOUSE_BUTTON) != 0) {
		if (canSelect)
			Select(row, false);
		fListener->MenuAsked(this, row, ConvertToScreen(where));
		return;
	}
	if (spot.kind != SPOT_NONE) {
		fPressed = spot;
		fPressedRow = index;
		fInside = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		_InvalidateRow(index);
		return;
	}
	if (canSelect) {
		Select(row, false);
		fListener->RowOpened(this, row);
	}
}


void
PostList::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	int32 index;
	const Spot spot = _SpotAt(where, &index);
	if (fPressedRow >= 0) {
		const bool inside = index == fPressedRow && spot.kind == fPressed.kind
			&& spot.index == fPressed.index;
		if (inside != fInside) {
			fInside = inside;
			_InvalidateRow(fPressedRow);
		}
	} else if (transit != B_EXITED_VIEW) {
		const bool link = spot.kind == SPOT_LINK
			|| spot.kind == SPOT_ABOUT_LINK || spot.kind == SPOT_FIELD_LINK
			|| spot.kind == SPOT_ORIGINAL || spot.kind == SPOT_RESULTS;
		BCursor cursor(link ? B_CURSOR_ID_FOLLOW_LINK
			: B_CURSOR_ID_SYSTEM_DEFAULT);
		SetViewCursor(&cursor);
	}
	BView::MouseMoved(where, transit, drag);
}


void
PostList::MouseUp(BPoint where)
{
	if (fPressedRow < 0)
		return;
	const int32 index = fPressedRow;
	const bool fire = fInside && index < (int32)fRows.size();
	const Spot spot = fPressed;
	fPressedRow = -1;
	fInside = false;
	_InvalidateRow(index);
	if (!fire)
		return;
	const RowRef row = fRows[index];
	if (row->kind == ROW_POST && !row->chosen)
		Select(row, false);
	switch (spot.kind) {
		case SPOT_SHOW_TEXT:
			row->showText = !row->showText;
			RowChanged(row);
			break;
		case SPOT_SHOW_MEDIA:
			row->showMedia = true;
			RowChanged(row);
			break;
		case SPOT_ORIGINAL:
			row->translated = false;
			RowChanged(row);
			break;
		case SPOT_RESULTS:
			row->showResults = true;
			RowChanged(row);
			break;
		case SPOT_CHOICE:
		{
			// the post may have been loaded again since the button went down
			const std::shared_ptr<Poll> poll(row->post->poll);
			if (poll == NULL || spot.index < 0
				|| spot.index >= (int32)poll->options.size()) {
				break;
			}
			row->votes.resize(poll->options.size(), false);
			const bool on = !row->votes[spot.index];
			if (!poll->multiple)
				row->votes.assign(row->votes.size(), false);
			row->votes[spot.index] = on;
			_InvalidateRow(index);
			break;
		}
		default:
		{
			const BRect frame = spot.frame.OffsetByCopy(0,
				fLayouts[index]->top);
			fListener->SpotPressed(this, row, spot,
				ConvertToScreen(spot.kind == SPOT_MORE
					? frame.LeftBottom() : where));
			break;
		}
	}
}


void
PostList::_MoveSelection(int32 by)
{
	int32 index = -1;
	for (size_t i = 0; i < fRows.size(); i++) {
		if (fRows[i]->id == fSelected)
			index = i;
	}
	if (index < 0) {
		// from what is in view
		index = _RowAt(Bounds().top + 1) - (by > 0 ? 1 : 0);
		if (by < 0)
			return;
	}
	for (index += by; index >= 0 && index < (int32)fRows.size(); index += by) {
		if (fRows[index]->kind != ROW_PROFILE
			&& fRows[index]->kind != ROW_HEADING) {
			Select(fRows[index]);
			if (index >= (int32)fRows.size() - 3)
				fListener->EndReached(this);
			return;
		}
	}
	if (by < 0)
		ScrollToTop();
}


void
PostList::KeyDown(const char* bytes, int32 count)
{
	const float page = Bounds().Height() - px(40);
	const float end = std::max(fTotal - Bounds().Height() - 1, 0.0f);
	const float top = Bounds().top;
	switch (bytes[0]) {
		case B_UP_ARROW:
			_MoveSelection(-1);
			break;
		case B_DOWN_ARROW:
			_MoveSelection(1);
			break;
		case B_PAGE_UP:
			ScrollTo(BPoint(0, std::max(top - page, 0.0f)));
			break;
		case B_PAGE_DOWN:
		case B_SPACE:
			ScrollTo(BPoint(0, std::min(top + page, end)));
			break;
		case B_HOME:
			ScrollToTop();
			break;
		case B_END:
			ScrollTo(BPoint(0, end));
			break;
		case B_ENTER:
		{
			const RowRef row = Selection();
			if (row != NULL)
				fListener->RowOpened(this, row);
			break;
		}
		default:
			BView::KeyDown(bytes, count);
			break;
	}
}


void
PostList::ScrollTo(BPoint where)
{
	BView::ScrollTo(where);
	if (!fRows.empty() && !fLoading
		&& where.y + Bounds().Height() > fTotal - px(600)) {
		fListener->EndReached(this);
	}
}


bool
PostList::GetToolTipAt(BPoint where, BToolTip** _tip)
{
	int32 index;
	const Spot spot = _SpotAt(where, &index);
	if (index < 0)
		return false;
	const Row& row = *fRows[index];
	BString text;
	switch (spot.kind) {
		case SPOT_REPLY:
			text = word("reply");
			break;
		case SPOT_BOOST:
			text = word(row.post->boosted ? "unboost" : "boost");
			break;
		case SPOT_LIKE:
			text = word(row.post->liked ? "unlike" : "like");
			break;
		case SPOT_SAVE:
			text = word(row.post->saved ? "unsave" : "save");
			break;
		case SPOT_MORE:
			text = word("more");
			break;
		case SPOT_MEDIA:
			text = row.post->media[spot.index].description;
			break;
		case SPOT_LINK:
		{
			const PostText& shown = row.translated ? row.translation
				: row.post->text;
			if (spot.index < (int32)shown.links.size()
				&& shown.links[spot.index].kind == LINK_WEB) {
				// the text of a link does not have to be where it goes
				text = short_address(shown.links[spot.index].address);
			}
			break;
		}
		case SPOT_ABOUT_LINK:
			text = short_address(row.person->about.links[spot.index].address);
			break;
		case SPOT_FIELD_LINK:
			text = short_address(row.person->fields[spot.index].value
				.links[spot.part].address);
			break;
		default:
			break;
	}
	if (text.IsEmpty())
		return false;
	// a description can be 1500 characters
	std::vector<float> widths(text.CountChars(), 0.0f);
	be_plain_font->GetEscapements(text, widths.size(), &widths[0]);
	for (size_t i = 0; i < widths.size(); i++)
		widths[i] *= be_plain_font->Size();
	std::vector<int32> lines;
	break_lines(text, widths, px(320), &lines);
	BString set;
	for (size_t i = 0; i + 1 < lines.size() && i < 60; i += 2) {
		if (i > 0)
			set << '\n';
		set << BString(text.String() + lines[i], lines[i + 1] - lines[i]);
	}
	SetToolTip(set.String());
	return BView::GetToolTipAt(where, _tip);
}
