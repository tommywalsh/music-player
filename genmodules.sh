#!/bin/sh

rm -f Makefile.modules
echo "SYSTEM_LIBS :="  >> Makefile.modules
echo "EXTRA_LINK_OPTIONS :="  >> Makefile.modules

for mod in $@
do
    cat src/${mod}/Makefile.portion | sed 's/^/'${mod}_'/' >> Makefile.modules
    cat modmake.template | sed 's/~~mod~~/'${mod}'/g' >> Makefile.modules
    echo "SYSTEM_LIBS += \$(${mod}_SYSTEM_LIBS)"  >> Makefile.modules
    echo "EXTRA_LINK_OPTIONS += \$(${mod}_LINK_OPTIONS)" >> Makefile.modules
done
