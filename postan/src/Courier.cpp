/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Work away from the thread of a window.
 */


#include "Courier.h"

#include <Autolock.h>
#include <Locker.h>
#include <Message.h>
#include <OS.h>

#include <deque>


static const int32 kMostThreads = 6;
static int32 sThreads = 0;


struct Courier::State {
	BLocker				lock;
	BHandler*			target;
	BMessenger			messenger;
	int32				cancelled = 0;
	int32				threads = 0;
	std::deque<Work>	waiting;

	State(BHandler* target)
		:
		lock("courier"),
		target(target)
	{
	}
};


struct Courier::Job {
	std::shared_ptr<State>	state;
	Finish					finish;
};


Courier::Courier(BHandler* target)
	:
	fState(std::make_shared<State>(target))
{
}


Courier::~Courier()
{
	atomic_set(&fState->cancelled, 1);
	BAutolock locker(fState->lock);
	fState->waiting.clear();
}


void
Courier::Do(const Work& work)
{
	BAutolock locker(fState->lock);
	if (!fState->messenger.IsValid()) {
		// a window has no messenger before it runs
		fState->messenger = BMessenger(fState->target);
	}
	fState->waiting.push_back(work);
	if (fState->threads >= kMostThreads)
		return;
	std::shared_ptr<State>* const state = new std::shared_ptr<State>(fState);
	const thread_id thread = spawn_thread(_Thread, "courier",
		B_NORMAL_PRIORITY, state);
	if (thread < 0) {
		// a thread that runs already does it
		delete state;
		return;
	}
	fState->threads++;
	atomic_add(&sThreads, 1);
	resume_thread(thread);
	// the thread deletes it
	// cppcheck-suppress memleak
}


status_t
Courier::_Thread(void* data)
{
	{
		std::shared_ptr<State> state
			= *static_cast<std::shared_ptr<State>*>(data);
		delete static_cast<std::shared_ptr<State>*>(data);
		while (true) {
			Work work;
			{
				BAutolock locker(state->lock);
				if (state->waiting.empty()) {
					state->threads--;
					break;
				}
				work = state->waiting.front();
				state->waiting.pop_front();
			}
			Job* const job = new Job;
			job->state = state;
			job->finish = work(&state->cancelled);
			BMessage message(kMsgCourier);
			message.AddPointer("job", job);
			// Without a time limit: an answer that is lost would leave the
			// window waiting. It fails when the window is gone.
			if (state->messenger.SendMessage(&message) != B_OK)
				delete job;
		}
	}
	atomic_add(&sThreads, -1);
	return B_OK;
}


void
Courier::Arrived(BMessage* message)
{
	// Only this program knows such a pointer, and only the message that
	// brings it has it.
	Job* job;
	if (message->IsSourceRemote()
		|| message->FindPointer("job", (void**)&job) != B_OK) {
		return;
	}
	if (atomic_get(&job->state->cancelled) == 0 && job->finish)
		job->finish();
	delete job;
}


bool
Courier::WaitForAll(bigtime_t timeout)
{
	const bigtime_t end = system_time() + timeout;
	while (atomic_get(&sThreads) > 0) {
		if (system_time() > end)
			return false;
		snooze(20000);
	}
	return true;
}
