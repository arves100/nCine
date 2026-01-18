#include "InputEvents.h"

#ifdef NCINE_WITH_MULTI_MOUSE
#include "ManyMouseInputManager.h"

#include "IInputEventHandler.h"
#include "nctl/algorithms.h"

#include <ncine/Application.h>

namespace ncine {

namespace {
	int mmMouseButtonMask(unsigned int button)
	{
		switch (button)
		{
			case 0:
				return MANYMOUSE_STATE_LEFT;
			case 1:
				return MANYMOUSE_STATE_RIGHT;
			case 2:
				return MANYMOUSE_STATE_MIDDLE;
			case 3:
				return MANYMOUSE_STATE_FOURTH;
			case 4:
				return MANYMOUSE_STATE_FIFTH;
			default:
				return MANYMOUSE_STATE_LEFT;
		}
	}

	MouseButton mmToNcineMouseButton(int button)
	{
		switch (button)
		{
			case 0:
				return MouseButton::LEFT;
			case 1:
				return MouseButton::RIGHT;
			case 2:
				return MouseButton::MIDDLE;
			case 3:
				return MouseButton::FOURTH;
			case 4:
				return MouseButton::FIFTH;
			default:
				return MouseButton::LEFT;
		}
	}

	int ncineToMmMouseButtonMask(MouseButton button)
	{
		switch (button)
		{
			case MouseButton::LEFT: return MANYMOUSE_STATE_LEFT;
			case MouseButton::MIDDLE: return MANYMOUSE_STATE_MIDDLE;
			case MouseButton::RIGHT: return MANYMOUSE_STATE_RIGHT;
			case MouseButton::FOURTH: return MANYMOUSE_STATE_FOURTH;
			case MouseButton::FIFTH: return MANYMOUSE_STATE_FIFTH;
			default: return MANYMOUSE_STATE_LEFT;
		}
	}
}

///////////////////////////////////////////////////////////
// ManyMouseState
///////////////////////////////////////////////////////////

ManyMouseState::ManyMouseState()
	: currentStateIndex_(0),
	  buttons_{}
{
}


bool ManyMouseState::isButtonDown(MouseButton button) const
{
	const int mmButtonMask = ncineToMmMouseButtonMask(button);
	return (buttons_[currentStateIndex_] & mmButtonMask) != 0;
}

bool ManyMouseState::isButtonPressed(MouseButton button) const
{
	const unsigned int prevStateIndex = (currentStateIndex_ == 0 ? 1 : 0);
	const int mmButtonMask = ncineToMmMouseButtonMask(button);
	return ((buttons_[currentStateIndex_] & mmButtonMask) != 0 && (buttons_[prevStateIndex] & mmButtonMask) == 0);
}

bool ManyMouseState::isButtonReleased(MouseButton button) const
{
	const unsigned int prevStateIndex = (currentStateIndex_ == 0 ? 1 : 0);
	const int mmButtonMask = ncineToMmMouseButtonMask(button);
	return ((buttons_[currentStateIndex_] & mmButtonMask) == 0 && (buttons_[prevStateIndex] & mmButtonMask) != 0);
}

void ManyMouseState::copyButtonStateToPrev()
{
	const unsigned int prevStateIndex = (currentStateIndex_ == 0 ? 1 : 0);
	buttons_[prevStateIndex] = buttons_[currentStateIndex_];
	currentStateIndex_ = prevStateIndex;
}

bool ManyMouseInputManager::init()
{
	const int res = ManyMouse_Init();
	if (res < 0)
		return false;

	memset(mousePresent_, false, sizeof(mousePresent_));

	for (int i = 0; i < nctl::min(res, IInputManager::MaxNumMice); i++)
	{
		mousePresent_[i] = true;
	}

	return true;
}

void ManyMouseInputManager::shutdown()
{
	ManyMouse_Quit();
}

void ManyMouseInputManager::copyButtonStateToPrev()
{
	for (auto & state : states_)
	{
		state.copyButtonStateToPrev();
	}
}

void ManyMouseInputManager::pool()
{
	ManyMouseEvent event{};
	while (ManyMouse_PollEvent(&event))
	{
		parseEvent(&event);
	}
}

void ManyMouseInputManager::parseEvent(const ManyMouseEvent* event)
{
	if (!isMousePresent(static_cast<int>(event->device)))
		return;

	auto handler = IInputManager::handler();

	if (event->type == MANYMOUSE_EVENT_ABSMOTION)
	{
		if (event->item == 0)
		{
			states_[event->device].x = event->value;
		}
		else
		{
			states_[event->device].y = theApplication().heightInt() - event->value;
		}

		handler->onMouseMoved(states_[event->device]);
	}
	else if (event->type == MANYMOUSE_EVENT_RELMOTION)
	{
		if (event->item == 0)
		{
			states_[event->device].x += event->value;
		}
		else
		{
			states_[event->device].y -= event->value;
		}

		handler->onMouseMoved(states_[event->device]);
	}
	else if (event->type == MANYMOUSE_EVENT_BUTTON)
	{
		auto &state = states_[event->device];
		if (event->value)
			state.buttons_[states_[event->device].currentStateIndex_] |= mmMouseButtonMask(event->item);
		else
			state.buttons_[states_[event->device].currentStateIndex_] &= ~mmMouseButtonMask(event->item);

		mouseEvent_.mouseId = static_cast<int>(event->device);
		mouseEvent_.x = states_[event->device].x;
		mouseEvent_.y = states_[event->device].y;
		mouseEvent_.button = mmToNcineMouseButton(event->value);

		if (event->value == 0)
			handler->onMouseButtonReleased(mouseEvent_);
		else
			handler->onMouseButtonPressed(mouseEvent_);
	}
	else if (event->type == MANYMOUSE_EVENT_SCROLL)
	{
		if (event->item == 0)
		{
			scrollState_.y = event->value;
		}
		else
		{
			scrollState_.x = event->value;
		}

		// TODO(arves): Investigate and fix...
		scrollEvent_.x = scrollState_.x;
		scrollEvent_.y = scrollState_.y;

		handler->onScrollInput(scrollEvent_);
	}
	else if (event->type == MANYMOUSE_EVENT_DISCONNECT)
	{
		mousePresent_[event->device] = false;

		const MouseConnectionEvent disc{ static_cast<int>(event->device) };
		handler->onMouseDisconnected(disc);
	}
}

}
#endif
