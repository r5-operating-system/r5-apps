/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 */


#include "StatsView.h"

#include <Button.h>
#include <CardLayout.h>
#include <Catalog.h>
#include <SpaceLayoutItem.h>
#include <StringFormat.h>
#include <Window.h>

#include <algorithm>
#include <math.h>

#include <R5UI.h>
#include <SegmentedControl.h>

#include "InfoPanel.h"
#include "Panel.h"
#include "PlayTexts.h"
#include "StatsParts.h"
#include "Texts.h"
#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "StatsView"




enum {
	kMsgPage = 'page',
	kMsgLift = 'lift',
	kMsgRoom = 'rmch',
	kMsgShowLift = 'shlf',
	kMsgShowRoom = 'shrm'
};

static const char* const kNone = "\xE2\x80\x93";
// Longer than this for a lift is worth a look: five minutes, in ticks
static const float kLongWait = 12.5f;


static BString
percent_text(float part)
{
	BString text(B_TRANSLATE_COMMENT("%number%%", "for example 78%"));
	text.ReplaceFirst("%number%", number_text((int64)roundf(part * 100)));
	return text;
}


// "48 more than last season"
static BString
change_text(const BString& by, bool more)
{
	BString text(more ? B_TRANSLATE("%number% more than last season")
		: B_TRANSLATE("%number% less than last season"));
	text.ReplaceFirst("%number%", by);
	return text;
}


// With what it was before, when that is known
static void
set_change(Tile* tile, IconName icon, const char* name, const BString& value,
	double now, double before, bool known, BString (*text)(double),
	bool moreIsGood = true)
{
	const BString by(text(fabs(now - before)));
	const bool same = !known || by == text(0);
	BString note;
	if (known)
		note = same ? BString(B_TRANSLATE("As last season"))
			: change_text(by, now > before);
	tile->Set(icon, name, value, note, same ? kPlainTone
		: (now > before) == moreIsGood ? kGoodTone : kBadTone);
}


static BString
count_text(double value)
{
	return number_text((int64)value);
}


static BString
amount_text(double value)
{
	return money_text((int64)value);
}


static BString
part_text(double value)
{
	return percent_text(value);
}


static BString
wait_text(double value)
{
	return minutes_text(value);
}


static IconName
room_icon(RoomKind kind)
{
	return is_home(kind) ? kIconHomes : is_hotel(kind) ? kIconHotel
		: is_food(kind) ? kIconFood : kind == kOffice ? kIconOffices
		: kind == kShop ? kIconShops : is_venue(kind) ? kIconFun
		: kIconServices;
}


