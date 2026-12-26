/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tasks of R5 ToDo: which one is where, and when to tell about it.
 */


#include "Tasks.h"

#include <algorithm>


// Howard Hinnant's days_from_civil and civil_from_days (public domain): a
// year starts in March, and 400 years are always as long.
int
day_number(int year, int month, int day)
{
	year -= month <= 2 ? 1 : 0;
	const int era = (year >= 0 ? year : year - 399) / 400;
	const int yearOfEra = year - era * 400;
	const int dayOfYear = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5
		+ day - 1;
	const int dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100
		+ dayOfYear;
	return era * 146097 + dayOfEra - 719468;
}


void
day_date(int number, int* year, int* month, int* day)
{
	number += 719468;
	const int era = (number >= 0 ? number : number - 146096) / 146097;
	const int dayOfEra = number - era * 146097;
	const int yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524
		- dayOfEra / 146096) / 365;
	const int dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4
		- yearOfEra / 100);
	const int shifted = (5 * dayOfYear + 2) / 153;
	*day = dayOfYear - (153 * shifted + 2) / 5 + 1;
	*month = shifted + (shifted < 10 ? 3 : -9);
	*year = yearOfEra + era * 400 + (*month <= 2 ? 1 : 0);
}


int
day_of_time(time_t time)
{
	struct tm local;
	localtime_r(&time, &local);
	return day_number(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}


time_t
time_on_day(int day, int minute)
{
	struct tm local = {};
	day_date(day, &local.tm_year, &local.tm_mon, &local.tm_mday);
	local.tm_year -= 1900;
	local.tm_mon--;
	local.tm_hour = minute / 60;
	local.tm_min = minute % 60;
	local.tm_isdst = -1;
	return mktime(&local);
}


time_t
Task::TellAt() const
{
	if (!remind || !HasDay() || IsDone())
		return 0;
	return time_on_day(day, HasTime() ? minute : kMorning);
}


// #pragma mark - Tasks


Task&
Tasks::Add(const Task& task)
{
	all.push_back(task);
	all.back().id = nextId++;
	return all.back();
}


TaskList&
Tasks::Add(const TaskList& list)
{
	lists.push_back(list);
	lists.back().id = nextId++;
	return lists.back();
}


Task*
Tasks::Find(uint64_t id)
{
	Task* found = NULL;
	for (Task& task : all) {
		if (task.id == id)
			found = &task;
	}
	return found;
}


const Task*
Tasks::Find(uint64_t id) const
{
	return const_cast<Tasks*>(this)->Find(id);
}


TaskList*
Tasks::FindList(uint64_t id)
{
	TaskList* found = NULL;
	for (TaskList& list : lists) {
		if (list.id == id)
			found = &list;
	}
	return found;
}


const TaskList*
Tasks::FindList(uint64_t id) const
{
	return const_cast<Tasks*>(this)->FindList(id);
}


void
Tasks::Remove(uint64_t id)
{
	all.erase(std::remove_if(all.begin(), all.end(),
		[id](const Task& task) { return task.id == id; }), all.end());
}


void
Tasks::RemoveList(uint64_t id)
{
	for (Task& task : all) {
		if (task.list == id)
			task.list = 0;
	}
	lists.erase(std::remove_if(lists.begin(), lists.end(),
		[id](const TaskList& list) { return list.id == id; }), lists.end());
}


static std::string
lower_case(const std::string& text)
{
	std::string result(text);
	for (char& c : result) {
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
	}
	return result;
}


static task_group
group_of(const Task& task, int today)
{
	if (task.IsDone())
		return kDoneGroup;
	if (!task.HasDay())
		return kNoDayGroup;
	if (task.day < today)
		return kLateGroup;
	if (task.day == today)
		return kTodayGroup;
	return task.day == today + 1 ? kTomorrowGroup : kLaterGroup;
}


// "wanted" is in small letters.
static bool
is_in_view(const Task& task, task_view view, uint64_t list,
	const std::string& wanted, int today, task_group* group)
{
	const task_group found = group_of(task, today);
	*group = found;
	const bool doneToday = task.doneDay == today;
	switch (view) {
		case kTodayView:
			if (doneToday && task.HasDay() && task.day <= today) {
				*group = kTodayGroup;
				return true;
			}
			return found <= kTomorrowGroup;
		case kComingView:
			return found == kTomorrowGroup || found == kLaterGroup;
		case kEverythingView:
			return !task.IsDone() || doneToday;
		case kDoneView:
			return task.IsDone();
		case kListView:
			return task.list == list && (!task.IsDone() || doneToday);
		case kSearchView:
			return lower_case(task.title).find(wanted) != std::string::npos
				|| lower_case(task.note).find(wanted) != std::string::npos;
	}
	return false;
}


std::vector<TaskRow>
Tasks::Rows(task_view view, uint64_t list, const std::string& search,
	int today) const
{
	const std::string wanted = lower_case(search);
	std::vector<TaskRow> rows;
	for (size_t i = 0; i < all.size(); i++) {
		TaskRow row = { kNoDayGroup, i };
		if (is_in_view(all[i], view, list, wanted, today, &row.group))
			rows.push_back(row);
	}
	std::stable_sort(rows.begin(), rows.end(),
		[this](const TaskRow& one, const TaskRow& other) {
			const Task& a = all[one.index];
			const Task& b = all[other.index];
			if (one.group != other.group)
				return one.group < other.group;
			if (one.group == kDoneGroup)
				return a.doneDay > b.doneDay;	// the latest first
			if (a.IsDone() != b.IsDone())
				return b.IsDone();
			if (a.day != b.day)
				return a.day < b.day;
			// Those with a time first, then the others.
			if (a.HasTime() != b.HasTime())
				return a.HasTime();
			return a.minute < b.minute;
		});
	return rows;
}


int
Tasks::Count(task_view view, uint64_t list, int today) const
{
	int count = 0;
	for (const Task& task : all) {
		task_group group;
		// Tomorrow is below today, but it is not for today.
		if (!task.IsDone() && is_in_view(task, view, list, "", today, &group)
			&& (view != kTodayView || group != kTomorrowGroup)) {
			count++;
		}
	}
	return count;
}


std::vector<uint64_t>
Tasks::ToTell(time_t now) const
{
	std::vector<uint64_t> found;
	for (const Task& task : all) {
		const time_t moment = task.TellAt();
		if (moment != 0 && moment <= now && task.told != moment)
			found.push_back(task.id);
	}
	return found;
}
