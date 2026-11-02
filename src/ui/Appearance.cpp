#include "Appearance.h"

#include <map>

/*
 * Note: the use of the word "Palette" here is completely different from TurboVision's TPalette!
 * Here, we are always talking about a fully-defined set of colors/styles, one for each AppearanceType
 */


class Palette {
    std::map<AppearanceType, TColorAttr> appearance;
    public:
        Palette(const TColorAttr& normal,
                const TColorAttr& selected,
                const TColorAttr& locked,
                const TColorAttr& highlighted,
                const TColorAttr& control,
                const TColorAttr& disabled,
                const TColorAttr& obscured) {
            appearance[NORMAL] = normal;
            appearance[SELECTED] = selected;
            appearance[LOCKED] = locked;
            appearance[HIGHLIGHTED] = highlighted;
            appearance[CONTROL] = control;
            appearance[DISABLED] = disabled;
            appearance[OBSCURED] = obscured;
        }

        TColorAttr get(AppearanceType type) {return appearance[type];}
};


TColorRGB white(180, 180, 180);
TColorRGB blue(40, 40, 180);
TColorRGB yellow(200, 200, 0);
TColorRGB gray(100, 100, 100);
TColorRGB black(0, 0, 0);


TColorAttr whiteOnBlue(white, blue);
TColorAttr blueOnWhite(blue, white);
TColorAttr blueOnYellow(blue, yellow);
TColorAttr grayOnBlue(gray, blue);
TColorAttr blackOnBlue(black, blue);


Palette customPalette(whiteOnBlue,
     blueOnWhite,
     blueOnYellow,
     blueOnWhite,
     blueOnWhite,
     grayOnBlue,
     blackOnBlue);


TColorAttr get_appearance_for_type(AppearanceType type) {
    return customPalette.get(type);
}
