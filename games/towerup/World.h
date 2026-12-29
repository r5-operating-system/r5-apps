/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower and everyone in it: what stands where, how people get around,
 * what they pay and what they think of it. No Haiku headers, so that
 * tests/towerup_test.cpp can play it on any computer.
 *
 * Sizes: a cell is one meter wide. Floor 0 is at the street. Time goes in
 * ticks, ten in a second at normal speed; a day has kDayTicks of them.
 */
#ifndef WORLD_H
#define WORLD_H


#include <stdint.h>

#include <map>
#include <set>
#include <string>
#include <vector>


static const int kCells = 220;
static const int kLowestFloor = -10;
static const int kHighestFloor = 163;
static const int kFloors = kHighestFloor - kLowestFloor + 1;
static const int kDayTicks = 3600;
static const int kQuarterDays = 3;
	// two working days and a weekend


enum RoomKind {
	kFloor = 0,
	kLobby,
	kBridge,
	kStairs,
	kEscalator,
	kHomeSmall,
	kHomeMedium,
	kHomeLarge,
	kOffice,
	kHotelSingle,
	kHotelDouble,
	kHotelSuite,
	kFastFood,
	kCoffeeBar,
	kRestaurant,
	kShop,
	kCinema,
	kPartyHall,
	kHousekeeping,
	kSecurity,
	kMedical,
	kRecycling,
	kParking,
	kRamp,
	kMetro,
	kRoofGarden,
	kTramStop,
	kCrown,
	kGallery,		// makes the lobby two or three floors high
	kPub,
	kSolar,			// on a roof
	kHelipad,
	kPassage,		// from the metro to shops under the street
	kMuseum,
	kAquarium,
	kSpa,
	kArchive,
	kWineCellar,
	kStorage,
	kMachines,
	kStationHall,	// above the metro station
	kPlatform,		// makes the metro station longer
	kTrack,			// a second one, below the station or above it
	kGarage,		// a parking space above the street
	kTheater,		// look 0: a play, 1: a concert
	kDisco,
	kLibrary,
	kArtGallery,
	kConference,
	kSharedOffice,	// other people every day
	kPanoramaBar,	// on a roof
	kObservatory,
	kTurbine,
	kLobbyArt,		// stands in a lobby; its look says what it is
	// What is found while digging: look 0 as it was found, 1 for visitors
	kOldStation,
	kVault,
	kBath,
	kCave,
		// New kinds go here, at the end: saved towers hold these numbers.
	kRoomKinds
};

enum LiftKind {
	kNormalLift = 0,
	kExpressLift,
	kServiceLift,
	kLiftKinds
};


struct RoomType {
	const char*	picture;	// the name of its pictures
	int			cells;
	int			floors;
	int			stars;		// that it needs
	int			cost;
	int			looks;		// how many pictures there are
	int			people;		// who live, work or sleep there
	int			income;		// a quarter, a night, or for each visitor
	int			visitors;	// that it can draw in a day
	int			upkeep;		// a quarter
	int			lowest;		// where it may stand
	int			highest;
	int			noise;		// how far neighbors hear it, in cells
};

struct LiftType {
	int			cells;
	int			stars;
	int			cost;
	int			carCost;
	int			upkeep;		// a quarter, for each car
	int			most;		// floors
	int			room;		// people in a car
	float		speed;		// floors in a tick
};

const RoomType&	room_type(RoomKind kind);
const LiftType&	lift_type(LiftKind kind);
bool			is_home(RoomKind kind);
bool			is_hotel(RoomKind kind);
bool			is_food(RoomKind kind);
// How many interiors there are of a room, of the usual or the finer class
int				looks_of(RoomKind kind, bool fine);
// Can be of the finer class
bool			can_be_fine(RoomKind kind);
// Visitors and hotel guests say how they liked it.
bool			has_reviews(RoomKind kind);
// Visitors pay there, so it has a price.
bool			has_price(RoomKind kind);
// Has nothing on top
bool			is_roof(RoomKind kind);
// Not a room, but what rooms stand on.
bool			is_ground(RoomKind kind);
// Changes with the hour whether anyone is there.
bool			is_venue(RoomKind kind);
// Where trains stop
bool			is_station(RoomKind kind);
// Was there before the tower
bool			is_find(RoomKind kind);


enum RoomState {
	kEmpty = 0,		// nobody has it
	kUsed,
	kDirty,			// a hotel room that must be cleaned
	kVermin
};


// Who live in a home together
enum Household {
	kSingle = 0,
	kPair,
	kOneParent,
	kFamily,
	kFriends,
	kSeniors,
	kThreeAges,		// with a grandmother or grandfather
	kHouseholds
};


// Why a visitor gives that many stars
enum ReviewReason {
	kLikedIt = 0,
	kGoodPrice,
	kGoodView,
	kVeryFine,
	kWaitedLong,
	kTooExpensive,
	kTooBusy,
	kTooLoud,
	kReviewReasons
};

// What the builders do in a room
enum WorkKind {
	kNewWork = 0,		// the room itself
	kPaintWork,
	kStyleWork,
	kLuxuryWork,
	kOpeningWork,		// what was found gets ready for visitors
	kStandardWork,		// a luxury room gets the usual class again
	kWorkKinds
};


struct Review {
	int			name;	// of the person
	int			look;
	int			stars;	// 1 to 5
	int			reason;
	int			day;
};


