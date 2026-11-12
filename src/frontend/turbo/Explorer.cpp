#include "backend/backend.h"

#include "Explorer.h"

#include "Basics.h"
#include "Commands.h"

#include <vector>
#include <set>


enum ItemType {
    NONE_ITEM,

    ROOT,

    BAND_ROOT,
    BAND_PREFIX,
    BAND_ITEM,
    BAND_PLAYER,

    ALBUM_ITEM,
    ALBUM_PLAYER,

    SONG_ITEM,

    YEAR_ROOT,
    DECADE,
    YEAR_ITEM,

    LOCATION_ROOT,
    LOCATION_ITEM,
    LOCATION_PLAYER

};

struct NavigableItem {
    ItemType type;
    PropValue value;
};

const int NO_ID = -1;

const NavigableItem ROOT_ITEM{ROOT, {NO_ID, "Music Collection"_us}};
const NavigableItem BAND_FOLDER{BAND_ROOT, {NO_ID, "Bands"_us}};
const NavigableItem YEAR_FOLDER{YEAR_ROOT, {NO_ID, "Years"_us}};
const NavigableItem LOCATION_FOLDER{LOCATION_ROOT, {NO_ID, "Locations"_us}};

const NavigableItem PLACEHOLDER{NONE_ITEM, {NO_ID, "Placeholder"_us}};

struct Breadcrumb {
    NavigableItem item;
    std::vector<NavigableItem> children;
};

const Breadcrumb ROOT_BREADCRUMB{ROOT_ITEM, {BAND_FOLDER, YEAR_FOLDER, LOCATION_FOLDER}};


class BreadcrumbViewer;
class ContentsViewer;
class ExplorerImpl {
        Explorer* explorer;
    public:
        BreadcrumbViewer* breadcrumbs;
        ContentsViewer* contents;

        ExplorerImpl(Explorer* e): explorer(e) {}
        void onBreadcrumbSelection(const Breadcrumb& selectedCrumb);
        void onBreadcrumbNavigation();
        void onNavigationRequest(const NavigableItem& item);
};



class BreadcrumbViewer: public ListViewer {
    std::vector<Breadcrumb> crumbs;
    std::shared_ptr<CollectionApi> collection;
    ExplorerImpl* impl = nullptr;
    std::vector<PropValue> _yearCache;
    std::once_flag _yearFlag;

    std::vector<PropValue>& yearCache();

    public:
        BreadcrumbViewer(const TRect& r, TScrollBar* vsb, std::shared_ptr<CollectionApi> collection);

        void onItemHighlighted(int itemIndex) override;
        UnicodeString getItemDisplayText(int itemNumber) override;
        void onItemChosen() override;

        void setImpl(ExplorerImpl* impl);
        std::vector<NavigableItem> getChildren(const NavigableItem& parent);
        void navigateToItem(const NavigableItem& item);
};


std::vector<PropValue>& BreadcrumbViewer::yearCache() {
    std::call_once(_yearFlag, [&]() {
        _yearCache = collection->get_all_years();
    });
    return _yearCache;
}


std::vector<NavigableItem> BreadcrumbViewer::getChildren(const NavigableItem& parent) {
    std::vector<NavigableItem> kids;
    if (parent.type == BAND_ROOT) {
        for (auto p: collection->get_band_prefixes()) {
            kids.push_back({BAND_PREFIX, {NO_ID, p}});
        }
    } else if (parent.type == BAND_PREFIX) {
        for (auto b: collection->get_bands_with_prefix(parent.value.text)) {
            kids.push_back({BAND_ITEM, b});
        }
    } else if (parent.type == BAND_ITEM) {
        kids.push_back({BAND_PLAYER, {parent.value.id, "< "_us + parent.value.text + " >"_us}});
        for (auto a: collection->get_ordered_albums_for_band(parent.value.id)) {
            kids.push_back({ALBUM_ITEM, a});
        }
        for (auto s: collection->get_loose_songs_for_band(parent.value.id)) {
            kids.push_back({SONG_ITEM, s.song});
        }
    } else if (parent.type == ALBUM_ITEM) {
        kids.push_back({ALBUM_PLAYER, {parent.value.id, "< "_us + parent.value.text + " >"_us}});
        for (auto s: collection->get_ordered_songs_for_album(parent.value.id)) {
            kids.push_back({SONG_ITEM, {s.song.id, s.song.text}});
        }
    } else if (parent.type == YEAR_ROOT) {
        std::set<UnicodeString> added;
        for (auto y: yearCache()) {
            auto decade = y.text.codepoint_prefix(3) + "0s"_us;
            if (!added.contains(decade)) {
                kids.push_back({DECADE, {NO_ID, decade}});
                added.insert(decade);
            }
        }
    } else if (parent.type == DECADE) {
        auto prefix = parent.value.text.codepoint_prefix(3);
        for (auto y: yearCache()) {
            if (y.text.starts_with(prefix)) {
                kids.push_back({YEAR_ITEM, y});
            }
        }
    } else if (parent.type == LOCATION_ROOT) {
        for (auto l: collection->get_root_locations()) {
            kids.push_back({LOCATION_ITEM, l});
        }
    } else if (parent.type == LOCATION_ITEM) {
        kids.push_back({LOCATION_PLAYER, {parent.value.id, "< "_us + parent.value.text + " >"_us}});
        auto locations = collection->get_child_locations(parent.value.id);
        for (auto l: locations) {
            kids.push_back({LOCATION_ITEM, l});
        }
    }
    return kids;
}


