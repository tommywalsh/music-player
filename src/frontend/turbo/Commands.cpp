#include "Commands.h"

#define Uses_TEvent
#define Uses_TView
#include <tvision/tv.h>


TEvent createEvent(int command, int param) {
    TEvent e;
    e.what = evCommand;
    e.message.command = command;
    e.message.infoLong = param;
    return e;
}

void putEvent(TView* view, int command, int param=0) {
    auto event = createEvent(command, param);
    view->putEvent(event);
}


void Command::send(TView* view, int commandId) {
    putEvent(view, commandId, 0);
}

void Command::sendWithId(TView* view, int commandId, int valueId) {
    putEvent(view, commandId, valueId);
}