struct Room {
	int			id;
	RoomKind	kind;
	int			floor;		// the lowest one
	int			x;
	int			look;
	RoomState	state;
	int			since;		// the day of this state
	int			rent;		// or price: 0 low to 3 high
	int64_t		paid;		// what was paid for a home
	float		mood;		// 0 to 1
	int			today;		// visitors
	int			yesterday;
	int64_t		earned;		// this quarter
	int			fire;		// how strong
	Household	household;
	bool		grandFilm;	// of a cinema, on since "since"
	bool		fine;		// the finer class
	bool		rented;		// a home that is let and not sold
	float		rating;		// 1 to 5 stars, or 0: nobody told
	int			rated;		// how many did
	std::vector<Review> reviews;	// the last ones, newest first
	int			said[kReviewReasons];	// how often lately
	int			slow;		// days in a row with too few customers
	int			past[5];	// visitors on the days before yesterday
	std::string	ownName;	// given by the player
	int			ready;		// the tick at which the builders are done, or 0
	bool		rises;		// its floors are built with it
	WorkKind	work;		// that is done until then
	int			toLook;		// how it will look
	bool		toFine;
	int			fresh;		// the paint is, until this day
	std::vector<int> people;	// who belong here
	std::vector<int> inside;	// who is there

	int			Cells() const { return room_type(kind).cells; }
	int			Floors() const { return room_type(kind).floors; }
	bool		IsReady() const { return ready == 0; }
	// Being built, and not remodeled
	bool		IsNew() const { return ready != 0 && work == kNewWork; }
	// Found, and not yet for visitors
	bool		IsClosedFind() const { return is_find(kind) && look == 0; }
};


enum PersonKind {
	kResident = 0,
	kChild,
	kWorker,
	kGuest,			// of a hotel
	kVisitor,
	kCleaner,
	kGuard,
	kJudge			// the important guest
};

enum PersonState {
	kOutside = 0,
	kInside,		// in a room
	kWalking,
	kClimbing,		// stairs or an escalator
	kWaiting,		// for a lift
	kRiding
};


struct Person {
	int			id;
	PersonKind	kind;
	int			look;
	int			name;
	std::string	ownName;	// given by the player
	int			room;		// of which he or she is, or -1
	PersonState	state;
	int			until;		// the tick at which something else begins

	float		floor;		// between two while going up or down
	float		x;
	int			toFloor;	// where the trip ends
	int			toRoom;		// or -1: outside
	int			place;		// in the room
	float		goalX;
	float		stopX;		// the end of this leg
	int			link;		// that is taken there: see World::Link, or -1
	int			exitFloor;
	int			waitedSince;
	float		stress;		// 0 calm to 1 angry, of today
	float		mood;
	int			errand;		// what a resident did today, in bits
	bool		staff;		// may use the service lift
	int			car;		// the parking space where it stands, or 0
	int			known;		// a KnownGuest + 1, or 0
	int			legs;		// that are left before giving up; not kept
};


// Lives in a home, and is of one of the people there
struct Pet {
	int			id;
	int			look;
	int			name;
	std::string	ownName;	// given by the player
	int			person;
	int			room;
	bool		out;		// for a walk, with that person
};

// The pictures of art/animals.py: dogs, and then cats
enum {
	kDogLooks = 4,
	kPetLooks = 7
};


// Something under the ground that nobody has seen yet
struct Find {
	RoomKind	kind;
	int			depth;		// the floor below which it can be
	int			left;		// cells that are dug before it is found
};


// The same work in all rooms of a kind, one floor at a time
struct Plan {
	RoomKind	kind;
	WorkKind	work;
	int			look;
	int64_t		price;		// for each, paid when it began
	std::vector<int> busy;	// rooms
	std::vector<int> rest;	// that come later, from the lowest floor up
	int			done;
};


// In Person::errand: this one was at home or in the office when the builders
// came, or a fire. The other bits are in World.cpp and WorldPets.cpp.
static const int kSentOut = 2048;


// How long the doors of a lift stay open
static const int kDoorTicks = 8;

struct Car {
	float		at;			// floor
	int			way;		// -1, 0 or 1
	int			doors;		// ticks that they stay open
	int			goal;		// the call it goes to
	int			home;		// where it waits without a call
	std::vector<int> riders;
};

// A day has six parts: night, morning, forenoon, lunch, afternoon, evening
static const int kDayParts = 6;

struct Lift {
	int			id;
	LiftKind	kind;
	int			x;
	int			bottom;
	int			top;
	std::vector<bool> stops;		// for each floor of the shaft
	std::vector<Car> cars;
	uint8_t		plan[2][kDayParts];	// cars at work; [1] at the weekend
	// Who waits, for each floor: up and down
	std::vector<std::vector<int>> up;
	std::vector<std::vector<int>> down;
	int			carried;			// people, today
	float		waited;				// ticks, of all of them
	int			lastCarried;		// the same, of yesterday
	float		lastWaited;
	int			served;				// the day of the last maintenance
	int			broken;				// until this tick, or 0
	// Which way empty cars look first, as "plan": 1 up, -1 down, or 0
	int8_t		first[2][kDayParts];

	bool		StopsAt(int floor) const
					{ return floor >= bottom && floor <= top
						&& stops[floor - bottom]; }
};


// Where the tower stands
enum Site {
	kCitySite = 0,
	kCoastSite,			// busy summers, and wet ground
	kMountainSite,		// long winters, and no metro
	kIslandSite,		// warm all year, wet ground, and no metro
	kDesertSite,		// hot summers, and much sun
	kSites
};

