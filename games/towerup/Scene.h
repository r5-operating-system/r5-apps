/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * What the tower looks like. No Haiku headers, so that
 * tests/towerup_picture.cpp can make pictures on any computer.
 */
#ifndef SCENE_H
#define SCENE_H


#include <map>
#include <set>
#include <unordered_map>

#include "People.h"
#include "Shelf.h"
#include "World.h"


static const float kFloorMeters = 3.375f;
	// on the screen: the pictures are 432 pixels high, 128 for a meter


// Where someone looks: the lower left corner, and the pixels of a meter
struct View {
	float		zoom;
	float		x;			// meters
	float		floor;		// floors

	float		Left(float at) const { return (at - x) * zoom; }
	// The lower edge of a floor, in an image that is `height` high
	float		Bottom(float at, int height) const
					{ return height - (at - floor) * kFloorMeters * zoom; }
	float		MetersAt(float left) const { return x + left / zoom; }
	float		FloorAt(float top, int height) const
					{ return floor + (height - top) / kFloorMeters / zoom; }
};

enum Shows {
	kShowAll = 0,
	kShowMood,
	kShowRent,
	kShowWait		// of floors, not of rooms
};

// How a room looks with that shown, or 0 where there is nothing to show
uint32_t	overlay_color(const World& world, const Room& room, Shows shows);
// How long people wait for a lift on this floor: green, yellow or red
uint32_t	wait_color(const World& world, int floor);

// The light on a picture that the player keeps
enum PhotoLight {
	kPhotoNow = 0,
	kPhotoDay,
	kPhotoEvening,
	kNoPhoto
};

// What the player is doing
struct Hand {
	Shows		shows;
	int			room;		// chosen, or -1
	int			lift;
	int			person;
	// What would be built
	bool		builds;
	bool		buildsLift;
	int			kind;		// RoomKind or LiftKind
	int			floor;
	int			top;
	int			x;
	int			cells;
	bool		allowed;
	bool		removes;	// a red frame instead
	int			look;		// of a room, or -1
	int			moves;		// the room that gets another place, or -1
	bool		points;		// the keys are here, with nothing to demolish
	bool		contrast;	// black and yellow lines
	// What the explanation is about
	GuideSpot	spot;
	// The point of its panel: down, or up with a height below 0. In pixels
	float		tipX;
	float		tipY;
	float		tipHeight;
	uint32_t	tipColor;

				Hand();
};


class Scene {
public:
								Scene(Shelf& shelf);

			// The signs over rooms and people: nobody can get there, someone
			// has a wish. Without them there are colored
			// dots.
			void				SetSigns(const PictureRef& warning,
									const PictureRef& idea);
			// Over a row at a lift with someone who is angry: how many wait.
			// The words come from the caller, when WantsRow() asks for them.
			int					WantsRow() const { return fWantedRow; }
			void				SetRow(int count, const PictureRef& label);
			void				ForgetRows() { fRows.clear(); fRowWide = 0; }

			// What a room has just earned, over it. As with the rows the
			// words come from the caller.
			int64_t				WantsAmount() const { return fWantedAmount; }
			void				SetAmount(int64_t money,
									const PictureRef& label);
			void				ForgetAmounts() { fAmounts.clear(); }
			// `calm`: what moves by itself stands still
			void				SetShown(bool nights, bool weather,
									bool lightning, bool amounts, bool calm);

			// The start screen: 0 not there, to 1. The name of the game
			// stands at the left, and there are no signs.
			void				SetTitle(float strength) { fTitle = strength; }
			// A picture to keep: without signs, and in another light
			void				SetPhoto(PhotoLight light) { fPhoto = light; }
			// Of the screen: for what has a size in pixels of its own
			void				SetScale(float scale) { fScale = scale; }
	static	Frame				TitlePlace(int width, int height);

