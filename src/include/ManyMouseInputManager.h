#ifndef CLASS_NCINE_MANYMOUSEINPUTMANAGER
#define CLASS_NCINE_MANYMOUSEINPUTMANAGER

#include "IInputManager.h"
#include <manymouse.h>

namespace ncine {

#define MANYMOUSE_STATE_LEFT	(1 << 1)
#define MANYMOUSE_STATE_RIGHT	(1 << 2)
#define MANYMOUSE_STATE_MIDDLE	(1 << 3)
#define MANYMOUSE_STATE_FOURTH	(1 << 4)
#define MANYMOUSE_STATE_FIFTH	(1 << 5)

class SdlInputManager;
class GlfwInputManager;
class ManyMouseInputManager;

class ManyMouseState : public MouseState
{
  public:
	ManyMouseState();

	bool isButtonDown(MouseButton button) const override;
	bool isButtonPressed(MouseButton button) const override;
	bool isButtonReleased(MouseButton button) const override;

  private:

	static ManyMouseState empty()
	{
		ManyMouseState ms;
		ms.mouseId = -1;
		ms.x = 0;
		ms.y = 0;
		return ms;
	}

	unsigned int currentStateIndex_;
	unsigned int buttons_[2];

	void copyButtonStateToPrev();

	friend ManyMouseInputManager;
};

class ManyMouseScrollState
{
public:
	explicit ManyMouseScrollState() : x(0), y(0) {}
	int x;
	int y;
};

class ManyMouseInputManager
{
  public:
	explicit ManyMouseInputManager() :
		mousePresent_{ false },
		states_{ },
		mouseEvent_(),
		scrollEvent_(),
		DefaultState(ManyMouseState::empty()) {}

	bool init();
	void shutdown();

	void copyButtonStateToPrev();

	void setHandler(IInputEventHandler *inputEventHandler);

	void pool();

	inline const char *mouseName(int mouseId)
	{
		if (!isMousePresent(mouseId))
			return nullptr;

		return ManyMouse_DeviceName(mouseId);
	}

	inline MouseState &mouseState(int mouseId)
	{
		if (!isMousePresent(mouseId))
			return DefaultState;

		return states_[mouseId];
	}

	inline bool isMousePresent(int mouseId)
	{
		if (mouseId < 0 || mouseId >= IInputManager::MaxNumMice)
			return false;

		return mousePresent_[mouseId];
	}


  private:
	void parseEvent(const ManyMouseEvent* event);

	bool mousePresent_[IInputManager::MaxNumMice];

	ManyMouseState states_[IInputManager::MaxNumMice];
	ManyMouseScrollState scrollState_;

	MouseEvent mouseEvent_;
	ScrollEvent scrollEvent_;

	ManyMouseState DefaultState;

	friend SdlInputManager;
	friend GlfwInputManager;
};
}
#endif