bool						is_wet(Site site);
bool						has_metro(Site site);

enum GameKind {
	kNormalGame = 0,
	kRelaxedGame,		// more money, no fire and no threat
	kFreeGame,			// the money never runs out
	kGameKinds
};

// What the tower is known for: chosen once, from three stars
enum Character {
	kNoCharacter = 0,
	kLivingTower,
	kBusinessTower,
	kHotelTower,
	kNightTower,
	kCharacters
};

// One day in each season
enum Feast {
	kNoFeast = 0,
	kSpringMarket,		// on the street
	kSummerParty,		// in the roof garden
	kHarvestDinner,		// in the lobby
	kEveningOfLights,	// on the street
	kFeasts
};

enum TaskKind {
	kTaskGuests = 0,	// hotel guests in a night
	kTaskQuick,			// a day of short waits for the elevators
	kTaskGreen,			// days that make more power than they cost
	kTaskShops,
	kTaskVisitors,		// in a day
	kTaskRating,		// a place to eat that people like
	kTaskHappy,			// percent
	kTaskClean,			// days without a dirty hotel room at the end
	kTaskHomes,			// with people in them
	kTaskOffices,		// that are let
	kTaskArt,			// different pieces
	kTaskBeach,			// hotel rooms, on the island
	kTaskTerrace,		// guests of the roof gardens in a day, on the island
	kTaskCool,			// summer days with enough power, in the desert
	kTaskOasis,			// places with water or plants, in the desert
	kTaskKinds
};

struct Task {
	TaskKind	kind;
	int			goal;
	int			now;
	bool		done;
};

// Someone who comes back, with a story of three steps
enum KnownGuest {
	kWriter = 0,		// a library, a quiet home, her book
	kMusician,			// a pub, a theater with a concert, his concert
	kAstronomer,		// a roof garden, an observatory, her star
	kKnownGuests
};

// The steps of the explanation for a first tower
static const int kGuideSteps = 6;

// A place in the tower that the explanation shows
struct GuideSpot {
	int			floor;
	int			top;
	int			x;
	int			cells;		// 0: there is none
};
// How many tasks there are at a time
static const int kTasks = 3;

struct Story {
	int			step;	// steps that are done, or -1: not here yet
	int			since;	// the day of the last one
	int			came;	// the day of the last visit
};

enum Season {
	kSpring = 0,
	kSummer,
	kAutumn,
	kWinter
};


enum NewsKind {
	kNewsStar = 0,		// value: how many
	kNewsMovedIn,		// room
	kNewsMovedOut,		// room
	kNewsGrew,			// room, person: a partner, or a child
	kNewsQuarter,		// money: what it brought
	kNewsFire,			// room; choose
	kNewsFireOut,
	kNewsBurned,		// what, floor
	kNewsThreat,		// money: what is asked; choose
	kNewsThreatFound,
	kNewsThreatDone,	// what, floor: destroyed
	kNewsTreasure,		// money
	kNewsVermin,		// room
	kNewsJudgeComes,
	kNewsJudgeHappy,
	kNewsJudgeUnhappy,	// value: a JudgeReason
	kNewsWish,			// person, value: the RoomKind
	kNewsWishDone,		// person, money
	kNewsNoMoney,
	kNewsTower,
	kNewsSanta,
	kNewsSeason,		// value: which
	kNewsTrash,			// value: 1 nearly as much as is recycled, 2 more
	kNewsLiftStopped,	// value: the lift
	kNewsLiftRuns,		// value: the lift
	kNewsFewCustomers,	// room
	kNewsTaskDone,		// value: a TaskKind, money: 0 for a free car
	kNewsStory,			// value: KnownGuest * 4 + step, money
	kNewsCharacter,		// choose
	kNewsFeast,			// value: a Feast
	kNewsFind,			// room
	kNewsPet,			// room, person, value: the pet
	kNewsPlanDone		// what, value: how many rooms
};

enum JudgeReason {
	kJudgeWaited = 0,
	kJudgeNoRestaurant,
	kJudgeBadSuite,
	kJudgeNoSuite		// it was demolished, or burned down
};

struct News {
	NewsKind	kind;
	int			tick;
	int			room;
	int			person;
	int			value;
	int64_t		money;
	// Of the room: it may be gone when someone reads this
	RoomKind	what;		// or kRoomKinds
	int			floor;
	std::string	name;		// its own name, if it has one
};

struct Wish {
	int			person;
	RoomKind	kind;
	int			count;		// how many there were
	int			day;
};

enum Weather {
	kClear = 0,
	kCloudy,
	kRain,
	kSnow
};

enum BuildResult {
	kBuilt = 0,
	kNoMoney,
	kNoStar,
	kInTheWay,
	kNoSupport,		// nothing below (or above, under the street)
	kWrongFloor,
	kTooFar,		// out of the ground, or a shaft that is too long
	kOnlyOne,
	kNeedsRamp,
	kTooWide,		// above floor 40 a tower gets narrower
	kNeedsAbove,	// under the street: the floor above it is missing
	kNeedsTowers,	// a bridge, at both of its ends
	kNeedsRampAbove,
	kNeedsRampBelow,
	kNeedsStation,	// below it
	kNeedsLobby,
	kTooWet,		// near the sea
	kNotHere		// no metro in the mountains
};


// Who came by metro, or by car
struct Flow {
	int			today;
	int			yesterday;
	int			busiest;	// the hour, of yesterday
	int			hours[24];	// of today
};