StatsView::StatsView(TowerView* tower)
	:
	BGroupView(B_VERTICAL, 12),
	fTower(tower),
	fPage(kOverview)
{
	fTabs = new PanelChoice("pages", new BMessage(kMsgPage));
	fTabs->AddSegment(B_TRANSLATE("Overview"));
	fTabs->AddSegment(B_TRANSLATE("Money"));
	fTabs->AddSegment(B_TRANSLATE("People"));
	fTabs->AddSegment(B_TRANSLATE("Elevators"));
	fTabs->AddSegment(B_TRANSLATE("Rooms"));
	fTabs->SetEqualWidths(true);
	fTabs->SetAccentChosen(true);
	BGroupView* const head = new BGroupView(B_HORIZONTAL, 0);
	head->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	head->GroupLayout()->AddView(fTabs);
	head->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	GroupLayout()->AddView(head, 0);

	fPages = new BView("pages", 0);
	fPages->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fCards = new BCardLayout();
	fPages->SetLayout(fCards);
	GroupLayout()->AddView(fPages, 1);

	BGroupView* page = _AddPage();
	fOverview = _AddTiles(page, 5);
	BGroupView* row = _AddRow(page, 1);
	fPeopleChart = new Chart(B_TRANSLATE("People in each season"), false);
	fProfitChart = new Chart(B_TRANSLATE("Profit in each season"), true);
	fProfitChart->SetUnit(Chart::kThousands);
	row->GroupLayout()->AddView(fPeopleChart);
	row->GroupLayout()->AddView(fProfitChart);
	row = _AddRow(page, 0);
	fMoney = new BarTable();
	fLooks = new LookList();
	row->GroupLayout()->AddView(fMoney);
	row->GroupLayout()->AddView(fLooks);

	page = _AddPage();
	fMoneyTiles = _AddTiles(page, 4);
	row = _AddRow(page, 1);
	fMoneyTable = new BarTable();
	row->GroupLayout()->AddView(fMoneyTable);
	BGroupView* const charts = new BGroupView(B_VERTICAL, 12);
	fMoneyCharts[0] = new Chart(B_TRANSLATE("Profit in each season"), true);
	fMoneyCharts[1] = new Chart(B_TRANSLATE("Energy in each season"), true);
	for (Chart* const chart : fMoneyCharts) {
		chart->SetUnit(Chart::kThousands);
		charts->GroupLayout()->AddView(chart);
	}
	row->GroupLayout()->AddView(charts);

	page = _AddPage();
	fPeopleTiles = _AddTiles(page, 5);
	fPeopleCharts[0] = new Chart(B_TRANSLATE("People in each season"),
		false);
	fPeopleCharts[1] = new Chart(B_TRANSLATE("Satisfaction in each season"),
		false);
	fPeopleCharts[1]->SetUnit(Chart::kPercent);
	fPeopleCharts[2] = new Chart(B_TRANSLATE("Visitors in each season"),
		false);
	fPeopleCharts[3] = new Chart(B_TRANSLATE("By metro in each season"),
		false);
	for (int i = 0; i < 4; i++) {
		if (i % 2 == 0)
			row = _AddRow(page, 1);
		row->GroupLayout()->AddView(fPeopleCharts[i]);
	}

	page = _AddPage();
	fLiftTiles = _AddTiles(page, 4);
	row = _AddRow(page, 1);
	fWaitChart = new Chart(B_TRANSLATE("Elevator wait in each season"),
		false);
	fWaitChart->SetUnit(Chart::kMinutes);
	row->GroupLayout()->AddView(fWaitChart);
	fLifts = new StatsTable({
			{ B_TRANSLATE("Elevator"), 0.27f, B_ALIGN_LEFT },
			{ B_TRANSLATE("Floors"), 0.17f, B_ALIGN_LEFT },
			{ B_TRANSLATE("Cars"), 0.12f, B_ALIGN_RIGHT },
			{ B_TRANSLATE_COMMENT("Carried", "people, by an elevator"),
				0.2f, B_ALIGN_RIGHT },
			{ B_TRANSLATE("Wait yesterday"), 0.24f, B_ALIGN_RIGHT } }, -1,
		new BMessage(kMsgLift));
	page->GroupLayout()->AddView(fLifts, 1.4f);
	fShowLift = new BButton("show", B_TRANSLATE("Show in the tower"),
		new BMessage(kMsgShowLift));
	row = _AddRow(page, 0);
	row->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	row->GroupLayout()->AddView(fShowLift);

	page = _AddPage();
	fRoomTiles = _AddTiles(page, 4);
	fRooms = new StatsTable({
			{ B_TRANSLATE("Room"), 0.2f, B_ALIGN_LEFT },
			{ B_TRANSLATE("Floor"), 0.13f, B_ALIGN_LEFT },
			{ B_TRANSLATE("Rating"), 0.16f, B_ALIGN_LEFT },
			{ B_TRANSLATE("What guests say most"), 0.36f, B_ALIGN_LEFT },
			{ B_TRANSLATE_COMMENT("Earned", "money, by a room"), 0.15f,
				B_ALIGN_RIGHT } }, 2, new BMessage(kMsgRoom));
	page->GroupLayout()->AddView(fRooms, 1);
	fShowRoom = new BButton("show", B_TRANSLATE("Show in the tower"),
		new BMessage(kMsgShowRoom));
	row = _AddRow(page, 0);
	row->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	row->GroupLayout()->AddView(fShowRoom);
	fShowLift->SetEnabled(false);
	fShowRoom->SetEnabled(false);
	fCards->SetVisibleItem((int32)kOverview);
}


