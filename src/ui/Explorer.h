#pragma once

#include "collection/collection.h"

#define Uses_Rect
#define Uses_TWindow
#include <tvision/tv.h>

class ExplorerImpl;
class Explorer : public TWindow {
    private:
        ExplorerImpl* impl;
    public:
        Explorer(const TRect& r, std::shared_ptr<MusicCollection> collection);
        ~Explorer();
};