class World {
public:
								World(uint32_t seed = 1,
									Site site = kCitySite,
									GameKind game = kNormalGame,
									bool tasks = false);

			void				Tick();

			// #pragma mark - building
			// With "try" nothing changes. "_cost" is all of it, also the
			// floors that are built with it, once it is known.
			BuildResult			Build(RoomKind kind, int floor, int x,
									bool tryOnly = false,
									int64_t* _cost = NULL, int look = -1,
									bool rented = false);
				// without a look: one that the tower has the least of
			// Floors, a lobby or a bridge from x to x + cells
			BuildResult			BuildGround(RoomKind kind, int floor, int x,
									int cells, bool tryOnly = false,
									bool tunnel = false);
			int64_t				GroundCost(RoomKind kind, int floor, int x,
									int cells) const;
			BuildResult			BuildLift(LiftKind kind, int bottom, int top,
									int x, bool tryOnly = false,
									int64_t* _cost = NULL);
			// Longer or shorter: the ends as they will be
			BuildResult			StretchLift(int lift, int bottom, int top,
									bool tryOnly = false,
									int64_t* _cost = NULL);
			BuildResult			AddCar(int lift);
			void				RemoveCar(int lift);
			void				SetStop(int lift, int floor, bool stop);
			// A longer platform or a second track for the metro station,
			// where there is room for it
			BuildResult			ExtendStation(bool track, bool tryOnly = false,
									int64_t* _cost = NULL);
			// Where the hall of the station goes; false without a station
			bool				HallPlace(int& floor, int& x) const;
			// How many rooms would no longer be reached if this lift went
			// from bottom to top only, or without the stop at "closed"
			int					CutOff(int lift, int bottom, int top,
									int closed = kLowestFloor - 1);
			// A room goes with everyone and everything in it, for a tenth of
			// what it costs at the new place. Not when it burns, and not what
			// others hold on to, such as a station.
	static	bool				CanMove(RoomKind kind);
			bool				CanMove(const Room& room) const;
			BuildResult			Move(int room, int floor, int x,
									bool tryOnly = false,
									int64_t* _cost = NULL);
			// Takes away what is there. False when something needs it.
			bool				Remove(int floor, int x);
			// Takes back what was built, moved or demolished, step by step
			// and each for a day, and does it again. Who lived or worked in
			// a room comes back with it. While changes are joined, as in one
			// movement of the mouse, they are one.
	static	const int			kMostSteps = 50;
			void				JoinChanges(bool join);
			bool				CanUndo() const
									{ return !fUndo.empty()
										&& fTick <= fUndo.back().until; }
			bool				CanRedo() const
									{ return !fRedo.empty()
										&& fTick <= fRedo.back().until; }
			bool				Undo(BuildResult* why = NULL)
									{ return _TakeStep(fUndo, fRedo, why); }
			bool				Redo(BuildResult* why = NULL)
									{ return _TakeStep(fRedo, fUndo, why); }
			// The rent, or what visitors pay. Not for a home that is sold:
			// its price was paid.
			bool				SetRent(int room, int rent);
			// A new film for a cinema; a grand one draws more people.
	static	int64_t				FilmCost(bool grand)
									{ return grand ? 90000 : 30000; }
			bool				ShowFilm(int room, bool grand);
			// A new play or concert for a theater
	static	int64_t				PlayCost() { return 40000; }
			bool				ShowPlay(int room, bool concert);
			// How many people it draws: 1 for a usual new one
			float				FilmPull(const Room& room) const;
			// Another interior; for a shop also another trade
	static	int64_t				LookCost(RoomKind kind)
									{ return room_type(kind).cost / 10; }
			// The finer class costs more once, and brings half as much again.
	static	int64_t				FineCost(RoomKind kind)
									{ return room_type(kind).cost * 3 / 5; }
			bool				CanSetFine(const Room& room) const;
			// Builders paint a room, give it another style or another
			// class. It is closed meanwhile. Only kLuxuryWork and
			// kStandardWork change the class.
	static	bool				CanRemodel(RoomKind kind);
			bool				CanRemodel(const Room& room, WorkKind work)
									const;
			// The class of the room after the work
	static	bool				IsFineAfter(const Room& room, WorkKind work);
	static	int64_t				WorkCost(const Room& room, WorkKind work);
	static	int					WorkTicks(RoomKind kind, WorkKind work);
			// Those that would get it: this one, or all of its kind that do
			// not look like that yet. A style is for rooms of its own class.
			std::vector<int>	RoomsFor(int room, WorkKind work, int look,
									bool all) const;
			bool				Remodel(int room, WorkKind work, int look,
									bool all);
			const std::vector<Plan>& Plans() const { return fPlans; }
			const Plan*			PlanFor(int room) const;
			// The rooms that wait stay as they are, and are paid back.
			void				StopPlan(RoomKind kind);
			// Fresh paint is liked for a season.
			bool				IsFresh(const Room& room) const
									{ return Day() < room.fresh; }

			// What was found under the ground
	static	int64_t				OpenCost(RoomKind kind)
									{ return room_type(kind).cost; }
			bool				OpenFind(int room);
	static	int64_t				GoldValue() { return 300000; }
			bool				SellGold(int room);
				// The vault is empty floor after that.
			int					HiddenFinds() const { return fFinds.size(); }
	static	int64_t				ArtCost(int look);
			// How many different pieces of art the lobbies have
			int					ArtPieces() const;
			void				Renew(int room);
				// against vermin, for money