BGroupView*
StatsView::_AddPage()
{
	BGroupView* const page = new BGroupView(B_VERTICAL, 12);
	fCards->AddView(page);
	return page;
}


BGroupView*
StatsView::_AddRow(BGroupView* page, float weight)
{
	BGroupView* const row = new BGroupView(B_HORIZONTAL, 12);
	page->GroupLayout()->AddView(row, weight);
	return row;
}


StatsView::Tiles
StatsView::_AddTiles(BGroupView* page, int count)
{
	BGroupView* const row = _AddRow(page, 0);
	Tiles tiles;
	for (int i = 0; i < count; i++) {
		tiles.push_back(new Tile());
		row->GroupLayout()->AddView(tiles.back());
	}
	return tiles;
}


void
StatsView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fTabs->SetTarget(this);
	fLifts->SetTarget(this);
	fRooms->SetTarget(this);
	fShowLift->SetTarget(this);
	fShowRoom->SetTarget(this);
}


void
StatsView::SetRoom(BSize size)
{
	SetExplicitSize(size);
}


void
StatsView::_ShowPage(int page)
{
	fPage = page;
	fCards->SetVisibleItem((int32)page);
	if (fTabs->Value() != page)
		fTabs->SetValue(page);
	Refresh();
}


void
StatsView::Turn(int way)
{
	_ShowPage(std::max(0, std::min(kPages - 1, fPage + way)));
}


void
StatsView::Refresh()
{
	fTower->LockWorld();
	World& world = fTower->TheWorld();
	switch (fPage) {
		case kOverview:
			_FillOverview(world);
			break;
		case kMoneyPage:
			_FillMoney(world);
			break;
		case kPeoplePage:
			_FillPeople(world);
			break;
		case kElevatorsPage:
			_FillElevators(world);
			break;
		default:
			_FillRooms(world);
			break;
	}
	fTower->UnlockWorld();
}


// Every season that is kept, and the one that goes on
void
StatsView::_FillChart(Chart* chart, const World& world,
	double (*value)(const World::Past&))
{
	std::vector<double> values;
	for (const World::Past& past : world.History())
		values.push_back(value(past));
	const int now = world.Day() / kQuarterDays;
	const int first = std::max(0, now - (int)values.size());
	values.push_back(value(world.SoFar()));
	chart->Set(values, first, world);
}


void
StatsView::_FillTable(BarTable* table, const World& world)
{
	const World::Balance& now = world.ThisQuarter();
	const World::Balance& last = world.LastQuarter();
	std::vector<BarTable::Row> rows = {
		{ kIconHomes, B_TRANSLATE("Condos"), now.homes, last.homes },
		{ kIconOffices, B_TRANSLATE("Offices"), now.offices, last.offices },
		{ kIconHotel, B_TRANSLATE("Hotel"), now.hotels, last.hotels },
		{ kIconFood, B_TRANSLATE("Food and drinks"), now.food, last.food },
		{ kIconShops, B_TRANSLATE("Shops"), now.shops, last.shops },
		{ kIconFun, B_TRANSLATE("Going out"), now.fun, last.fun },
		{ kIconBuilding, B_TRANSLATE("Building"), now.building,
			last.building },
		{ kIconUpkeep, B_TRANSLATE("Upkeep"), now.upkeep, last.upkeep },
		{ kIconEnergy, B_TRANSLATE("Energy"), now.energy, last.energy }
	};
	// Rewards and finds, when there were any
	if (now.other != 0 || last.other != 0) {
		rows.push_back({ kIconMoney, B_TRANSLATE_COMMENT("Other", "money"),
			now.other, last.other });
	}
	table->Set(rows);
}


static double
people_of(const World::Past& past)
{
	return past.people;
}


static double
profit_of(const World::Past& past)
{
	return past.money.Total();
}


static double
energy_of(const World::Past& past)
{
	return past.money.energy;
}


static double
mood_of(const World::Past& past)
{
	return past.mood;
}


static double
visitors_of(const World::Past& past)
{
	return past.visitors;
}


