/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Where a task is shown, and when R5 ToDo tells about it.
 */


#include "Tasks.cpp"

#include <stdio.h>
#include <stdlib.h>


#define CHECK(expression) check(expression, #expression, __LINE__)

static int sFailed = 0;


static void
check(bool ok, const char* what, int line)
{
	if (ok)
		return;
	printf("line %d: %s\n", line, what);
	sFailed++;
}


static Task
task(const char* title, int day = kNoDay, int minute = kNoMinute,
	int doneDay = kNoDay)
{
	Task result;
	result.title = title;
	result.day = day;
	result.minute = minute;
	result.doneDay = doneDay;
	return result;
}


static std::string
shown(const Tasks& tasks, task_view view, uint64_t list = 0,
	const char* search = "", int today = 100)
{
	static const char kNames[] = "LTMFND";
	std::string text;
	for (const TaskRow& row : tasks.Rows(view, list, search, today)) {
		text += text.empty() ? "" : " ";
		text += kNames[row.group];
		text += ":" + tasks.all[row.index].title;
	}
	return text;
}


static void
test_days()
{
	CHECK(day_number(1970, 1, 1) == 0);
	CHECK(day_number(2026, 12, 26) == 20813);
	for (int number = -200000; number < 200000; number += 1) {
		int year, month, day;
		day_date(number, &year, &month, &day);
		const bool comesBack = day_number(year, month, day) == number
			&& month >= 1 && month <= 12 && day >= 1 && day <= 31;
		CHECK(comesBack);
		if (!comesBack)
			break;
	}
	// The days on which the clock changes too.
	for (int number = 20454; number < 20454 + 365; number++) {
		CHECK(day_of_time(time_on_day(number, 0)) == number);
		CHECK(day_of_time(time_on_day(number, 23 * 60 + 59)) == number);
	}
}


static void
test_rows()
{
	Tasks tasks;
	TaskList home;
	home.name = "Home";
	const uint64_t list = tasks.Add(home).id;
	tasks.Add(task("rent", 99));
	tasks.Add(task("present", 100)).list = list;
	tasks.Add(task("garage", 100, 930));
	tasks.Add(task("plants", 100, kNoMinute, 100));
	tasks.Add(task("report", 101, 540));
	tasks.Add(task("holiday", 140));
	tasks.Add(task("paint")).list = list;
	tasks.Add(task("old", 50, kNoMinute, 60));
	CHECK(shown(tasks, kTodayView)
		== "L:rent T:garage T:present T:plants M:report");
	CHECK(shown(tasks, kComingView) == "M:report F:holiday");
	CHECK(shown(tasks, kEverythingView) == "L:rent T:garage T:present "
		"M:report F:holiday N:paint D:plants");
	CHECK(shown(tasks, kDoneView) == "D:plants D:old");
	CHECK(shown(tasks, kListView, list) == "T:present N:paint");
	CHECK(shown(tasks, kSearchView, 0, "PRE") == "T:present");
	CHECK(tasks.Count(kTodayView, 0, 100) == 3);
	CHECK(tasks.Count(kComingView, 0, 100) == 2);
	CHECK(tasks.Count(kEverythingView, 0, 100) == 6);
	CHECK(tasks.Count(kListView, list, 100) == 2);

	// late, and done today: still in sight today, gone tomorrow
	tasks.all[0].doneDay = 100;
	CHECK(shown(tasks, kTodayView).find("T:rent") != std::string::npos);
	CHECK(shown(tasks, kTodayView, 0, "", 101).find("rent")
		== std::string::npos);

	tasks.RemoveList(list);
	CHECK(tasks.lists.empty() && tasks.all[1].list == 0);
	const uint64_t first = tasks.all[0].id;
	tasks.Remove(first);
	CHECK(tasks.Find(first) == NULL && tasks.all.size() == 7);
}


static void
test_tell()
{
	Tasks tasks;
	Task garage = task("garage", 20813, 930);
	garage.remind = true;
	const uint64_t id = tasks.Add(garage).id;
	Task whole = task("the whole day", 20813);
	whole.remind = true;
	tasks.Add(whole);
	tasks.Add(task("quiet", 20813, 930));
	const time_t moment = time_on_day(20813, 930);
	CHECK(tasks.ToTell(time_on_day(20813, kMorning) - 1).empty());
	CHECK(tasks.ToTell(time_on_day(20813, kMorning)).size() == 1);
	CHECK(tasks.ToTell(moment - 1).size() == 1);
	CHECK(tasks.ToTell(moment).size() == 2);
	// told once, and again when it is put at another time
	tasks.Find(id)->told = moment;
	CHECK(tasks.ToTell(moment + 60).size() == 1);
	tasks.Find(id)->minute = 960;
	CHECK(tasks.ToTell(moment + 30 * 60).size() == 2);
	tasks.Find(id)->doneDay = 20813;
	CHECK(tasks.ToTell(moment + 30 * 60).size() == 1);
}


int
main()
{
	setenv("TZ", "Europe/Amsterdam", 1);
	tzset();
	test_days();
	test_rows();
	test_tell();
	if (sFailed > 0) {
		printf("tasks_test: %d failed\n", sFailed);
		return 1;
	}
	printf("tasks_test: ok\n");
	return 0;
}
