/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pictures: all of them small, and from near the large ones, read by a
 * thread of its own when they are needed. No Haiku headers.
 */
#ifndef SHELF_H
#define SHELF_H


#include <condition_variable>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "Canvas.h"
#include "World.h"


class PictureReader {
public:
	virtual						~PictureReader();

	// Reads "small/<name>" or "large/<name>"; with make_picture(). NULL
	// when it is not there. Called from several threads.
	virtual	PictureRef			Read(const std::string& path, bool cut,
									int scale, int finest) = 0;
};


// Has a picture for each season
bool	is_seasonal(RoomKind kind);
// Of a room: "home-small-fine-1"; what comes after it is the state of the
// room, "-day" or "-evening"
std::string	picture_name(RoomKind kind, int look, bool fine = false);
// Of a dog or a cat
std::string		pet_picture(int look);
// The part of a person's sheet with the head and the shoulders, `shape` times
// as wide as it is high. The head is looked for: not everyone is as tall.
Frame	portrait_frame(const Picture& sheet, float shape);


class Shelf {
public:
	enum {
		kSmallScale = 2		// a quarter of the size
	};

								Shelf(PictureReader* reader);
								~Shelf();

			// False when one is missing; `Missing()` says which.
			bool				ReadSmall(Canvas& canvas);
			const std::string&	Missing() const { return fMissing; }

			// Every picture there is, and whether it has an outline cut out
	static	std::vector<std::pair<std::string, bool>> Names();
			int					Find(const std::string& name) const;
			// `finest`: the size that is wanted, 0 for full. A smaller one
			// comes back until that has been read.
			PictureRef			Get(int index, int finest);
			// Get() gives the size that is wanted.
			bool				HasRead(int index, int finest);
			// Once for every image: lets go of what was not used for long.
			void				Tidy();
			// Goes up when a large picture was read.
			int					Changes();
			void				WaitForAll();

private:
	struct Entry {
		std::string		name;
		bool			cut;
		PictureRef		small;
		PictureRef		large;
		int				wanted;		// size, or -1
		int				used;		// when
	};

								Shelf(const Shelf&);
			Shelf&				operator=(const Shelf&);

			void				_Add(const std::string& name, bool cut);
			void				_Read();

			PictureReader*		fReader;
			std::vector<Entry>	fEntries;
			std::map<std::string, int> fNames;
			std::string			fMissing;
			std::vector<int>	fQueue;
			int					fTime;
			int					fChanges;
			bool				fReading;
			bool				fQuit;
			std::mutex			fLock;
			std::condition_variable fWork;
			std::condition_variable fIdle;
			std::thread			fThread;
};


#endif	// SHELF_H