static double
metro_of(const World::Past& past)
{
	return past.byMetro;
}


static double
wait_of(const World::Past& past)
{
	return past.wait;
}


static World::Past
last_of(const World& world, bool& known)
{
	known = !world.History().empty();
	return known ? world.History().back() : World::Past();
}


static void
set_cash(Tile* tile, const World& world)
{
	if (world.Game() == kFreeGame) {
		tile->Set(kIconRent, B_TRANSLATE("In hand"),
			B_TRANSLATE_COMMENT("Endless", "how much money there is"),
			game_note(kFreeGame));
		return;
	}
	// The dearest thing that there is money and a star for
	RoomKind dearest = kRoomKinds;
	for (int i = 0; i < kRoomKinds; i++) {
		const RoomType& type = room_type((RoomKind)i);
		if (type.cost > 0 && type.cost <= world.Money()
			&& type.stars <= world.Stars() && !is_ground((RoomKind)i)
			&& (dearest == kRoomKinds
				|| type.cost > room_type(dearest).cost)) {
			dearest = (RoomKind)i;
		}
	}
	BString note;
	if (dearest != kRoomKinds) {
		note = B_TRANSLATE("Enough for: %room%");
		note.ReplaceFirst("%room%", room_name(dearest));
	}
	tile->Set(kIconRent, B_TRANSLATE("In hand"), money_text(world.Money()),
		note, world.Money() < 0 ? kBadTone : kPlainTone);
}


void
StatsView::_FillOverview(World& world)
{
	bool known;
	const World::Past last = last_of(world, known);
	const World::Past now = world.SoFar();
	set_change(fOverview[0], kIconPeople, B_TRANSLATE("People"),
		number_text(world.Population()), world.Population(), last.people,
		known, count_text);
	set_change(fOverview[1], kIconMoney, B_TRANSLATE("Profit this season"),
		money_text(now.money.Total()), now.money.Total(), last.money.Total(),
		known, amount_text);
	set_cash(fOverview[2], world);
	set_change(fOverview[3], kIconWait, B_TRANSLATE("Elevator wait"),
		minutes_text(now.wait), now.wait, last.wait, known && last.wait > 0,
		wait_text, false);
	set_change(fOverview[4], kIconMood, B_TRANSLATE("Satisfied"),
		percent_text(world.MeanMood()), world.MeanMood(), last.mood,
		known && last.mood > 0, part_text);
	_FillChart(fPeopleChart, world, people_of);
	_FillChart(fProfitChart, world, profit_of);
	_FillTable(fMoney, world);
	_FillLooks(world);
}


void
StatsView::_FillMoney(World& world)
{
	bool known;
	const World::Past last = last_of(world, known);
	const World::Balance& now = world.ThisQuarter();
	const auto split = [](const World::Balance& money, int64& in,
			int64& out) {
		in = out = 0;
		for (const int64 value : { (int64)money.homes, (int64)money.offices,
				(int64)money.hotels, (int64)money.food, (int64)money.shops,
				(int64)money.fun, (int64)money.building,
				(int64)money.upkeep, (int64)money.energy,
				(int64)money.other }) {
			(value > 0 ? in : out) += value > 0 ? value : -value;
		}
	};
	int64 in;
	int64 out;
	int64 lastIn;
	int64 lastOut;
	split(now, in, out);
	split(last.money, lastIn, lastOut);
	set_change(fMoneyTiles[0], kIconMoney, B_TRANSLATE("Profit this season"),
		money_text(now.Total()), now.Total(), last.money.Total(), known,
		amount_text);
	set_change(fMoneyTiles[1], kIconRent, B_TRANSLATE("Income"),
		money_text(in), in, lastIn, known, amount_text);
	set_change(fMoneyTiles[2], kIconBuilding, B_TRANSLATE("Spent"),
		money_text(out), out, lastOut, known, amount_text, false);
	set_cash(fMoneyTiles[3], world);
	_FillTable(fMoneyTable, world);
	_FillChart(fMoneyCharts[0], world, profit_of);
	_FillChart(fMoneyCharts[1], world, energy_of);
}


