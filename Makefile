#------------------------------------------------------------------------------
# C implementation of a Forth interpreter
# Copyright (c) Paulo Custodio, 2020-2026
# License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
#------------------------------------------------------------------------------

ifeq ($(OS),Windows_NT)
  EXE := .exe
else
  EXE ?=
endif

PROJ		= forth
TARGET_EXE	= $(PROJ)$(EXE)

#------------------------------------------------------------------------------
# Configuration
#------------------------------------------------------------------------------
CC 			?= gcc
OPT 		= -O3
CFLAGS		= -std=gnu11 -MMD -Wall -Wextra -Werror -I.. $(OPT)
LDFLAGS		=
LDLIBS		= -lm
STYLE_WIDTH = 80
ASTYLE		= astyle --style=attach --pad-oper --align-pointer=type \
		  	  --break-closing-braces --add-braces --attach-return-type \
		  	  --max-code-length=$(STYLE_WIDTH) --lineend=linux --formatted 
PERLTIDY 	= perltidy --indent-columns=4 --continuation-indentation=4 \
		  	  --maximum-line-length=$(STYLE_WIDTH) -b
TIDY_STAMP 	= .tidy-stamp
TASKS 		?= 16

#------------------------------------------------------------------------------
# Object files
#------------------------------------------------------------------------------
SRCS		= $(wildcard *.c)
OBJS		= $(patsubst %.c,build/%.o,$(SRCS))
DEPS		= $(patsubst %.c,build/%.d,$(SRCS))

#------------------------------------------------------------------------------
# main
#------------------------------------------------------------------------------
all: $(TARGET_EXE)

$(TARGET_EXE): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: %.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	@mkdir -p build

all: README.md

README.md: $(TARGET_EXE) t/update_words.pl
	perl -S t/update_words.pl
	dos2unix README.md

#------------------------------------------------------------------------------
# test
#------------------------------------------------------------------------------
test: $(TARGET_EXE) README.md
	perl -S prove --state=slow,save -j$(TASKS) t/*.t

#------------------------------------------------------------------------------
# tidy
#------------------------------------------------------------------------------
tidy:
	@[ -f $(TIDY_STAMP) ] || touch -t 197001010000 $(TIDY_STAMP)
	find . \( -name '*.c' -o -name '*.h' \) \
		-newer $(TIDY_STAMP) -exec $(ASTYLE) {} +
	find . \( -name '*.pl' -o -name '*.pm' -o -name '*.t' \) \
		   -newer $(TIDY_STAMP) -exec $(PERLTIDY) {} +
	touch $(TIDY_STAMP)

#------------------------------------------------------------------------------
# clean
#------------------------------------------------------------------------------
clean::
	$(RM) -r build
	$(RM) $(TARGET_EXE) $(OBJS) $(DEPS)
	$(RM) -f *.bak t/*.bak *.orig $(TIDY_STAMP) .prove

#------------------------------------------------------------------------------
# Dependencies
#------------------------------------------------------------------------------
-include $(DEPS)
