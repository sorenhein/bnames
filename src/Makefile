INCL_SOURCE	= Makefiles/sources

TEST		= names

CXX		= g++

WARN_FLAGS	=			\
	-Wall				\
	-Wextra				\
	-Wpedantic			\
	-Werror

CXX_FLAGS_OPT	= -O3 -flto=auto -mtune=generic -g
CXX_FLAGS_DEBUG	= -O0 -g

CXX_STD		= -std=c++20

CXX_FLAGS	= $(CXX_STD) $(CXX_FLAGS_OPT) $(WARN_FLAGS)
# CXX_FLAGS	= $(CXX_STD) $(CXX_FLAGS_DEBUG) $(WARN_FLAGS)

# -flto needs the optimization flags at link time as well.
LD_FLAGS	= $(CXX_FLAGS)

# Generate header dependencies automatically alongside each object.
DEP_FLAGS	= -MMD -MP

include $(INCL_SOURCE)

OBJ_FILES	= $(SOURCE_FILES:.cpp=.o)
DEP_FILES	= $(OBJ_FILES:.o=.d)

.PHONY:	all clean

all:	$(TEST)

$(TEST):	$(OBJ_FILES)
	$(CXX) $(LD_FLAGS) $(OBJ_FILES) -o $@

%.o:	%.cpp
	$(CXX) $(CXX_FLAGS) $(DEP_FLAGS) -c $< -o $@

clean:
	rm -f $(OBJ_FILES) $(DEP_FILES) $(TEST)

-include $(DEP_FILES)
