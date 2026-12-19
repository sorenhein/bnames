EXPORTER	= Exports.def

INCL_SOURCE	= Makefiles/sources
INCL_DEPENDS	= Makefiles/depends_obj

TEST		= names

CC_VS     	= cl

WARN_FLAGS      =               \
        /Wall                   \
        /wd4061                 \
        /wd4091                 \
        /wd4127                 \
        /wd4265                 \
        /wd4350                 \
        /wd4464                 \
        /wd4514                 \
        /wd4555                 \
        /wd4668                 \
        /wd4701                 \
        /wd4710                 \
        /wd4711                 \
        /wd4820                 \
        /wd4986                 \
        /wd4987                 \
        /wd4996                 \
        /wd5039                 \
        /wd5045                 \
        /WX

CC_FLAGS_VS     = /O2 /Oi /Ot /Oy /Zi /EHsc /std:c++20
# CC_FLAGS_VS     = /O2 /Oi /Ot /Oy /GL /Zi /EHsc /std:c++17
# CC_FLAGS_VS     = /O2 /Oi /Ot /Oy /GL /Zi /EHa /DEBUG
CC_FLAGS_DEBUG  = /DEBUG


LD_FLAGS_VS	= /INCREMENTAL:NO /DEBUG /OPT:REF /OPT:ICF
# LD_FLAGS_VS	= /INCREMENTAL:NO /DEBUG

WINDRES_FLAG	= -F pe-i386

CC		= $(CC_VS)
CC_FLAGS	= $(CC_FLAGS_VS) $(WARN_FLAGS)
# CC_FLAGS	= $(CC_FLAGS_DEBUG) $(WARN_FLAGS) /Zi
LD_FLAGS	= $(LD_FLAGS_VS)

include $(INCL_SOURCE)

OBJ_FILES 	= $(subst .cpp,.obj,$(SOURCE_FILES))

# Linking directly.

names:	$(OBJ_FILES)
	link $(LD_FLAGS) $(OBJ_FILES) /out:$(TEST).exe

# link /LTCG $(LD_FLAGS) $(OBJ_FILES) /out:$(TEST).exe

%.obj:	%.cpp
	$(CC) $(CC_FLAGS) /c $< -Fo$@


depend:
	makedepend -f$(INCL_DEPENDS) -Y -o.obj -- $(SOURCE_FILES) 2>&1 | grep -v 'cannot find include file'; true

depend2:
	makedepend -f$(INCL_DEPENDS) -Y -o.obj -- $(SOURCE_FILES)

clean:
	rm -f $(OBJ_FILES) $(TEST_OBJ_FILES) $(TEST).obj $(TEST).exe 

include $(INCL_DEPENDS)

# DO NOT DELETE
