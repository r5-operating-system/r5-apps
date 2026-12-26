/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The file with the tasks.
 */


#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

#include <algorithm>
#include <vector>

#include "AppParts.h"
#include "ToDo.h"


static const char* const kTasksFile = "R5 ToDo/tasks";

// What HaikuToDo wrote: a file for each task, with the note in it.
static const char* const kOldTasks = "HaikuToDo/Tasks";
static const char* const kOldCategories = "HaikuToDo/Categories";
static const char* const kOldCategory = "HAIKU_TO_DO:Category";
static const char* const kOldFinished = "HAIKU_TO_DO:Finished";
static const char* const kOldAll = "ALL";
static const off_t kLongestNote = 1024 * 1024;


BString
tasks_file()
{
	return settings_file(kTasksFile);
}


status_t
load_tasks(Tasks* tasks)
{
	BMessage saved;
	const status_t status = read_message(tasks_file(), &saved);
	if (status != B_OK)
		return status;
	BMessage fields;
	for (int32 i = 0; saved.FindMessage("list", i, &fields) == B_OK; i++) {
		TaskList list;
		list.id = fields.GetUInt64("id", 0);
		list.name = fields.GetString("name", "");
		list.color = std::max((int32)0, fields.GetInt32("color", 0))
			% kListColorCount;
		tasks->lists.push_back(list);
		tasks->nextId = std::max(tasks->nextId, list.id + 1);
	}
	for (int32 i = 0; saved.FindMessage("task", i, &fields) == B_OK; i++) {
		Task task;
		task.id = fields.GetUInt64("id", 0);
		task.title = fields.GetString("title", "");
		task.note = fields.GetString("note", "");
		task.list = fields.GetUInt64("list", 0);
		task.day = fields.GetInt32("day", kNoDay);
		task.minute = fields.GetInt32("minute", kNoMinute);
		if (task.minute < 0 || task.minute >= 24 * 60)
			task.minute = kNoMinute;
		task.remind = fields.GetBool("remind", false);
		task.told = fields.GetInt64("told", 0);
		task.doneDay = fields.GetInt32("done", kNoDay);
		tasks->all.push_back(task);
		tasks->nextId = std::max(tasks->nextId, task.id + 1);
	}
	return B_OK;
}


status_t
save_tasks(const Tasks& tasks)
{
	BMessage saved;
	for (const TaskList& list : tasks.lists) {
		BMessage fields;
		fields.AddUInt64("id", list.id);
		fields.AddString("name", list.name.c_str());
		fields.AddInt32("color", list.color);
		saved.AddMessage("list", &fields);
	}
	for (const Task& task : tasks.all) {
		BMessage fields;
		fields.AddUInt64("id", task.id);
		fields.AddString("title", task.title.c_str());
		if (!task.note.empty())
			fields.AddString("note", task.note.c_str());
		if (task.list != 0)
			fields.AddUInt64("list", task.list);
		if (task.HasDay())
			fields.AddInt32("day", task.day);
		if (task.HasTime())
			fields.AddInt32("minute", task.minute);
		if (task.remind)
			fields.AddBool("remind", true);
		if (task.told != 0)
			fields.AddInt64("told", task.told);
		if (task.IsDone())
			fields.AddInt32("done", task.doneDay);
		saved.AddMessage("task", &fields);
	}
	return write_message(tasks_file(), saved);
}


static uint64
find_or_add_list(Tasks* tasks, const char* name)
{
	for (const TaskList& list : tasks->lists) {
		if (list.name == name)
			return list.id;
	}
	TaskList list;
	list.name = name;
	list.color = tasks->lists.size() % kListColorCount;
	return tasks->Add(list).id;
}


void
take_over_old_tasks(Tasks* tasks)
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return;
	const int today = day_of_time(time(NULL));
	char name[B_FILE_NAME_LENGTH];
	BEntry entry;
	BDirectory categories(BPath(path.Path(), kOldCategories).Path());
	while (categories.GetNextEntry(&entry) == B_OK) {
		if (entry.GetName(name) == B_OK)
			find_or_add_list(tasks, name);
	}
	BDirectory old(BPath(path.Path(), kOldTasks).Path());
	while (old.GetNextEntry(&entry) == B_OK) {
		BFile file(&entry, B_READ_ONLY);
		off_t size = 0;
		if (entry.GetName(name) != B_OK || file.InitCheck() != B_OK
			|| !file.IsFile() || file.GetSize(&size) != B_OK) {
			continue;
		}
		Task task;
		task.title = name;
		std::vector<char> text(std::min(size, kLongestNote));
		const ssize_t got = text.empty() ? 0
			: file.Read(text.data(), text.size());
		if (got > 0)
			task.note.assign(text.data(), got);
		BString category;
		if (file.ReadAttrString(kOldCategory, &category) == B_OK
			&& !category.IsEmpty() && category != kOldAll) {
			task.list = find_or_add_list(tasks, category);
		}
		bool finished = false;
		if (file.ReadAttr(kOldFinished, B_BOOL_TYPE, 0, &finished,
				sizeof(finished)) == (ssize_t)sizeof(finished) && finished) {
			task.doneDay = today;
		}
		tasks->Add(task);
	}
}