void
StatsView::_FillPeople(World& world)
{
	bool known;
	const World::Past last = last_of(world, known);
	const World::Past now = world.SoFar();
	set_change(fPeopleTiles[0], kIconPeople, B_TRANSLATE("People"),
		number_text(world.Population()), world.Population(), last.people,
		known, count_text);
	set_change(fPeopleTiles[1], kIconMood, B_TRANSLATE("Satisfied"),
		percent_text(world.MeanMood()), world.MeanMood(), last.mood,
		known && last.mood > 0, part_text);
	set_change(fPeopleTiles[2], kIconFun,
		B_TRANSLATE("Visitors this season"), number_text(now.visitors),
		now.visitors, last.visitors, known, count_text);
	set_change(fPeopleTiles[3], kIconMetro, B_TRANSLATE("By metro"),
		number_text(now.byMetro), now.byMetro, last.byMetro, known,
		count_text);
	set_change(fPeopleTiles[4], kIconExtras, B_TRANSLATE("By car"),
		number_text(now.byCar), now.byCar, last.byCar, known, count_text);
	_FillChart(fPeopleCharts[0], world, people_of);
	_FillChart(fPeopleCharts[1], world, mood_of);
	_FillChart(fPeopleCharts[2], world, visitors_of);
	_FillChart(fPeopleCharts[3], world, metro_of);
}


static BString
floors_text(int bottom, int top)
{
	BString text;
	const auto add = [&text](int floor) {
		if (floor == 0)
			text << B_TRANSLATE_COMMENT("G", "ground floor, short");
		else
			text << number_text(floor);
	};
	add(bottom);
	text << " \xE2\x80\x93 ";
	add(top);
	return text;
}


void
StatsView::_FillElevators(World& world)
{
	bool known;
	const World::Past last = last_of(world, known);
	const World::Past now = world.SoFar();
	int carried = 0;
	int cars = 0;
	const Lift* longest = NULL;
	float most = 0;
	std::vector<StatsTable::Row> rows;
	std::vector<std::pair<float, StatsTable::Row>> sorted;
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		const float wait = lift.lastCarried > 0
			? lift.lastWaited / lift.lastCarried : 0;
		if (wait > most) {
			most = wait;
			longest = &lift;
		}
		carried += lift.lastCarried;
		cars += lift.cars.size();
		sorted.push_back({ wait, { lift.broken > 0 ? kIconUnreachable
				: kIconLobby, lift.id, 0, { lift_name(lift.kind),
				floors_text(lift.bottom, lift.top),
				number_text(lift.cars.size()), number_text(lift.lastCarried),
				lift.lastCarried > 0 ? minutes_text(wait)
					: BString(kNone) } } });
	}
	std::stable_sort(sorted.begin(), sorted.end(),
		[](const auto& a, const auto& b) { return a.first > b.first; });
	for (const auto& pair : sorted)
		rows.push_back(pair.second);
	set_change(fLiftTiles[0], kIconWait, B_TRANSLATE("Elevator wait"),
		minutes_text(now.wait), now.wait, last.wait, known && last.wait > 0,
		wait_text, false);
	fLiftTiles[1]->Set(kIconPeople, B_TRANSLATE("Carried yesterday"),
		number_text(carried));
	static CountFormat format(B_TRANSLATE("{0, plural, one{With # car} "
		"other{With # cars}}"));
	BString note;
	format.Format(note, cars);
	fLiftTiles[2]->Set(kIconLobby, B_TRANSLATE("Elevators"),
		number_text(world.Lifts().size()), note);
	const Lift* const broken = world.FindLift(world.BrokenLift());
	if (broken != NULL) {
		fLiftTiles[3]->Set(kIconUnreachable, B_TRANSLATE("Out of order"),
			lift_name(broken->kind), floors_text(broken->bottom,
				broken->top), kBadTone);
	} else {
		fLiftTiles[3]->Set(kIconUpkeep, B_TRANSLATE("Longest wait"),
			longest != NULL ? minutes_text(most) : BString(kNone),
			longest != NULL ? BString(lift_name(longest->kind)) << " "
				<< floors_text(longest->bottom, longest->top) : BString(),
			most > kLongWait ? kBadTone : kPlainTone);
	}
	_FillChart(fWaitChart, world, wait_of);
	fLifts->Set(rows);
}