			// #pragma mark - what there is
			bool				HasGround(int floor, int x) const;
			RoomKind			GroundAt(int floor, int x) const;
				// kFloor, kLobby or kBridge; kRoomKinds without any
			Room*				RoomAt(int floor, int x);
			const Room*			RoomAt(int floor, int x) const;
			Lift*				LiftAt(int floor, int x);
			Room*				FindRoom(int id);
			const Room*			FindRoom(int id) const;
			Lift*				FindLift(int id);
			const Lift*			FindLift(int id) const;
			const std::map<int, Pet>& Pets() const { return fPets; }
			Pet*				FindPet(int id);
			const Pet*			FindPet(int id) const;
			// Of a home, or NULL
			const Pet*			PetIn(int room) const;
			// Goes to work or to school on working days
	static	bool				HasJob(const Person& person);
			Person*				FindPerson(int id);
			const Person*		FindPerson(int id) const;
			const std::map<int, Room>& Rooms() const { return fRooms; }
			const std::map<int, Lift>& Lifts() const { return fLifts; }
			const std::map<int, Person>& People() const
									{ return fPeople; }
			int					Count(RoomKind kind) const
									{ return fCounts[kind]; }
			// Without those where the builders are still at work
			int					CountReady(RoomKind kind) const;
			// How long they need, in ticks; 0 for what is there at once
	static	int					BuildTicks(RoomKind kind);
			// How far they are, from 0 to 1; "part" of the next tick is over
			float				Progress(const Room& room, float part = 0)
									const;
			// The rooms that are being built
			const std::set<int>& Works() const { return fWorks; }
			// The highest floor, or -1 when nothing stands on the ground
			int					TopFloor() const;
			int					Changes() const { return fChanges; }
				// goes up with every change of what is built

			// #pragma mark - how it goes
			int64_t				Money() const { return fMoney; }
			bool				CanPay(int64_t cost) const
									{ return fGame == kFreeGame
										|| cost <= fMoney; }
			Site				TheSite() const { return fSite; }
			GameKind			Game() const { return fGame; }
			int					Stars() const { return fStars; }
				// 6: the title Tower
			int					Population() const { return fPopulation; }
			int					PeopleFor(int stars) const;
			// What the next star needs besides people: 0 when there
			// is, else a RoomKind; kRoomKinds: the judge.
			std::vector<int>	Missing() const;
			int					Now() const { return fTick; }
			int					Day() const { return fTick / kDayTicks; }
			int					Minute() const
									{ return MinuteOf(fTick); }
	static	int					MinuteOf(int tick)
									{ return (int64_t)(tick % kDayTicks)
										* 1440 / kDayTicks; }
			bool				IsWeekend() const
									{ return Day() % kQuarterDays == 2; }
			int					Quarter() const
									{ return Day() / kQuarterDays % 4; }
			// The year begins in spring. In the mountains winter begins a
			// season earlier.
			Season				TheSeason() const
									{ return _SeasonOf(Day()); }
			// Counted from the start
			Season				SeasonOfQuarter(int quarter) const
									{ return _SeasonOf(quarter
										* kQuarterDays); }
			// What a day costs, and what the sun saves or brings
			struct Energy {
				int64_t			gas;
				int64_t			power;
				int64_t			sun;
				int64_t			wind;
			};
			// How wide a tower can be at a floor, what a room costs there,
			// and how much more is paid for the view
	static	int					MostCells(int floor);
	static	int64_t				RoomCost(RoomKind kind, int floor,
									int look = 0);
	static	int64_t				MoveCost(const Room& room, int floor);
	static	float				ViewOf(int floor);
			// What a home, office or hotel room brings: once, a quarter or a
			// night
			int64_t				IncomeOf(const Room& room) const;
	static	int64_t				HomeRent(RoomKind kind);
			// From 0 to 1 while a helicopter is here: it comes, stands on the
			// helipad from 0.3 to 0.7 and goes. -1: there is none.
			float				HelicopterAt(int tick) const;
			Energy				EnergyOf(Season season, Weather weather)
									const;
			int					Year() const
									{ return Day() / kQuarterDays / 4 + 1; }
			int					DayPart() const;
			Weather				TheWeather() const { return fWeather; }
			// Outside, in degrees Celsius: it goes with the place, the
			// season, the hour and the weather.
			int					Temperature() const;
			bool				IsOpen(const Room& room) const;
			// When it opens next, in minutes, or -1 when that is not today
			int					OpensAt(const Room& room) const;
			// Shops and places to eat, which need customers every day
	static	bool				NeedsCustomers(RoomKind kind);
			// Hotel rooms that wait for housekeeping
			int					DirtyRooms() const;
			// Parking spaces with a car
			std::set<int>		TakenSpaces() const;
			int					Spaces() const
									{ return Count(kParking)
										+ Count(kGarage); }
			const Flow&			ByMetro() const { return fByMetro; }
			const Flow&			ByCar() const { return fByCar; }
			// What part of what can be recycled there is: 1 is all of it
	static	const int			kPeopleForRecycling = 1500;
			float				RecyclingLoad() const;
			// For how many offices, places to eat, homes or lifts one
			// archive, wine cellar, storage or machine room is enough; 0
			// for every other kind
	static	int					ServedBy(RoomKind kind);
			// How many there are now
			int					Demand(RoomKind kind) const;
			// The rooms of this kind that can be reached
			int					Serving(RoomKind kind);
			// Shops and places to eat need this many customers a day. After
			// some days with fewer they complain, but they stay.
	static	const int			kFewCustomers = 5;
	static	const int			kComplainsAfter = 3;
			bool				IsSlow(const Room& room) const
									{ return room.slow >= kComplainsAfter; }
			// The medical center has room for so many; the others wait.
	static	const int			kPatients = 4;
			bool				WaitsForDoctor(const Person& person) const;
			// Who is with the doctor
			int					Patients(const Room& room) const
									{ return _Patients(room); }
			// A home near a library
			bool				IsNearLibrary(const Room& room) const;
			// The room is on a floor with a passage to the metro.
			bool				IsAtPassage(const Room& room);
			// How long people waited for a lift there lately, in ticks
			float				WaitAt(int floor) const;
			// Lifts need maintenance once a year.
	static	const int			kServiceDays = 4 * kQuarterDays;
			// How long one that stopped stands still
	static	const int			kRepairTicks = 600;
			// The lift that stands still, or -1: never two at a time
			int					BrokenLift() const;
	static	int64_t				RepairCost() { return 8000; }
			bool				RepairLift();
			// Up (1) or down (-1) first, or neither
			void				SetFirst(int lift, bool weekend, int part,
									int way);
			// False for what needs no way to it, such as a parking space
	static	bool				NeedsWay(RoomKind kind);
			// Nobody else goes there, so the service lift is enough.
	static	bool				OnlyStaff(RoomKind kind);
			// Whoever belongs there can get there, or nobody has to
			bool				IsReached(const Room& room);
			// 0 to 1: how someone likes it there, and why not
			float				Quality(const Room& room, float* noise,
									float* access) const;
			bool				CanReach(int floor, int x, bool staff = false);
			float				MeanWait() const;
			const std::vector<Wish>& Wishes() const { return fWishes; }

