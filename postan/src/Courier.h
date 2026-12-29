/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * Does work that waits, away from the thread of a window. The work runs in
 * a thread of its own and gives back what the window does with the result:
 *
 *	fCourier.Do([account](int32* cancelled) {
 *		const Answer answer = call_server(account, call, cancelled);
 *		return [this, answer] { _Show(answer); };
 *	});
 *
 * The window passes kMsgCourier on to Courier::Arrived(). When the courier is
 * deleted, what still comes is thrown away, so "this" is safe.
 */
#ifndef COURIER_H
#define COURIER_H


#include <Handler.h>
#include <Messenger.h>

#include <functional>
#include <memory>


enum {
	kMsgCourier = 'cour'
};


typedef std::function<void()> Finish;
typedef std::function<Finish(int32* cancelled)> Work;


class Courier {
public:
								Courier(BHandler* target);
								~Courier();
									// does not wait for the work

			void				Do(const Work& work);
	static	void				Arrived(BMessage* message);

	// For the end of the program: true when all work of every courier is
	// done or stopped, within "timeout".
	static	bool				WaitForAll(bigtime_t timeout);

private:
			struct State;
			struct Job;
	static	status_t			_Thread(void* data);

			std::shared_ptr<State> fState;
};


#endif	// COURIER_H
