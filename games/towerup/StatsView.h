/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The statistics: how the tower does now and how it did in every season, on
 * five pages.
 */
#ifndef STATS_VIEW_H
#define STATS_VIEW_H


#include <GroupView.h>
#include <String.h>

#include <vector>

#include "IconButton.h"
#include "World.h"


class BButton;
class BCardLayout;
class BarTable;
class Chart;
class LookList;
class StatsTable;
class Tile;
class TowerView;

namespace BAppearanceKit {
	class BSegmentedControl;
}


static const uint32 kMsgStatsClose = 'stcl';


class StatsView : public BGroupView {
public:
								StatsView(TowerView* tower);

			// How much room there is
			void				SetRoom(BSize size);
			// With new figures, when they are others
			void				Refresh();
			// The page before or after this one
			void				Turn(int way);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

private:
	enum Page {
		kOverview = 0,
		kMoneyPage,
		kPeoplePage,
		kElevatorsPage,
		kRoomsPage,
		kPages
	};
			typedef std::vector<Tile*> Tiles;

			BGroupView*			_AddPage();
			Tiles				_AddTiles(BGroupView* page, int count);
	static	BGroupView*			_AddRow(BGroupView* page, float weight);
			void				_ShowPage(int page);
			void				_FillOverview(World& world);
			void				_FillMoney(World& world);
			void				_FillPeople(World& world);
			void				_FillElevators(World& world);
			void				_FillRooms(World& world);
			void				_FillLooks(World& world);
	static	void				_FillTable(BarTable* table,
									const World& world);
	static	void				_FillChart(Chart* chart, const World& world,
									double (*value)(const World::Past&));

			TowerView*			fTower;
			BAppearanceKit::BSegmentedControl* fTabs;
			BView*				fPages;
			BCardLayout*		fCards;
			int					fPage;

			Tiles				fOverview;
			Chart*				fPeopleChart;
			Chart*				fProfitChart;
			BarTable*			fMoney;
			LookList*			fLooks;

			Tiles				fMoneyTiles;
			BarTable*			fMoneyTable;
			Chart*				fMoneyCharts[2];

			Tiles				fPeopleTiles;
			Chart*				fPeopleCharts[4];

			Tiles				fLiftTiles;
			Chart*				fWaitChart;
			StatsTable*			fLifts;
			BButton*			fShowLift;

			Tiles				fRoomTiles;
			StatsTable*			fRooms;
			BButton*			fShowRoom;
};


#endif	// STATS_VIEW_H