			struct Balance {
				int64_t			homes;
				int64_t			offices;
				int64_t			hotels;
				int64_t			food;
				int64_t			shops;
				int64_t			fun;
				int64_t			building;
				int64_t			upkeep;
				int64_t			energy;
				int64_t			other;

				int64_t			Total() const
									{ return homes + offices + hotels + food
										+ shops + fun + building + upkeep
										+ energy + other; }
			};
			const Balance&		ThisQuarter() const { return fBalance; }
			const Balance&		LastQuarter() const { return fLast; }

			// What is kept of a season that is over
			struct Past {
				Balance			money;
				int				people;		// at its end
				int				visitors;
				int				byMetro;
				int				byCar;
				float			mood;		// the mean of its days
				float			wait;		// for a lift, in ticks
			};
	static	const size_t		kMostPast = 40;
			// The oldest first; empty for a tower of an older version
			const std::vector<Past>& History() const { return fHistory; }
			// Of the season that goes on, so far; the days that are over
			Past				SoFar() const;
			// How content everyone is who lives or works here: 0 to 1
			float				MeanMood() const;

			// #pragma mark - what there is to do
			bool				HasTasks() const { return fHasTasks; }
			void				SetTasks(bool on);
			const std::vector<Task>& Tasks() const { return fTasks; }
	static	int64_t				TaskReward(const Task& task);
				// 0: a car for a lift, for free
			bool				CanSwapTask() const
									{ return fSwapDay != Day(); }
			bool				SwapTask(int index);
			int					FreeCars() const { return fFreeCars; }
			Character			TheCharacter() const { return fCharacter; }
			bool				CanChoose() const
									{ return fStars >= 3
										&& fCharacter == kNoCharacter; }
			bool				Choose(Character character);
			const Story&		StoryOf(KnownGuest guest) const
									{ return fStories[guest]; }
			// Who it is now, or -1 when not here
			int					FindKnown(KnownGuest guest) const;
			// What the next step of a story needs, or kRoomKinds
	static	RoomKind			StoryPlace(KnownGuest guest, int step);
	static	int					KnownLook(KnownGuest guest);
			// What visitors say most of a room, or -1
	static	int					MostSaid(const Room& room);

			// The six steps for a first tower; 0 when they are over
			int					GuideStep() const { return fGuide; }
			void				SetGuide(int step) { fGuide = step; }
			// Goes on when what is asked is there. True when it did.
			bool				CheckGuide();
			GuideSpot			TheGuideSpot();

			// #pragma mark - what there is to see
			// The feast of a day, and while it goes on
			Feast				FeastToday() const { return fFeast; }
			Feast				FeastNow() const;
			// In the evening after the tower got its title
			bool				Celebrates() const;
			bool				HasRainbow() const;
			// How far a shooting star is, 0 to 1, or -1
			float				ShootingStar() const;
			// Someone walks through the tower at night.
			bool				Ghost(int& floor, float& x,
									int* _way = NULL) const;

			// #pragma mark - what happens
			std::vector<News>	TakeNews();
			// The choices: money for the fire brigade or for the threat
			int64_t				BrigadeCost() const;
			// Not twice, and not when it would not be here any sooner
			bool				CanCallBrigade() const;
			bool				CallBrigade();
			int					FireCount() const { return fFires; }
			bool				IsFighting() const
									{ return fFightAt > 0 && fTick >= fFightAt; }
			bool				PayThreat();
			void				SearchThreat();
			bool				IsThreatened() const { return fThreat > 0; }
			int64_t				ThreatMoney() const { return fThreatMoney; }

			// The train is in the metro station, or the tram at its stop:
			// how far it still is, in meters from its place, or a large
			// number.
			float				TrainAt(int offset) const;