class ContentsViewer: public ListViewer {
    std::vector<NavigableItem> items;
    ExplorerImpl* impl = nullptr;
    public:
        ContentsViewer(const TRect& r, TScrollBar* vsb);

        UnicodeString getItemDisplayText(int itemNumber) override;
        void onItemChosen() override;


        void setImpl(ExplorerImpl* impl);
        void setContents(const std::vector<NavigableItem>& newItems);
};


void ExplorerImpl::onBreadcrumbSelection(const Breadcrumb& selectedCrumb) {
    contents->setContents(selectedCrumb.children);
}

void ExplorerImpl::onBreadcrumbNavigation() {
    contents->select();
}


void ExplorerImpl::onNavigationRequest(const NavigableItem& item) {
    if (item.type == SONG_ITEM) {
        Command::sendWithId(explorer, cmSongPlayRequest, item.value.id);
    } else if (item.type == YEAR_ITEM) {
        Command::sendWithId(explorer, cmYearPlayRequest, item.value.id);
    } else if (item.type == LOCATION_PLAYER) {
        Command::sendWithId(explorer, cmLocationPlayRequest, item.value.id);
    } else if (item.type == ALBUM_PLAYER) {
        Command::sendWithId(explorer, cmAlbumPlayRequest, item.value.id);
    } else if (item.type == BAND_PLAYER) {
        Command::sendWithId(explorer, cmBandPlayRequest, item.value.id);
    } else {
        breadcrumbs->navigateToItem(item);
    }
}


BreadcrumbViewer::BreadcrumbViewer(const TRect& r, TScrollBar* vsb, std::shared_ptr<CollectionApi> collection):
    ListViewer(r, vsb),
    collection(collection),
    crumbs({ROOT_BREADCRUMB}) {
        setRange(crumbs.size());
        focusItem(0);
}

void BreadcrumbViewer::setImpl(ExplorerImpl* impl) {
    this->impl = impl;
    impl->onBreadcrumbSelection(crumbs[focused]);
}

void BreadcrumbViewer::navigateToItem(const NavigableItem& item) {
    crumbs.resize(focused+1);
    auto kids = getChildren(item);
    crumbs.push_back(Breadcrumb(item, kids));
    setRange(crumbs.size());
    focusItem(crumbs.size() - 1);
}

void BreadcrumbViewer::onItemHighlighted(int itemIndex) {
    if (impl) {
        impl->onBreadcrumbSelection(crumbs[itemIndex]);
    }
}

void BreadcrumbViewer::onItemChosen() {
    if (impl) {
        impl->onBreadcrumbNavigation();
    }
}

UnicodeString BreadcrumbViewer::getItemDisplayText(int itemNumber) {
    return crumbs[itemNumber].item.value.text;
}




ContentsViewer::ContentsViewer(const TRect& r, TScrollBar* vsb):
    ListViewer(r, vsb) {
        setRange(0);
}

UnicodeString ContentsViewer::getItemDisplayText(int itemNumber) {
    auto entry = items[itemNumber];
    auto prefix = ""_us;
    if (entry.type == SONG_ITEM) {
        prefix = "𝅘𝅥 "_us;
    }
    return prefix + entry.value.text;
}

void ContentsViewer::setContents(const std::vector<NavigableItem>& newItems){
    items = newItems;
    setRange(items.size());
    focusItem(0);
    drawView();
}

void ContentsViewer::onItemChosen() {
    if (impl) {
        impl->onNavigationRequest(items[focused]);
    }
}


void ContentsViewer::setImpl(ExplorerImpl* impl) {
    this->impl = impl;
}



Explorer::Explorer(const TRect& r, std::shared_ptr<CollectionApi> collection) :
    TWindow(r, "Collection", wnNoNumber), TWindowInit(&newFrame) {

    impl = new ExplorerImpl(this);

    // TODO: do we want a scrollbar?
    impl->breadcrumbs = new BreadcrumbViewer(TRect(r.a.x+1, r.a.y+1, r.a.x+25, r.b.y-1), nullptr, collection);
    impl->breadcrumbs->options |= ofFramed;
    impl->breadcrumbs-> growMode = gfGrowHiY;

    // TODO: grow mode
    insert(impl->breadcrumbs);

    impl->contents = new ContentsViewer(TRect(r.a.x+26, r.a.y+1, r.b.x-1, r.b.y-1), nullptr);
    impl->contents->options |= ofFramed;
    impl->contents-> growMode = gfGrowHiY | gfGrowHiX;
    insert(impl->contents);

    impl->breadcrumbs->setImpl(impl);
    impl->contents->setImpl(impl);
}

Explorer::~Explorer() {
    delete impl;
}