void
StatsView::_FillRooms(World& world)
{
	double stars = 0;
	int rated = 0;
	int reviews = 0;
	int let = 0;
	int all = 0;
	std::vector<const Room*> rooms;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (room.rated > 0) {
			stars += room.rating;
			rated++;
			reviews += room.rated;
		}
		if (room.IsReady() && (is_home(room.kind) || is_hotel(room.kind)
				|| room.kind == kOffice)) {
			all++;
			let += room.state == kUsed;
		}
		if (has_reviews(room.kind))
			rooms.push_back(&room);
	}
	std::stable_sort(rooms.begin(), rooms.end(),
		[](const Room* a, const Room* b) { return a->earned > b->earned; });
	std::vector<StatsTable::Row> rows;
	for (const Room* const room : rooms) {
		const int reason = World::MostSaid(*room);
		rows.push_back({ room_icon(room->kind), room->id,
			room->rated > 0 ? (int)roundf(room->rating) : 0,
			{ full_name(*room), floor_text(room->floor), room->rated > 0
				? rating_text(room->rating) : BString(kNone),
				reason >= 0 ? review_text(room->kind, reason) : kNone,
				money_text(room->earned) } });
	}
	static CountFormat said(B_TRANSLATE("{0, plural, one{From # review} "
		"other{From # reviews}}"));
	BString note;
	if (reviews > 0)
		said.Format(note, reviews);
	fRoomTiles[0]->Set(kIconMood, B_TRANSLATE("Rating"), rated > 0
		? rating_text(stars / rated) : BString(kNone), note);
	static CountFormat empty(B_TRANSLATE("{0, plural, one{# is empty} "
		"other{# are empty}}"));
	note = "";
	if (all > let)
		empty.Format(note, all - let);
	fRoomTiles[1]->Set(kIconHomes, B_TRANSLATE("In use"), all > 0
		? percent_text(let / (float)all) : BString(kNone), note);
	const auto show = [&](Tile* tile, const char* name, const Room* room,
			Tone tone) {
		BString earned;
		if (room != NULL) {
			earned = B_TRANSLATE("%money% this season");
			earned.ReplaceFirst("%money%", money_text(room->earned));
		}
		tile->Set(room != NULL ? room_icon(room->kind) : kIconShops, name,
			room != NULL ? full_name(*room) : BString(kNone), earned, tone);
	};
	// Only those that visitors pay in
	const Room* best = NULL;
	const Room* worst = NULL;
	for (const Room* const room : rooms) {
		if (!has_price(room->kind) || !room->IsReady())
			continue;
		if (best == NULL)
			best = room;
		worst = room;
	}
	show(fRoomTiles[2], B_TRANSLATE("Best room"), best, kPlainTone);
	show(fRoomTiles[3], B_TRANSLATE("Weakest room"), worst != best ? worst
		: NULL, worst != NULL && worst->earned < 0 ? kBadTone : kPlainTone);
	fRooms->Set(rows);
}