			// Before each Tick(), so that everyone moves evenly
			void				Remember(const World& world);
			// `part`: how much of the next tick has gone by; `ticks`: since
			// the last image.
			void				Build(World& world, const View& view,
									int width, int height, float part,
									float ticks, const Hand& hand);
			// Not at the same time as Build(). The world may go on.
			void				Draw(Canvas& canvas, uint32_t* pixels,
									int pixelsPerRow);
			// The same for another painter: these below, then those.
			const std::vector<Item>& Still() const { return fStill; }
			const std::vector<Item>& Moving() const { return fMoving; }

			// The size of the last Build()
			bool				HasSize(int width, int height) const
									{ return fWidth == width
										&& fHeight == height; }
			// Another tower comes.
			void				Forget();

			// Which person or pet is at this place on the screen, or -1
			int					PersonAt(float left, float top) const;
			// Only who was drawn, or would be there, in the last Build()
			bool				PlaceOf(int person, float& x,
									float& floor) const;
	static	float				Daylight(int minute, Season season);

private:
	struct Shown {
		float			beforeX;
		float			beforeFloor;
		float			x;
		float			y;			// from the front, meters
		float			z;
		float			floor;
		float			walked;
		int				way;
		int				seen;
	};
	struct Spot {
		int				person;
		Frame			frame;
	};
	struct Pose {
		float			x;
		float			y;
		float			z;
		float			floor;
		float			low;
		int				picture;
		int				way;		// 0: as he or she came
		bool			fixed;		// not walking there
	};

			PictureRef			_Get(int index);
			// In meters; `day` and `evening` are pictures of 432 pixels for
			// a floor.
			Item				_Tile(int day, int evening, float x,
									float floor, float cells, float floors,
									float light, float from = 0) const;
			void				_Light(Item& item, float light) const;
			bool				_Sees(float x, float floor, float cells,
									float floors) const;
	static	bool				_Clip(Item& item, const Frame& frame);

			void				_AddSky(const World& world);
			void				_AddGround(const World& world);
			void				_AddRooms(World& world);
			// Rooms that are being built, and the builders
			void				_AddWorks(const World& world, float part,
									float ticks);
			void				_AddWork(const World& world,
									const Room& room, float done);
			void				_AddBuilder(int who, int picture, float x,
									float floor, float y, float z, int way,
									float light);
			void				_AddSparks(float x, float floor, float y,
									float z, int seed);
			void				_AddCranes(const World& world, float ticks);
			void				_AddRope(float x, float top, float bottom);
			void				_AddCradle(const World& world);
			void				_AddCleaner(int which, int picture, float x,
									float floor, float y, int way, float light);
			void				_AddNewRoom(const World& world,
									const Room& room, float done, float light);
			void				_AddRemodeling(const World& world,
									const Room& room, float done, float light);
			void				_FindFacade(const World& world);
			bool				_Rises(const World& world, const Room* room)
									const;
			const int*			_ShownOf(const World& world,
									const Room& room) const;
			void				_AddLifts(World& world, float part);
			void				_AddBlades(const Room& room);
			void				_AddHelicopter(const World& world, float part);
			void				_AddTrains(const World& world, float part);
			void				_AddPeople(World& world, float part,
									float ticks);
			void				_AddPerson(std::vector<Item>& items,
									int look, const Pose& pose, float light);
			void				_AddStaff(const Room& room, float light);
			void				_AddPet(const Pet& pet, float x, float floor,
									float y, float z, int picture, int way,
									float light);
			// Where it is at home
			void				_AddPets(const World& world);
			// Beside who takes it for a walk
			void				_AddDog(const Pet& pet, const Pose& person,
									float light);
			const Pet*			_DogWith(const Person& person) const;
			void				_AddDogWalkers(const World& world, float part);
			// People who are there for a feast, and who go nowhere
			void				_AddCrowd(float x, float cells, int floor,
									int count, bool sits, float light,
									int seed);
			void				_AddFeast(World& world);
			// The evening in which the tower got its title
			void				_AddCelebration(const World& world);
			void				_AddNight(const World& world);
			void				_AddFires(const World& world);
			void				_AddWeather(const World& world);
			void				_AddAmounts(const World& world);
			void				_AddWaits(const World& world);
			void				_AddSpot(const GuideSpot& spot);
			void				_AddHand(const World& world,
									const Hand& hand);
			void				_AddTitle();
			void				_AddRow(int count, float x, int floor);
			void				_AddLabels();
			void				_AddSign(const PictureRef& picture, float x,
									float y, float size, uint32_t color);
			bool				_IsLit(const World& world,
									const Room& room) const;
			float				_RoomLight(const World& world,
									const Room& room) const;

