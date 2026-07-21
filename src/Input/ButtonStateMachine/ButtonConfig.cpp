#include <Input/ButtonStateMachine/ButtonConfig.h>

ButtonConfig::ButtonConfig(
    void* context,
    ButtonStateChangedCallback callback
)
    : _context(context),
      _callback(callback)
{
}

ButtonConfig::~ButtonConfig() = default;

void* ButtonConfig::GetContext() const
{
    return _context;
}

ButtonStateChangedCallback ButtonConfig::GetCallback() const
{
    return _callback;
}