// The four things that need a look most
void
StatsView::_FillLooks(World& world)
{
	std::vector<LookList::Row> rows;
	const auto add = [&rows](IconName icon, const BString& name,
			const BString& note, const char* what, int id) {
		BMessage message(kMsgShow);
		message.AddInt32(what, id);
		rows.push_back({ icon, name, note, message });
	};
	const Lift* longest = NULL;
	float most = kLongWait;
	for (const auto& pair : world.Lifts()) {
		const Lift& lift = pair.second;
		const float wait = lift.lastCarried > 0
			? lift.lastWaited / lift.lastCarried : 0;
		if (wait > most) {
			most = wait;
			longest = &lift;
		}
	}
	const Lift* const broken = world.FindLift(world.BrokenLift());
	if (broken != NULL) {
		add(kIconUnreachable, lift_name(broken->kind),
			B_TRANSLATE("Is out of order"), "lift", broken->id);
	}
	if (longest != NULL) {
		BString note(B_TRANSLATE("People waited %time% yesterday"));
		note.ReplaceFirst("%time%", minutes_text(most));
		add(kIconLobby, BString(lift_name(longest->kind)) << " "
			<< floors_text(longest->bottom, longest->top), note, "lift",
			longest->id);
	}
	const Room* slow = NULL;
	const Room* dirty = NULL;
	const Room* apart = NULL;
	int apartCount = 0;
	int emptyCount = 0;
	const Room* empty = NULL;
	for (const auto& pair : world.Rooms()) {
		const Room& room = pair.second;
		if (World::NeedsCustomers(room.kind) && world.IsSlow(room)
			&& (slow == NULL || room.slow > slow->slow)) {
			slow = &room;
		}
		if (dirty == NULL && is_hotel(room.kind) && room.state == kDirty)
			dirty = &room;
		if (!room.IsReady())
			continue;
		if (!world.IsReached(room)) {
			if (apart == NULL)
				apart = &room;
			apartCount++;
		} else if (room.state == kEmpty && (is_home(room.kind)
				|| room.kind == kOffice) && world.Day() > room.since + 2) {
			if (empty == NULL)
				empty = &room;
			emptyCount++;
		}
	}
	static CountFormat roomCount(B_TRANSLATE("{0, plural, one{# room} "
		"other{# rooms}}"));
	BString name;
	if (apart != NULL) {
		roomCount.Format(name, apartCount);
		add(kIconUnreachable, name, B_TRANSLATE("Nobody can get there"),
			"room", apart->id);
	}
	if (slow != NULL) {
		static CountFormat days(B_TRANSLATE("{0, plural, "
			"one{# day with too few customers} "
			"other{# days with too few customers}}"));
		BString note;
		days.Format(note, slow->slow);
		add(room_icon(slow->kind), full_name(*slow), note, "room", slow->id);
	}
	if (dirty != NULL) {
		static CountFormat hotel(B_TRANSLATE("{0, plural, "
			"one{# hotel room} other{# hotel rooms}}"));
		name = "";
		hotel.Format(name, world.DirtyRooms());
		add(kIconHotel, name, B_TRANSLATE("Waiting for housekeeping"),
			"room", dirty->id);
	}
	if (empty != NULL) {
		name = "";
		roomCount.Format(name, emptyCount);
		add(room_icon(empty->kind), name,
			B_TRANSLATE("Empty for more than two days"), "room", empty->id);
	}
	const int stars = world.Stars();
	const int needed = stars < 6
		? world.PeopleFor(stars + 1) - world.Population() : 0;
	if (needed > 0) {
		BString note(stars < 5 ? B_TRANSLATE("Still needed for star %number%")
			: B_TRANSLATE("Still needed to become a true Tower"));
		note.ReplaceFirst("%number%", number_text(stars + 1));
		rows.push_back({ kIconPeople, people_text(needed), note,
			BMessage(kMsgShowTowerPage) });
	}
	if (rows.size() > (size_t)LookList::kRows)
		rows.resize(LookList::kRows);
	fLooks->Set(rows);
}


void
StatsView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPage:
			_ShowPage(fTabs->Value());
			break;

		case kMsgLift:
		case kMsgRoom:
		case kMsgShowLift:
		case kMsgShowRoom:
		{
			const bool lift = message->what == kMsgLift
				|| message->what == kMsgShowLift;
			const int id = (lift ? fLifts : fRooms)->Chosen();
			(lift ? fShowLift : fShowRoom)->SetEnabled(id >= 0);
			const bool goes = message->what == kMsgShowLift
				|| message->what == kMsgShowRoom
				|| message->GetBool("open", false);
			if (goes && id >= 0) {
				BMessage show(kMsgShow);
				show.AddInt32(lift ? "lift" : "room", id);
				Window()->PostMessage(&show);
			}
			break;
		}

		default:
			BGroupView::MessageReceived(message);
			break;
	}
}