			// #pragma mark - keeping it
			std::string			Save() const;
			// What the file of a tower begins with in this version, from 1;
			// NULL after the last one
	static	const char*			Magic(int version);
			// Fails for a file with numbers that cannot be, and mends one
			// in which people are in rooms or lifts that are not there.
			// "_mended" tells whether the file was not as it should be.
			bool				Load(const std::string& data,
									bool* _mended = NULL);

			// For the tests
	static	void				BuildAtOnce(bool atOnce)
									{ sAtOnce = atOnce; }
			void				SetMoney(int64_t money) { fMoney = money; }
			void				SetStars(int stars) { fStars = stars; }
			void				StartFire(int room);
			void				StartThreat();
			void				StopLift(int lift);
			void				SetStory(KnownGuest guest, int step);
			void				SetParty() { fPartyDay = Day(); }
			void				SetTask(int index, TaskKind kind, int goal);
			void				SetFind(RoomKind kind, int depth, int left)
									{ fFinds.assign(1, { kind, depth, left }); }
			int					AddPet(int room, int look);

private:
	// A way from one floor to another: "id" is a room (stairs) or a lift.
	struct Link {
		bool			lift;
		int				id;
		int				to;			// the node, or that in the lift
		float			x;
		float			cost;
		int				port;		// where it begins
	};
	struct Edge {
		int				to;
		float			cost;
	};

	// Something that Undo() takes back
	enum ChangeKind {
		kGroundChanged,
		kRoomBuilt,
		kRoomGone,
		kLiftBuilt,
		kLiftGone,
		kLiftEnds,
		kCarAdded,
		kCarGone,
		kRoomMoved
	};
	struct Change {
		ChangeKind		kind;
		int				id;
		int64_t			paid;		// what comes back with it
		std::vector<std::pair<int, uint8_t>> ground;	// as it was
		Room			room;		// as it was, with who belonged there
		int				tick;		// when the room went
		std::vector<Person> people;
		Lift			lift;		// as it was
		bool			reward;		// a car that was free
		bool			gold;		// was sold
		std::vector<Pet> pets;
	};
	struct Done {
		int				until;		// the tick
		std::vector<Change> changes;
	};
	// The changes of one call belong together.
	class Step {
	public:
								Step(World& world);
								~Step() { fWorld.fSteps--; }
	private:
			World&				fWorld;
	};

			template<class Stream>
			void				_Stream(Stream& stream);
			std::string			_Save(int version) const;

			void				_Note(const Change& change);
			bool				_TakeStep(std::vector<Done>& from,
									std::vector<Done>& to, BuildResult* _why);
			// "back" is what would do it again.
			bool				_TakeBack(const Change& change, Change& back);
			Change				_Gone(const Room& room) const;
			void				_Place(Room& room, int floor, int x);
			void				_Reroute(int room, bool isGone);
			void				_Dress(Room& room, int look, bool fine);
			void				_StartWork(Room& room, WorkKind work, int look);
			void				_EndWork(Room& room);
			void				_ContinuePlans();
			void				_HideFinds();
			void				_BreakThrough();
			Pet&				_AddPet(Room& room);
			void				_MayGetPet(Room& room);
			void				_MorePets();
			void				_ForgetPets(int room);
			bool				_WalksDog(Person& person);
			void				_MendMore();
			bool				_BuildFloors(RoomKind kind, int floor, int x);
			BuildResult			_Check(RoomKind kind, int floor, int x,
									int64_t& cost) const;
			bool				_ReturnRoom(const Change& change);
			bool				_ReturnLift(const Lift& lift);
			bool				_IsFreeForLift(const Lift& lift, int floor)
									const;
			void				_SetEnds(Lift& lift, int bottom, int top);
			void				_RemoveLift(int id);
			const Room*			_First(RoomKind kind) const;
			bool				_StationAt(int floor, int x) const;
			float				_StationPull();

			int					_Index(int floor, int x) const
									{ return (floor - kLowestFloor) * kCells
										+ x; }
			float				_Random();
			int					_Random(int below);
			void				_Tell(NewsKind kind, int room = -1,
									int person = -1, int value = 0,
									int64_t money = 0,
									RoomKind what = kRoomKinds,
									int floor = 0);
			Person&				_AddToHome(Room& room, PersonKind kind,
									bool old = false);
			void				_ChooseHousehold(Room& room);
			void				_GrowHouseholds();
			bool				_TooWide(int floor, int x, int cells) const;
			void				_Helicopter();
			int					_FreshLook(RoomKind kind);
			void				_Pay(int64_t money, int64_t Balance::*where);
			bool				_Holds(int floor, int x) const;
			bool				_IsFree(int floor, int x, int cells) const;
			void				_Mark(const Room& room, int id);
			void				_RemoveRoom(int id);
			bool				_IsNeeded(const Room& room) const;
			void				_Changed();

			// ways
			void				_MakeWays();
			int					_NodeAt(int floor, int x) const;
			const std::vector<float>& _Distances(int node, bool staff);
			void				_NextLeg(Person& person);
			void				_GiveUp(Person& person);
			void				_Go(Person& person, int room);
				// or -1: outside
			void				_Arrive(Person& person);
			void				_LeaveRoom(Person& person);
			void				_LeaveQueue(Person& person);
			void				_AddWay(int from, int to, float cost,
									bool staffOnly);
			float				_ExitX();