			Shelf&				fShelf;
			// By day and in the evening
			struct Pictures {
				int	usual[2];
				int	messy[2];
				int	seasons[4][2];	// of what is outside
			};
			// Those of the finer class come after the usual ones.
			std::vector<Pictures>	fRooms[kRoomKinds];
			const Pictures&		_PicturesOf(const Room& room) const;
			int					fBlades[6];
			int					fEmpty[2];
			int					fShafts[kLiftKinds];
			int					fCabins[kLiftKinds];
			int					fCars[4];
			int					fTrain;
			int					fHelicopters[3];
				// two of it flying, and one that stands
			int					fTram;
			int					fSleigh;
			int					fStreet[kSites][4][2];	// by season
			int					fSoil;
			int					fSkyline[kSites][4][2][2];
				// the near one and the far one
			int					fFeasts[4][2];
			int					fLooks[kLooks + kBuilders + kCleaners];
			int					fPets[kPetLooks];
			int					fSites[2];		// bare, and with walls
			int					fScaffold;
			int					fMast;
			int					fJib;
			int					fBack;
			int					fHead;
			int					fLoads[3];
			int					fCradle;
			struct Crane {
				float			x;
				float			high;		// the floor of its arm
				float			up;			// 0 gone to 1
			};
			std::vector<Crane>	fCranes;
			int					fCraneImage = -1;	// drawn last
			// Where the window cleaners hang
			struct Facade {
				int				side;		// -1 left, 1 right, 0 nowhere
				int				x;
				int				bottom;
				int				top;
			} fFacades[2] = {};
			PictureRef			fClouds[3];
			PictureRef			fRainbow;
			PictureRef			fBeams[4];
			PictureRef			fWarning;
			PictureRef			fIdea;
			std::map<int, PictureRef> fRows;	// by how many wait
			int					fWantedRow = 0;
			float				fRowWide = 0;	// the widest of them
			struct Paid {
				int64_t			earned;		// when it was looked at last
				int64_t			shows;		// or 0
				double			since;		// seconds
				int				image;
			};
			std::map<int, Paid>	fPaid;		// by room
			std::map<int64_t, PictureRef> fAmounts;
			int64_t				fWantedAmount = 0;
			bool				fNights = true;
			bool				fWeather = true;
			bool				fLightning = false;
			bool				fShowsAmounts = false;
			bool				fCalm = false;
			float				fMoves = 0;	// fTime, or still
			double				fFlashed = 0;	// seconds

			View				fView;
			int					fWidth;
			int					fHeight;
			int					fFinest;
			float				fDay;		// 0 night to 1 day
			float				fTime;		// ticks, for what moves by itself
			int					fImage;
			int					fName;		// the picture of it
			float				fTitle;
			float				fScale;
			PhotoLight			fPhoto;
			std::vector<std::pair<float, float>> fSigns;	// of this image

			std::vector<Item>	fStill;
			std::vector<Item>	fMoving;
			struct Label {
				int				count;
				float			x;
				int				floor;
			};
			std::vector<Label>	fLabels;	// drawn over everything
			std::vector<Item>	fBefore;	// fStill of the last image
			std::vector<uint32_t> fLayer;
			int					fLayerWidth;
			int					fLayerHeight;

			std::unordered_map<int, Shown> fShown;
			// The dogs that are out, by who is with them: for this image only
			std::unordered_map<int, const Pet*> fWalked;
			std::vector<Spot>	fSpots;
			std::set<int>		fUnreached;	// rooms
			int					fChanges;
};


#endif	// SCENE_H
