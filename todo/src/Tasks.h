/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tasks of R5 ToDo: which one is where, and when to tell about it.
 */
#ifndef TASKS_H
#define TASKS_H


#include <stdint.h>
#include <time.h>

#include <string>
#include <vector>


// Plain C++, so tests/run.sh can test it on the build computer.

static const int kNoDay = INT32_MIN;
static const int kNoMinute = -1;
static const int kMorning = 9 * 60;
	// when to tell about a task that has a day, but not a time

// A day is the number of days since 1 January 1970 on the person's calendar,
// so that a task stays on its day in another time zone.
int			day_number(int year, int month, int day);
void		day_date(int number, int* year, int* month, int* day);
int			day_of_time(time_t time);
time_t		time_on_day(int day, int minute);

struct Task {
	uint64_t	id = 0;
	std::string	title;
	std::string	note;
	uint64_t	list = 0;			// 0: in no list
	int			day = kNoDay;
	int			minute = kNoMinute;	// of the day
	bool		remind = false;
	int64_t		told = 0;			// the moment that was told about
	int			doneDay = kNoDay;	// the day it was done

	bool		IsDone() const { return doneDay != kNoDay; }
	bool		HasDay() const { return day != kNoDay; }
	bool		HasTime() const { return HasDay() && minute != kNoMinute; }
	time_t		TellAt() const;		// 0: never
};

struct TaskList {
	uint64_t	id = 0;
	std::string	name;
	int			color = 0;
};

// What the column at the left can show.
enum task_view {
	kTodayView,
	kComingView,
	kEverythingView,
	kDoneView,
	kListView,
	kSearchView
};

enum task_group {
	kLateGroup,
	kTodayGroup,
	kTomorrowGroup,
	kLaterGroup,
	kNoDayGroup,
	kDoneGroup,
	kGroupCount
};

struct TaskRow {
	task_group	group;
	size_t		index;				// in Tasks::all
};

struct Tasks {
	std::vector<Task>		all;
	std::vector<TaskList>	lists;
	uint64_t				nextId = 1;

	// The new task or list has the next id.
	Task&		Add(const Task& task);
	TaskList&	Add(const TaskList& list);
	Task*		Find(uint64_t id);
	const Task*	Find(uint64_t id) const;
	TaskList*	FindList(uint64_t id);
	const TaskList* FindList(uint64_t id) const;
	void		Remove(uint64_t id);
	// Its tasks stay, in no list.
	void		RemoveList(uint64_t id);

	// In the order in which they are shown: by group, and in a group by time.
	// A task that was done today stays in sight, so that a wrong click is
	// easy to put right. "list" is for kListView, "search" for kSearchView.
	std::vector<TaskRow> Rows(task_view view, uint64_t list,
					const std::string& search, int today) const;
	// How many there are to do.
	int			Count(task_view view, uint64_t list, int today) const;
	// The ids of the tasks to tell about now.
	std::vector<uint64_t> ToTell(time_t now) const;
};


#endif	// TASKS_H