			// people
			int					_FreeSpace();
	static	bool				_Drives(const Person& person);
			void				_Count(Flow& flow);
			float				_Share(RoomKind kind) const;
			void				_CountServing();
			Person&				_Add(PersonKind kind, int room);
			void				_Forget(int id);
			void				_Move(Person& person);
			void				_Decide(Person& person);
			void				_DecideResident(Person& person);
			int					_Find(bool (*test)(RoomKind),
									const Person& person);
			int					_FreePlace(const Room& room,
									bool staff) const;
			int					_Room(const Room& room) const;
			int					_At(int minute) const;
			void				_MoveIn(Room& room);
			void				_MoveOut(Room& room);
			void				_SendHome(Room& room);

			void				_MoveLift(Lift& lift);
			void				_OpenDoors(Lift& lift, Car& car, bool works);
			int					_CallAhead(const Lift& lift, const Car& car,
									int way) const;
			bool				_IsCalled(const Lift& lift, int floor,
									int way) const;
			int					_CallFirst(const Lift& lift, const Car& car,
									int way) const;
			void				_Maintain();
			void				_CheckLifts();
			void				_StartLift(Lift& lift);
			void				_CountWaits();

			// days
			void				_NewDay();
			void				_NewQuarter();
			Season				_SeasonOf(int day) const;
			void				_KeepQuarter();
			void				_ChooseFeast();
			void				_NewTasks();
			bool				_FreshTask(Task& task);
			int					_TaskNow(TaskKind kind) const;
			void				_CheckTasks(bool endOfDay);
			void				_CheckStories();
			void				_TakeHome(Room& room, KnownGuest guest);
			bool				_WriterTakes(Room& room);
			void				_SendKnown();
			void				_WriteReview(Room& room,
									const Person& person);
			bool				_ComesByAir() const;
			bool				_HasReached(RoomKind kind,
									bool unready = false);
			void				_Hire(Room& room);
			void				_FinishRooms();
			void				_SendVisitors();
			bool				_StayOver(Person& person);
			int					_Patients(const Room& room) const;
			void				_CountCustomers(Room& room);
			void				_LetRooms();
			void				_CheckStars();
			void				_CheckWishes();
			void				_Burn();
			void				_EndFire();
			void				_Mend();
			void				_MendRooms();
			void				_MendPeople();
			void				_MendPlay();
			bool				_IsSound() const;
			void				_ThreatTick();
			float				_StressOf(const Room& room) const;

			uint32_t			fSeed;
			int					fTick;
			int64_t				fMoney;
			int					fStars;
			int					fPopulation;
			int					fNextId;
			int					fChanges;
			std::vector<uint8_t> fGround;	// RoomKind + 1, or 0
			std::vector<int>	fRoomAt;	// id, or 0; lifts are negative
			std::map<int, Room>	fRooms;
			std::map<int, Lift>	fLifts;
			std::map<int, Person> fPeople;
			int					fCounts[kRoomKinds];
			std::vector<Wish>	fWishes;
			std::vector<News>	fNews;
			Balance				fBalance;
			Balance				fLast;
			Weather				fWeather;
			int					fFires;
			int					fFightAt;	// when someone comes, or 0
			int					fThreat;	// ticks that are left
			int					fThreatRoom;
			int64_t				fThreatMoney;
			bool				fSearching;
			int					fJudge;		// the person, or -1
			int					fJudgeDay;
			bool				fJudged;	// and was happy
			Flow				fByMetro;
			Flow				fByCar;
			Site				fSite;
			GameKind			fGame;
			Character			fCharacter;
			Feast				fFeast;
			int					fPartyDay;	// or -1
			int					fGuide;
			std::vector<Past>	fHistory;
			Past				fSoFar;		// mood and wait: sums
			int					fDays;		// in these sums
			int					fWaitDays;
			int					fLastVisitors;	// of the last whole day
			float				fLastWait;
			bool				fHasTasks;
			std::vector<Task>	fTasks;
			int					fSwapDay;
			int					fFreeCars;
			Story				fStories[kKnownGuests];
			std::map<int, Pet>	fPets;
			std::vector<Find>	fFinds;		// the next one first
			std::vector<Plan>	fPlans;

			// not kept
			std::set<int>		fWorks;		// rooms that are being built
	static	bool				sAtOnce;
			std::vector<Done>	fUndo;
			std::vector<Done>	fRedo;
			bool				fTakesBack;
			int					fSteps;		// calls that are busy
			bool				fJoins;
			bool				fNewStep;	// the next change is not joined
			std::set<int>		fSearched;	// cells that were dug before
			struct {
				int				floor;
				int				x;
				int				cells;		// 0: nothing is found now
			} fBreak;
			std::vector<float>	fWaits;		// of each floor
			int					fTrash;		// what was told, or -1

			// made anew when something is built
			bool				fWaysOld;
			std::vector<int>	fNodeAt;	// for each cell
			std::vector<std::vector<Edge>> fEdges[2];	// for staff: [1]
			std::map<int, int>	fLiftNodes;	// the lift's lowest floor
			std::map<std::pair<int, int>, int> fPorts; // of a lift, floor
			std::vector<std::vector<Link>> fLinks;		// of each node
			std::map<int, int>	fPassages;	// of rows with a station
			std::map<int, int>	fServing;	// of a RoomKind
			std::vector<int>	fLibraries;	// their floors
			std::vector<std::vector<float>> fDistances[2];
			std::vector<int>	fGone;
};


#endif	// WORLD_H
